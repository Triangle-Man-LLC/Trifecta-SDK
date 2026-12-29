/// Test: full device lifecycle against an in-process simulated device.
///
/// Spins up a small UDP/TCP server that mimics a networked Trifecta device
/// (UDP broadcast announcements on FS_TRIFECTA_DEVICE_IDENTIFY_PORT, a TCP
/// command endpoint on FS_TRIFECTA_PORT, and binary IMU packets streamed to
/// the host's listening UDP port), then drives the real driver API through
/// the whole lifecycle:
///
///   enumerate  -> fs_obtain_network_devices_list() sees the simulator
///   connect    -> fs_initialize_networked() TCP handshake + identify
///   stream     -> fs_start_stream(), IMU packets arrive in the packet queue
///   disconnect -> fs_closedown(), simulator observes the socket closing
///
/// Everything runs on 127.0.0.1, so no hardware, root privileges or network
/// access are required. The only external requirement is that ports
/// FS_TRIFECTA_DEVICE_IDENTIFY_PORT (6868) and FS_TRIFECTA_PORT (8888) are
/// free on the machine running the test.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <time.h>
#include <pthread.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "FS_Trifecta.h"
#include "FS_Trifecta_Device.h"

static int g_failures = 0;

#define check(cond, ...)                 \
    do                                   \
    {                                    \
        if (!(cond))                     \
        {                                \
            printf("  ❌ ");             \
            printf(__VA_ARGS__);         \
            printf("\n");                \
            g_failures++;                \
        }                                \
    } while (0)

// ---------------------------------------------------------------------------
// Simulated device
// ---------------------------------------------------------------------------

#define SIM_NAME "Trifecta-Sim-Loopback"
#define SIM_FW "0.0.1-sim"
#define SIM_SN "SIMSN0001"
#define SIM_MODEL "Trifecta-K1-Sim"
#define SIM_DESC "In-process loopback simulator"

#define SIM_STREAM_INTERVAL_MS 10 // ~100 Hz stream rate
#define SIM_ONE_SHOT_PACKETS 5

typedef struct
{
    volatile int stop;
    volatile int listening;
    volatile int connections_accepted;
    volatile int connections_closed;
    volatile int stream_on;
    volatile int one_shot_remaining;
    volatile uint32_t packets_sent;
    volatile int target_port;
    int tcp_listen_sock;
    int udp_broadcast_sock;
    struct sockaddr_in broadcast_dst;
} sim_ctx_t;

static uint64_t sim_now_millis(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)(ts.tv_nsec / 1000000);
}

/// Handle one complete command segment (everything between ';' terminators,
/// without the terminators). The simulator only understands the handful of
/// commands the driver emits during the lifecycle under test.
static void sim_handle_segment(sim_ctx_t *sim, const char *segment, size_t length, int conn_sock)
{
    if (length == 0)
        return;

    const char cmd_char = segment[0];
    const char *params = segment + 1;

    switch (cmd_char)
    {
    case CMD_IDENTIFY:
    {
        // Answer with the full descriptor block. Note: no leading ';' - an
        // empty segment would be enqueued as a command of its own and the
        // driver's command ring only holds FS_MAX_CMD_QUEUE_LENGTH entries.
        char response[192];
        int written = snprintf(response, sizeof(response),
                               "%c%s;f%s;p%s;m%s;d%s;",
                               CMD_IDENTIFY, SIM_NAME, SIM_FW, SIM_SN, SIM_MODEL, SIM_DESC);
        if (written > 0)
            send(conn_sock, response, (size_t)written, 0);
        break;
    }
    case CMD_SET_LISTENING_PORT:
        sim->target_port = atoi(params);
        break;
    case CMD_STREAM:
    {
        int mode = atoi(params);
        if (mode == 1)
        {
            sim->stream_on = 1;
            sim->one_shot_remaining = 0;
        }
        else if (mode == 2)
        {
            sim->stream_on = 1;
            sim->one_shot_remaining = SIM_ONE_SHOT_PACKETS;
        }
        else
        {
            sim->stream_on = 0;
            sim->one_shot_remaining = 0;
        }
        break;
    }
    default:
        // R (restart), C (clear config) and friends: nothing to do here.
        break;
    }
}

/// Emit one binary IMU packet (C_PACKET_TYPE_AHRS layout) to the host.
static void sim_send_packet(sim_ctx_t *sim, uint32_t tick)
{
    fs_imu_composite_packet_t packet;
    memset(&packet, 0, sizeof(packet));
    packet.type = C_PACKET_TYPE_AHRS;
    packet.time = tick;
    packet.q0 = 1.0f; // identity orientation
    packet.acc_x = 0.0f;
    packet.acc_y = 0.0f;
    packet.acc_z = 9.81f;
    packet.omega_x0 = 0.0f;
    packet.omega_y0 = 0.0f;
    packet.omega_z0 = 0.0f;
    packet.device_motion_status = 1; // stationary
    packet.diagnostic_flag = FS_DEVICE_DIAG_IMU_AVAILABLE;

    struct sockaddr_in dst;
    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons((uint16_t)sim->target_port);
    inet_pton(AF_INET, "127.0.0.1", &dst.sin_addr);

    ssize_t written = sendto(sim->udp_broadcast_sock, &packet, sizeof(packet), 0,
                             (struct sockaddr *)&dst, sizeof(dst));
    if (written == (ssize_t)sizeof(packet))
        sim->packets_sent++;
}

/// Serve one TCP connection: parse text commands until the host closes.
static void sim_run_connection(sim_ctx_t *sim, int conn_sock)
{
    char command_buffer[FS_MAX_DATA_LENGTH * 4];
    size_t buffered = 0;
    uint64_t last_send_millis = 0;
    uint32_t tick = 0;

    while (!sim->stop)
    {
        struct pollfd poll_target = {conn_sock, POLLIN, 0};
        int polled = poll(&poll_target, 1, 5);

        if (polled > 0 && (poll_target.revents & (POLLIN | POLLERR | POLLHUP)))
        {
            if (buffered + 1 >= sizeof(command_buffer))
                break; // peer is flooding us; not something this test does
            ssize_t received = recv(conn_sock, command_buffer + buffered,
                                    sizeof(command_buffer) - buffered - 1, 0);
            if (received <= 0)
                break; // host disconnected (or fatal error)

            buffered += (size_t)received;

            // Consume every complete ';'-terminated segment; keep the tail.
            // Identify requests may repeat the 'I' token (the driver sends
            // ";I0;I0;I0;"), but answering each one would overflow the
            // driver's command ring, so at most one identify block per batch.
            int identify_answered = 0;
            size_t consumed_from = 0;
            for (size_t i = 0; i < buffered; i++)
            {
                if (command_buffer[i] == CMD_TERMINATOR)
                {
                    int is_identify = (i > consumed_from && command_buffer[consumed_from] == CMD_IDENTIFY);
                    if (!is_identify || !identify_answered)
                        sim_handle_segment(sim, &command_buffer[consumed_from], i - consumed_from, conn_sock);
                    if (is_identify)
                        identify_answered = 1;
                    consumed_from = i + 1;
                }
            }
            if (consumed_from > 0)
            {
                memmove(command_buffer, command_buffer + consumed_from, buffered - consumed_from);
                buffered -= consumed_from;
            }
        }

        if (sim->stream_on)
        {
            uint64_t now = sim_now_millis();
            if (now - last_send_millis >= SIM_STREAM_INTERVAL_MS)
            {
                last_send_millis = now;
                sim_send_packet(sim, tick++);
                if (sim->one_shot_remaining > 0 && --sim->one_shot_remaining == 0)
                    sim->stream_on = 0;
            }
        }
    }

    sim->stream_on = 0;
}

/// Simulator thread 1: announce the device over UDP on the identify port.
static void *sim_broadcast_thread(void *arg)
{
    sim_ctx_t *sim = (sim_ctx_t *)arg;

    fs_device_broadcast_information_packet_t announcement;
    memset(&announcement, 0, sizeof(announcement));
    announcement.magic_number = 0x88886868u;
    fs_safe_strncpy(announcement.device_name, SIM_NAME, sizeof(announcement.device_name) - 1);
    fs_safe_strncpy(announcement.device_ip, "127.0.0.1", sizeof(announcement.device_ip) - 1);

    while (!sim->stop)
    {
        sendto(sim->udp_broadcast_sock, &announcement, sizeof(announcement), 0,
               (struct sockaddr *)&sim->broadcast_dst, sizeof(sim->broadcast_dst));
        usleep(100 * 1000); // 10 Hz announcements
    }
    return NULL;
}

/// Simulator thread 2: accept TCP connections and serve commands/streams.
static void *sim_server_thread(void *arg)
{
    sim_ctx_t *sim = (sim_ctx_t *)arg;

    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock < 0)
    {
        sim->listening = -1;
        return NULL;
    }

    int reuse = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in bind_addr;
    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind_addr.sin_port = htons(FS_TRIFECTA_PORT);
    if (bind(listen_sock, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0)
    {
        close(listen_sock);
        sim->listening = -1;
        return NULL;
    }
    if (listen(listen_sock, 1) < 0)
    {
        close(listen_sock);
        sim->listening = -1;
        return NULL;
    }

    sim->tcp_listen_sock = listen_sock;
    sim->listening = 1;

    while (!sim->stop)
    {
        struct pollfd poll_target = {listen_sock, POLLIN, 0};
        if (poll(&poll_target, 1, 50) <= 0)
            continue;

        int conn_sock = accept(listen_sock, NULL, NULL);
        if (conn_sock < 0)
            continue;

        sim->connections_accepted++;
        sim_run_connection(sim, conn_sock);
        sim->connections_closed++;
        close(conn_sock);
    }

    close(listen_sock);
    sim->tcp_listen_sock = -1;
    return NULL;
}

// ---------------------------------------------------------------------------
// Test helpers
// ---------------------------------------------------------------------------

static int wait_for_int(volatile int *value, int target, int timeout_millis)
{
    uint64_t deadline = sim_now_millis() + (uint64_t)timeout_millis;
    while (sim_now_millis() < deadline)
    {
        if (*value == target)
            return 1;
        usleep(10 * 1000);
    }
    return (*value == target) ? 1 : 0;
}

static int wait_for_queue_at_least(fs_device_info_t *device, int count, int timeout_millis)
{
    uint64_t deadline = sim_now_millis() + (uint64_t)timeout_millis;
    while (sim_now_millis() < deadline)
    {
        if (fs_get_raw_packet_queue_size(device) >= count)
            return 1;
        usleep(20 * 1000);
    }
    return fs_get_raw_packet_queue_size(device) >= count;
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------

int main(void)
{
    printf("=== test_simulated_device ===\n");

    // -- Bring up the simulator ------------------------------------------------
    sim_ctx_t sim;
    memset(&sim, 0, sizeof(sim));
    sim.target_port = FS_TRIFECTA_PORT;
    sim.tcp_listen_sock = -1;

    sim.udp_broadcast_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sim.udp_broadcast_sock < 0)
    {
        printf("❌ Could not create simulator UDP socket: %s\n", strerror(errno));
        return 1;
    }
    memset(&sim.broadcast_dst, 0, sizeof(sim.broadcast_dst));
    sim.broadcast_dst.sin_family = AF_INET;
    sim.broadcast_dst.sin_port = htons(FS_TRIFECTA_DEVICE_IDENTIFY_PORT);
    inet_pton(AF_INET, "127.0.0.1", &sim.broadcast_dst.sin_addr);

    pthread_t broadcast_thread;
    pthread_t server_thread;
    if (pthread_create(&broadcast_thread, NULL, sim_broadcast_thread, &sim) != 0 ||
        pthread_create(&server_thread, NULL, sim_server_thread, &sim) != 0)
    {
        printf("❌ Could not start simulator threads\n");
        close(sim.udp_broadcast_sock);
        return 1;
    }

    // Wait for the TCP endpoint to be ready before the driver connects.
    int listening = 0;
    uint64_t deadline = sim_now_millis() + 2000;
    while (sim_now_millis() < deadline && sim.listening == 0)
        usleep(5 * 1000);
    listening = sim.listening;

    check(listening == 1, "simulator TCP listener ready (got %d)", listening);

    // -- 1. Enumerate -----------------------------------------------------------
    char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_MAX_IP_ADDRESS_LENGTH];
    ssize_t discovered = fs_obtain_network_devices_list(ip_addr_list, 1500000);
    check(discovered >= 1, "discovery reported %zd device(s)", discovered);

    int loopback_seen = 0;
    for (ssize_t i = 0; i < discovered; i++)
    {
        if (strcmp(ip_addr_list[i], "127.0.0.1") == 0)
            loopback_seen = 1;
    }
    check(loopback_seen == 1, "discovery listed the simulator at 127.0.0.1");

    // -- 2. Connect -------------------------------------------------------------
    fs_device_info_t device = FS_DEVICE_INFO_UNINITIALIZED;
    int status = fs_initialize_networked(&device, "127.0.0.1");
    check(status == 0, "fs_initialize_networked returned %d", status);
    check(sim.connections_accepted >= 1, "simulator accepted a connection (%d)", sim.connections_accepted);

    fs_device_descriptor_t descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    fs_get_device_descriptors(&device, &descriptor);
    check(strcmp(descriptor.device_name, SIM_NAME) == 0, "device name '%s'", descriptor.device_name);
    check(strcmp(descriptor.device_sn, SIM_SN) == 0, "serial number '%s'", descriptor.device_sn);
    check(strcmp(descriptor.device_model, SIM_MODEL) == 0, "device model '%s'", descriptor.device_model);
    check(strcmp(descriptor.device_fw, SIM_FW) == 0, "firmware version '%s'", descriptor.device_fw);

    // -- 3. Stream --------------------------------------------------------------
    // Note: fs_start_stream() forwards the byte count from the TCP transmit,
    // so success is a positive count, not 0.
    status = fs_start_stream(&device);
    check(status > 0, "fs_start_stream returned %d", status);

    check(wait_for_queue_at_least(&device, 4, 5000), "at least 4 packets arrived in the queue");

    int queued = fs_get_raw_packet_queue_size(&device);
    if (queued >= 4)
    {
        fs_packet_union_t packets[4];
        for (int i = 0; i < 4; i++)
            fs_get_raw_packet_from_queue(&device, &packets[i], i);

        for (int i = 0; i < 4; i++)
        {
            check(packets[i].composite.type == C_PACKET_TYPE_AHRS,
                  "packet %d type %u (expected %d)", i, packets[i].composite.type, C_PACKET_TYPE_AHRS);
            check(fabsf(packets[i].composite.q0 - 1.0f) < 1e-6f,
                  "packet %d quaternion w = %f", i, packets[i].composite.q0);
            check(fabsf(packets[i].composite.acc_z - 9.81f) < 1e-4f,
                  "packet %d accel z = %f", i, packets[i].composite.acc_z);
        }
        for (int i = 1; i < 4; i++)
        {
            check(packets[i].composite.time > packets[i - 1].composite.time,
                  "packet %d timestamp %u not newer than %u",
                  i, packets[i].composite.time, packets[i - 1].composite.time);
        }
    }
    check(sim.packets_sent > 0, "simulator sent %u packet(s)", sim.packets_sent);

    // -- 4. Disconnect ----------------------------------------------------------
    status = fs_closedown(&device);
    check(status == 0, "fs_closedown returned %d", status);
    check(wait_for_int(&sim.connections_closed, 1, 2000),
          "simulator observed the disconnect (closed %d)", sim.connections_closed);
    check(sim.stream_on == 0, "simulator stopped streaming after disconnect");

    // -- 5. Reconnect: the simulator must be reusable --------------------------
    status = fs_initialize_networked(&device, "127.0.0.1");
    check(status == 0, "second fs_initialize_networked returned %d", status);
    status = fs_start_stream(&device);
    check(status > 0, "second fs_start_stream returned %d", status);
    check(wait_for_queue_at_least(&device, 2, 5000), "second stream delivered packets");
    status = fs_closedown(&device);
    check(status == 0, "second fs_closedown returned %d", status);
    check(wait_for_int(&sim.connections_closed, 2, 2000),
          "simulator observed the second disconnect (closed %d)", sim.connections_closed);

    // -- Tear down --------------------------------------------------------------
    sim.stop = 1;
    pthread_join(broadcast_thread, NULL);
    pthread_join(server_thread, NULL);
    close(sim.udp_broadcast_sock);

    if (g_failures == 0)
        printf("\n✅ Simulated device enumerated, connected, streamed and disconnected cleanly.\n");
    else
        printf("\n❌ %d check(s) failed.\n", g_failures);

    return g_failures;
}