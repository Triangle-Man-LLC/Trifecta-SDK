/* test_gnss_support.c
 *
 * Unit tests for the GNSS support surface of the Trifecta driver:
 *   - fs_lat_long_from_packet / fs_velocity_from_packet on every packet
 *     layout (GNSS fields only exist on C2 and C642 layouts).
 *   - fs_gnss_status_from_packet (diagnostic flag bitmask) on all layouts.
 *   - fs_heading_from_packet (yaw from quaternion).
 *   - Device-level fs_get_position / fs_get_velocity /
 *     fs_get_device_diagnostics, including the regression that C/S layouts
 *     must NOT be read through the composite2 union member (that used to
 *     return overlapping garbage instead of -1).
 *
 * All packets are synthesized on the stack; no device required.
 */

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "FS_Trifecta.h"

static int g_failures = 0;

static void check(int cond, const char *msg)
{
    if (cond)
        printf("  ok: %s\n", msg);
    else
    {
        printf("  FAIL: %s\n", msg);
        g_failures++;
    }
}

#define APPROX(a, b, tol) (fabs((double)(a) - (double)(b)) <= (tol))

/* Known GNSS payload shared by the long-format test packets. */
#define TEST_LAT 37.4275
#define TEST_LON -122.1697
#define TEST_ALT 15.25
#define TEST_VX 1.5f
#define TEST_VY -2.25f
#define TEST_VZ 0.75f
#define TEST_FLAGS (FS_DEVICE_DIAG_GNSS_AVAILABLE | FS_DEVICE_DIAG_GNSS_RTK_MB | FS_DEVICE_DIAG_UTC_SYNCED)

static void fill_common(fs_packet_union_t *pkt, uint8_t type, uint8_t diag)
{
    memset(pkt, 0, sizeof(*pkt));
    pkt->composite.type = type; // type byte is at offset 0 in every layout
    pkt->composite.q0 = 1.0f;   // identity orientation

    /* diagnostic_flag lives at a layout-dependent offset, so it must be
       written through the member that matches the packet type. */
    switch (type)
    {
    case S_PACKET_TYPE_IMU:
    case S_PACKET_TYPE_AHRS:
    case S_PACKET_TYPE_RESERVED:
    case S_PACKET_TYPE_INS:
        pkt->regular.diagnostic_flag = diag;
        break;
    case C64_PACKET_TYPE_IMU:
    case C64_PACKET_TYPE_AHRS:
    case C64_PACKET_TYPE_RESERVED:
    case C64_PACKET_TYPE_INS:
        pkt->composite64.diagnostic_flag = diag;
        break;
    case S64_PACKET_TYPE_IMU:
    case S64_PACKET_TYPE_AHRS:
    case S64_PACKET_TYPE_RESERVED:
    case S64_PACKET_TYPE_INS:
        pkt->regular64.diagnostic_flag = diag;
        break;
    case C2_PACKET_TYPE_IMU:
    case C2_PACKET_TYPE_AHRS:
    case C2_PACKET_TYPE_RESERVED:
    case C2_PACKET_TYPE_INS:
        pkt->composite2.diagnostic_flag = diag;
        break;
    case C642_PACKET_TYPE_IMU:
    case C642_PACKET_TYPE_AHRS:
    case C642_PACKET_TYPE_RESERVED:
    case C642_PACKET_TYPE_INS:
        pkt->composite64_2.diagnostic_flag = diag;
        break;
    default: // C-family short layout
        pkt->composite.diagnostic_flag = diag;
        break;
    }
}

static void test_c2_packet_accessors(void)
{
    printf("TEST: C2 (long format) GNSS accessors\n");

    fs_packet_union_t pkt;
    fill_common(&pkt, C2_PACKET_TYPE_INS, TEST_FLAGS);
    pkt.composite2.rx = TEST_LAT;
    pkt.composite2.ry = TEST_LON;
    pkt.composite2.rz = TEST_ALT;
    pkt.composite2.vx = TEST_VX;
    pkt.composite2.vy = TEST_VY;
    pkt.composite2.vz = TEST_VZ;

    fs_vector3_d_t llh;
    check(fs_lat_long_from_packet(&pkt, &llh) == 0 &&
              APPROX(llh.x, TEST_LAT, 1e-9) && APPROX(llh.y, TEST_LON, 1e-9) &&
              APPROX(llh.z, TEST_ALT, 1e-9),
          "lat/long/height read from C2 packet");

    fs_vector3_t vel;
    check(fs_velocity_from_packet(&pkt, &vel) == 0 &&
              APPROX(vel.x, TEST_VX, 1e-6) && APPROX(vel.y, TEST_VY, 1e-6) &&
              APPROX(vel.z, TEST_VZ, 1e-6),
          "velocity read from C2 packet");

    uint8_t flags = 0;
    check(fs_gnss_status_from_packet(&pkt, &flags) == 0 && flags == TEST_FLAGS,
          "diagnostic flags read from C2 packet");

    float heading = -1.0f;
    check(fs_heading_from_packet(&pkt, &heading) == 0 && APPROX(heading, 0.0, 1e-3),
          "identity quaternion yields heading 0");
}

static void test_c642_packet_accessors(void)
{
    printf("TEST: C642 (long format, 64-bit UTC) GNSS accessors\n");

    fs_packet_union_t pkt;
    fill_common(&pkt, C642_PACKET_TYPE_INS, TEST_FLAGS);
    pkt.composite64_2.time = 1767225600123ULL; // 2026-01-01 00:00:00.123 UTC
    pkt.composite64_2.rx = TEST_LAT;
    pkt.composite64_2.ry = TEST_LON;
    pkt.composite64_2.rz = TEST_ALT;
    pkt.composite64_2.vx = TEST_VX;
    pkt.composite64_2.vy = TEST_VY;
    pkt.composite64_2.vz = TEST_VZ;

    fs_vector3_d_t llh;
    check(fs_lat_long_from_packet(&pkt, &llh) == 0 &&
              APPROX(llh.x, TEST_LAT, 1e-9) && APPROX(llh.y, TEST_LON, 1e-9) &&
              APPROX(llh.z, TEST_ALT, 1e-9),
          "lat/long/height read from C642 packet");

    fs_vector3_t vel;
    check(fs_velocity_from_packet(&pkt, &vel) == 0 &&
              APPROX(vel.x, TEST_VX, 1e-6) && APPROX(vel.y, TEST_VY, 1e-6) &&
              APPROX(vel.z, TEST_VZ, 1e-6),
          "velocity read from C642 packet");

    uint8_t flags = 0;
    check(fs_gnss_status_from_packet(&pkt, &flags) == 0 && flags == TEST_FLAGS,
          "diagnostic flags read from C642 packet");
}

static void test_short_format_rejects_gnss_fields(void)
{
    printf("TEST: C/S short-format packets carry no GNSS fields\n");

    const uint8_t types[] = {C_PACKET_TYPE_INS, S_PACKET_TYPE_INS,
                             C_PACKET_TYPE_RESERVED, S_PACKET_TYPE_RESERVED};

    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++)
    {
        fs_packet_union_t pkt;
        fill_common(&pkt, types[i], TEST_FLAGS);

        fs_vector3_d_t llh = {1.0, 1.0, 1.0};
        fs_vector3_t vel = {1.0f, 1.0f, 1.0f};
        char msg[64];
        snprintf(msg, sizeof(msg), "type %u: lat/long returns -1", types[i]);
        check(fs_lat_long_from_packet(&pkt, &llh) == -1, msg);
        snprintf(msg, sizeof(msg), "type %u: velocity returns -1", types[i]);
        check(fs_velocity_from_packet(&pkt, &vel) == -1, msg);

        /* Diagnostics and heading DO exist on short layouts. */
        uint8_t flags = 0;
        snprintf(msg, sizeof(msg), "type %u: diagnostics still readable", types[i]);
        check(fs_gnss_status_from_packet(&pkt, &flags) == 0 && flags == TEST_FLAGS, msg);
    }
}

static void test_heading_from_quaternion(void)
{
    printf("TEST: heading from quaternion\n");

    /* 90 deg yaw: q = (cos45, 0, 0, sin45) -> yaw = +90 deg by the
       driver's fs_q_to_euler_angles convention. */
    fs_packet_union_t pkt;
    fill_common(&pkt, C2_PACKET_TYPE_AHRS, 0);
    const float c = (float)(M_SQRT1_2);
    pkt.composite2.q0 = c;
    pkt.composite2.q3 = c;

    float heading = 0.0f;
    check(fs_heading_from_packet(&pkt, &heading) == 0 && APPROX(heading, 90.0, 1e-2),
          "90 deg yaw quaternion yields heading +90");

    /* NULL safety. */
    check(fs_heading_from_packet(NULL, &heading) == -1, "NULL packet rejected");
    check(fs_heading_from_packet(&pkt, NULL) == -1, "NULL output rejected");
}

static void test_device_level_getters(void)
{
    printf("TEST: device-level GNSS getters\n");

    fs_device_info_t dev;
    memset(&dev, 0, sizeof(dev));

    /* C2 INS packet on the "device". */
    fill_common(&dev.last_received_packet, C2_PACKET_TYPE_INS, TEST_FLAGS);
    dev.last_received_packet.composite2.rx = TEST_LAT;
    dev.last_received_packet.composite2.ry = TEST_LON;
    dev.last_received_packet.composite2.rz = TEST_ALT;
    dev.last_received_packet.composite2.vx = TEST_VX;
    dev.last_received_packet.composite2.vy = TEST_VY;
    dev.last_received_packet.composite2.vz = TEST_VZ;

    fs_vector3_d_t pos;
    fs_vector3_t vel;
    uint8_t flags = 0;
    check(fs_get_position(&dev, &pos) == 0 && APPROX(pos.x, TEST_LAT, 1e-9),
          "fs_get_position reads C2 packet");
    check(fs_get_velocity(&dev, &vel) == 0 && APPROX(vel.y, TEST_VY, 1e-6),
          "fs_get_velocity reads C2 packet");
    check(fs_get_device_diagnostics(&dev, &flags) == 0 && flags == TEST_FLAGS,
          "fs_get_device_diagnostics reads C2 packet");

    /* Regression: a short-format (C) INS packet must be rejected, not
       read through the overlapping composite2 member. */
    fill_common(&dev.last_received_packet, C_PACKET_TYPE_INS, TEST_FLAGS);
    check(fs_get_position(&dev, &pos) == -1,
          "fs_get_position rejects short-format packets (was garbage read)");
    check(fs_get_velocity(&dev, &vel) == -1,
          "fs_get_velocity rejects short-format packets (was garbage read)");
    check(fs_get_device_diagnostics(&dev, &flags) == 0 && flags == TEST_FLAGS,
          "fs_get_device_diagnostics still works on short-format packets");
}

static void test_set_date_time_validation(void)
{
    printf("TEST: fs_set_date_time argument validation\n");

    /* NULL device handle is rejected before any command is built. */
    check(fs_set_date_time(NULL, 1, 1, 2026, 0, 0, 0, 0, 0) == -1,
          "NULL device handle rejected");
}

int main(void)
{
    test_c2_packet_accessors();
    test_c642_packet_accessors();
    test_short_format_rejects_gnss_fields();
    test_heading_from_quaternion();
    test_device_level_getters();
    test_set_date_time_validation();

    if (g_failures == 0)
        printf("\nALL GNSS-SUPPORT TESTS PASSED\n");
    else
        printf("\n%d CHECK(S) FAILED\n", g_failures);

    return g_failures == 0 ? 0 : 1;
}