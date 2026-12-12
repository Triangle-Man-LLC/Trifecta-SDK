/// Example: live data streaming
/// Connects to a Trifecta device (over the network or via serial), starts
/// the data stream, and prints a short summary of each received packet.
///
/// Usage:
///   ./example_device_stream                    # auto-discover first network device
///   ./example_device_stream 192.168.1.50       # specific device by IP
///   ./example_device_stream /dev/ttyACM0       # serial device (Linux)
///   ./example_device_stream COM3               # serial device (Windows)

#include <stdio.h>
#include <string.h>

#include "FS_Trifecta.h"
#include "FS_Trifecta_Interfaces.h"

static int is_serial_path(const char *arg)
{
    return (arg[0] == '/') || (arg[0] == 'C' && arg[1] == 'O' && arg[2] == 'M');
}

int main(int argc, char **argv)
{
    const int duration_seconds = 5;

    char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_MAX_IP_ADDRESS_LENGTH];
    const char *connection = (argc > 1) ? argv[1] : NULL;

    // If no connection was given, discover the first device on the network.
    if (!connection)
    {
        ssize_t count = fs_obtain_network_devices_list(ip_addr_list, 1000000);
        if (count <= 0)
        {
            printf("[stream] No devices found on the network.\n");
            return 1;
        }
        connection = ip_addr_list[0];
        printf("[stream] Auto-discovered device at %s\n", connection);
    }

    // Statically allocate the device handle (preferred for native C/C++;
    // language bindings should use fs_export_allocate_device() instead).
    fs_device_info_t device = {0};

    int status;
    if (is_serial_path(connection))
    {
        printf("[stream] Connecting to serial device %s...\n", connection);
        status = fs_initialize_serial(&device, connection, FS_COMMUNICATION_MODE_UART);
    }
    else
    {
        printf("[stream] Connecting to networked device %s...\n", connection);
        status = fs_initialize_networked(&device, connection);
    }

    if (status != 0)
    {
        printf("[stream] Failed to initialize device (error %d)\n", status);
        return 10 + status;
    }

    // Print a short description of the device we connected to.
    fs_device_descriptor_t desc = {0};
    fs_get_device_descriptors(&device, &desc);
    printf("[stream] Connected: %s (model: %s, fw: %s, sn: %s)\n",
           desc.device_name, desc.device_model, desc.device_fw, desc.device_sn);

    // Start the asynchronous data stream.
    status = fs_start_stream(&device);
    if (status != 0)
    {
        printf("[stream] Failed to start stream (error %d)\n", status);
        fs_closedown(&device);
        return 20 + status;
    }

    // Drain packets for a few seconds, printing a summary of each one.
    printf("[stream] Streaming for %d seconds (Ctrl-C to stop early)...\n", duration_seconds);
    for (int elapsed = 0; elapsed < duration_seconds * 100; elapsed++)
    {
        fs_packet_union_t packet = {0};
        if (fs_pop_raw_packet_from_queue(&device, &packet) != 0)
        {
            fs_delay(10); // No packet available yet.
            continue;
        }

        // Extract the interesting fields via the packet helper functions.
        fs_vector3_t euler = {0};
        fs_vector3_t acceleration = {0};
        fs_vector3_t angular_velocity = {0};
        fs_euler_angles_from_packet(&packet, &euler);
        fs_acceleration_from_packet(&packet, &acceleration);
        fs_angular_velocity_from_packet(&packet, &angular_velocity);

        printf("[stream] t=%u  euler=(%7.2f, %7.2f, %7.2f)  "
               "acc=(%6.2f, %6.2f, %6.2f)  gyro=(%7.2f, %7.2f, %7.2f)",
               packet.composite.time,
               euler.x, euler.y, euler.z,
               acceleration.x, acceleration.y, acceleration.z,
               angular_velocity.x, angular_velocity.y, angular_velocity.z);

        // GNSS data is only present on long-format (C2/C642) packets.
        fs_vector3_d_t lat_long = {0};
        if (fs_lat_long_from_packet(&packet, &lat_long) == 0)
            printf("  lat/long=(%.7f, %.7f)  h=%.1fm", lat_long.x, lat_long.y, lat_long.z);

        uint8_t diagnostics = 0;
        if (fs_gnss_status_from_packet(&packet, &diagnostics) == 0)
            printf("  diag=0x%02X", diagnostics);

        printf("\n");
    }

    // Clean shutdown.
    fs_stop_stream(&device);
    fs_closedown(&device);

    printf("[stream] Done.\n");
    return 0;
}
