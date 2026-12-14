/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_DEFS_PACKETS_H
#define TRIFECTA_DEFS_PACKETS_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#define FS_MAX_PACKET_QUEUE_LENGTH 16
#define FS_MAX_PACKET_LENGTH 256

#if defined(_MSC_VER)
#define FS_PACKED_BEGIN __pragma(pack(push, 1))
#define FS_PACKED_END __pragma(pack(pop))
#else
#define FS_PACKED_BEGIN
#define FS_PACKED_END __attribute__((packed))
#endif

#if defined(_MSC_VER)

    #ifdef __cplusplus
        // MSVC C++ mode: static_assert is available
        #define FS_STATIC_ASSERT(cond, msg) static_assert((cond), msg)
    #else
        // MSVC C mode: typedef trick WITHOUT token pasting the message
        #define FS_STATIC_ASSERT(cond, msg) \
            typedef char static_assertion_failed[(cond) ? 1 : -1]
    #endif

#elif defined(__cplusplus)

    // GCC/Clang C++
    #define FS_STATIC_ASSERT(cond, msg) static_assert((cond), msg)

#else

    // GCC/Clang C11 C
    #define FS_STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)

#endif


#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct fs_quaternion
    {
        float w; // Quaternion scalar term
        float x; // Quaternion vector term
        float y; // Quaternion vector term
        float z; // Quaternion vector term
    } fs_quaternion_t;

    typedef struct fs_vector3
    {
        float x;
        float y;
        float z;
    } fs_vector3_t;

    typedef struct fs_vector3_d
    {
        double x;
        double y;
        double z;
    } fs_vector3_d_t;

    typedef struct fs_vector3_i32
    {
        int32_t x;
        int32_t y;
        int32_t z;
    } fs_vector3_i32_t;

    typedef enum fs_gnss_position_format
    {
        FS_GNSS_PF_UNKNOWN = 0,
        FS_GNSS_PF_ECEF = 1,  // ECEF
        FS_GNSS_PF_WGS84 = 2, // Lat/long coordinate system
        FS_GNSS_PF_FIXED = 3, // Fixed point 32-bit
    } fs_gnss_position_format_t;

    /// @brief Type of packet indication
    typedef enum fs_packet_type
    {
        // Standard packet format, used by Trifecta-K0, K1, and K2.
        C_PACKET_TYPE_IMU = 0,      // IMU - raw acceleration and gyroscope measurements
        C_PACKET_TYPE_AHRS = 1,     // AHRS - IMU + orientation
        C_PACKET_TYPE_INS = 2,      // INS - GNSS/INS packets
        C_PACKET_TYPE_RESERVED = 3, //

        // Simplified packet format, currently reserved.
        S_PACKET_TYPE_IMU = 4,      // IMU - raw acceleration and gyroscope measurements
        S_PACKET_TYPE_AHRS = 5,     // AHRS - IMU + orientation
        S_PACKET_TYPE_INS = 6,      // INS - GNSS/INS packets
        S_PACKET_TYPE_RESERVED = 7, //

        // Long packet formats, used by Trifecta-M.
        C2_PACKET_TYPE_IMU = 8,       // IMU - raw acceleration and gyroscope measurements
        C2_PACKET_TYPE_AHRS = 9,      // AHRS - IMU + orientation
        C2_PACKET_TYPE_INS = 10,      // INS - GNSS/INS packets
        C2_PACKET_TYPE_RESERVED = 11, //

        // High-rate packet, comprised of raw data suitable for high-rate controls.
        HR_PACKET_TYPE_IMU = 21,        // IMU - raw acceleration and gyroscope measurements
        HR_PACKET_TYPE_RESERVED_1 = 22, //
        HR_PACKET_TYPE_RESERVED_2 = 23, //
        HR_PACKET_TYPE_RESERVED_3 = 24, //

        // Standard packet format, used by Trifecta-K0, K1, and K2. Version supporting 64-bit UTC timestamp.
        C64_PACKET_TYPE_IMU = 100,      // IMU - raw acceleration and gyroscope measurements
        C64_PACKET_TYPE_AHRS = 101,     // AHRS - IMU + orientation
        C64_PACKET_TYPE_INS = 102,      // INS - GNSS/INS packets
        C64_PACKET_TYPE_RESERVED = 103, //

        // Simplified packet format, currently reserved. Version supporting 64-bit UTC timestamp.
        S64_PACKET_TYPE_IMU = 104,      // IMU - raw acceleration and gyroscope measurements
        S64_PACKET_TYPE_AHRS = 105,     // AHRS - IMU + orientation
        S64_PACKET_TYPE_INS = 106,      // INS - GNSS/INS packets
        S64_PACKET_TYPE_RESERVED = 107, //

        // Long packet formats, used by Trifecta-M. Version supporting 64-bit UTC timestamp.
        C642_PACKET_TYPE_IMU = 108,      // IMU - raw acceleration and gyroscope measurements
        C642_PACKET_TYPE_AHRS = 109,     // AHRS - IMU + orientation
        C642_PACKET_TYPE_INS = 110,      // INS - GNSS/INS packets
        C642_PACKET_TYPE_RESERVED = 111, //

        // High-rate packet, comprised of raw data suitable for high-rate controls. Version supporting 64-bit UTC timestamp.
        HR64_PACKET_TYPE_IMU = 121,        // IMU - raw acceleration and gyroscope measurements
        HR64_PACKET_TYPE_RESERVED_1 = 122, //
        HR64_PACKET_TYPE_RESERVED_2 = 123, //
        HR64_PACKET_TYPE_RESERVED_3 = 124, //
    } fs_packet_type_t;

    /// @brief
    typedef enum fs_device_diagnostic_flags
    {
        FS_DEVICE_DIAG_UTC_SYNCED = 0x01,     // Clock is synchronized with UTC by means of GNSS
        FS_DEVICE_DIAG_GNSS_AVAILABLE = 0x02, // GNSS solution available (at least SPP)
        FS_DEVICE_DIAG_IMU_AVAILABLE = 0x04,  // IMU status OK
        FS_DEVICE_DIAG_GNSS_DGPS = 0x08,      // GNSS solution corrected by DGPS or SBAS
        FS_DEVICE_DIAG_GNSS_RTK_FLOAT = 0x10, // GNSS solution is RTK FLOAT
        FS_DEVICE_DIAG_GNSS_RTK_FIX = 0x20,   // GNSS solution is RTK FIX
        FS_DEVICE_DIAG_GNSS_RTK_MB = 0x40,    // GNSS RTK moving baseline solution acquired
        FS_DEVICE_DIAG_GNSS_RTK_EXT = 0x80,   // GNSS RTK is fixed on external base station (e.g. valid RTCM input received)
    } fs_device_diagnostic_flags_t;

    FS_PACKED_BEGIN
    struct fs_imu_composite_packet
    {
        uint8_t type;  // Packet type (0 = telemetry only, 1 = orientation only, 2 = orientation and velocity, 3 = orientation and positioning, 4 = GPS)
        uint32_t time; // Current time (in RTOS ticks)

        float ax0; // Unprocessed accelerometer value x
        float ay0; // Unprocessed accelerometer value y
        float az0; // Unprocessed accelerometer value z
        float gx0; // Unprocessed gyroscope value x
        float gy0; // Unprocessed gyroscope value y
        float gz0; // Unprocessed gyroscope value z

        float ax1; // Unprocessed accelerometer value x
        float ay1; // Unprocessed accelerometer value y
        float az1; // Unprocessed accelerometer value z
        float gx1; // Unprocessed gyroscope value x
        float gy1; // Unprocessed gyroscope value y
        float gz1; // Unprocessed gyroscope value z

        float ax2; // Unprocessed accelerometer value x
        float ay2; // Unprocessed accelerometer value y
        float az2; // Unprocessed accelerometer value z
        float gx2; // Unprocessed gyroscope value x
        float gy2; // Unprocessed gyroscope value y
        float gz2; // Unprocessed gyroscope value z

        float q0; // Quaternion orientation
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float omega_x0; // Compensated angular velocity [deg/s]
        float omega_y0;
        float omega_z0;

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_composite_packet fs_imu_composite_packet_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_composite_packet_t) == 145, "fs_imu_composite_packet_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_imu_regular_packet
    {
        uint8_t type;  // Packet type (see typedef packet_type_t)
        uint32_t time; // Current time (in RTOS ticks = milliseconds)

        float omega_x0; // Angular velocity x - deg/s
        float omega_y0; // Angular velocity y - deg/s
        float omega_z0; // Angular velocity z - deg/s

        float q0; // Quaternion for orientation of device
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float reserved_0_1; // Reserved for future use
        float reserved_0_2; //
        float reserved_0_3; //

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_regular_packet fs_imu_regular_packet_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_regular_packet_t) == 85, "fs_imu_regular_packet_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_imu_composite_packet_2
    {
        uint8_t type;  // Packet type (0 = telemetry only, 1 = orientation only, 2 = orientation and velocity, 3 = orientation and positioning, 4 = GPS)
        uint32_t time; // Current time (in RTOS ticks)

        float ax0; // Unprocessed accelerometer value x
        float ay0; // Unprocessed accelerometer value y
        float az0; // Unprocessed accelerometer value z
        float gx0; // Unprocessed gyroscope value x
        float gy0; // Unprocessed gyroscope value y
        float gz0; // Unprocessed gyroscope value z

        float ax1; // Unprocessed accelerometer value x
        float ay1; // Unprocessed accelerometer value y
        float az1; // Unprocessed accelerometer value z
        float gx1; // Unprocessed gyroscope value x
        float gy1; // Unprocessed gyroscope value y
        float gz1; // Unprocessed gyroscope value z

        float ax2; // Unprocessed accelerometer value x
        float ay2; // Unprocessed accelerometer value y
        float az2; // Unprocessed accelerometer value z
        float gx2; // Unprocessed gyroscope value x
        float gy2; // Unprocessed gyroscope value y
        float gz2; // Unprocessed gyroscope value z

        float q0; // Quaternion for orientation of device
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float omega_x0; // Compensated angular velocity [deg/s]
        float omega_y0;
        float omega_z0;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float vx; // Velocity [m s^-1] ENU frame
        float vy; //
        float vz; //

        double rx; // Position (deg latitude)
        double ry; // Position (deg longitude)
        double rz; // Height (m)

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_composite_packet_2 fs_imu_composite_packet_2_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_composite_packet_2_t) == 181, "fs_imu_composite_packet_2_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_imu_composite_packet_64
    {
        uint8_t type;  // Packet type (0 = telemetry only, 1 = orientation only, 2 = orientation and velocity, 3 = orientation and positioning, 4 = GPS)
        uint64_t time; // 64-bit timefield, capable of holding full UTC time

        float ax0; // Unprocessed accelerometer value x
        float ay0; // Unprocessed accelerometer value y
        float az0; // Unprocessed accelerometer value z
        float gx0; // Unprocessed gyroscope value x
        float gy0; // Unprocessed gyroscope value y
        float gz0; // Unprocessed gyroscope value z

        float ax1; // Unprocessed accelerometer value x
        float ay1; // Unprocessed accelerometer value y
        float az1; // Unprocessed accelerometer value z
        float gx1; // Unprocessed gyroscope value x
        float gy1; // Unprocessed gyroscope value y
        float gz1; // Unprocessed gyroscope value z

        float ax2; // Unprocessed accelerometer value x
        float ay2; // Unprocessed accelerometer value y
        float az2; // Unprocessed accelerometer value z
        float gx2; // Unprocessed gyroscope value x
        float gy2; // Unprocessed gyroscope value y
        float gz2; // Unprocessed gyroscope value z

        float q0; // Quaternion orientation
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float omega_x0; // Compensated angular velocity [deg/s]
        float omega_y0;
        float omega_z0;

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_composite_packet_64 fs_imu_composite_packet_64_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_composite_packet_64_t) == 149, "fs_imu_composite_packet_64_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_imu_regular_packet_64
    {
        uint8_t type;  // Packet type (see typedef packet_type_t)
        uint64_t time; // 64-bit timefield, capable of holding full UTC time

        float omega_x0; // Angular velocity x - deg/s
        float omega_y0; // Angular velocity y - deg/s
        float omega_z0; // Angular velocity z - deg/s

        float q0; // Quaternion for orientation of device
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float reserved_0_1; // Reserved for future use
        float reserved_0_2; //
        float reserved_0_3; //

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_regular_packet_64 fs_imu_regular_packet_64_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_regular_packet_64_t) == 89, "fs_imu_regular_packet_64_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_imu_composite_packet_64_2
    {
        uint8_t type;  // Packet type (0 = telemetry only, 1 = orientation only, 2 = orientation and velocity, 3 = orientation and positioning, 4 = GPS)
        uint64_t time; // 64-bit timefield, capable of holding full UTC time

        float ax0; // Unprocessed accelerometer value x
        float ay0; // Unprocessed accelerometer value y
        float az0; // Unprocessed accelerometer value z
        float gx0; // Unprocessed gyroscope value x
        float gy0; // Unprocessed gyroscope value y
        float gz0; // Unprocessed gyroscope value z

        float ax1; // Unprocessed accelerometer value x
        float ay1; // Unprocessed accelerometer value y
        float az1; // Unprocessed accelerometer value z
        float gx1; // Unprocessed gyroscope value x
        float gy1; // Unprocessed gyroscope value y
        float gz1; // Unprocessed gyroscope value z

        float ax2; // Unprocessed accelerometer value x
        float ay2; // Unprocessed accelerometer value y
        float az2; // Unprocessed accelerometer value z
        float gx2; // Unprocessed gyroscope value x
        float gy2; // Unprocessed gyroscope value y
        float gz2; // Unprocessed gyroscope value z

        float q0; // Quaternion for orientation of device
        float q1;
        float q2;
        float q3;

        float mag_x; // Magnetometer [mG]
        float mag_y;
        float mag_z;

        float omega_x0; // Compensated angular velocity [deg/s]
        float omega_y0;
        float omega_z0;

        float acc_x; // Compensated acceleration [m s^-2]
        float acc_y;
        float acc_z;

        float vx; // Velocity [m s^-1] ENU frame
        float vy; //
        float vz; //

        double rx; // Position (deg latitude)
        double ry; // Position (deg longitude)
        double rz; // Height (m)

        int16_t temperature[3]; // Temperature of the IMUs, scaled according to the RESCALE_TEMP_C_TO_INT16() macro

        int8_t device_motion_status; // == 1 if stationary, 2 if in motion, 0 if no status
        uint8_t diagnostic_flag;     // Bitflag of fs_device_diagnostic_flags_t showing the status

        int8_t reserved[3];        //
        int8_t c;                  // Reserved for future use
        float barometric_pressure; // Barometric pressure data [mbar]
    } FS_PACKED_END;
    typedef struct fs_imu_composite_packet_64_2 fs_imu_composite_packet_64_2_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_composite_packet_64_2_t) == 185, "fs_imu_composite_packet_64_2_t size mismatch");

    /// @brief High-rate IMU packet: raw per-sensor data and nothing else.
    ///
    /// Carries the unprocessed accelerometer and gyroscope values for each IMU,
    /// with no orientation, no compensated/denoised channels and no calibration
    /// applied, so that a host can do its own filtering or Allan-variance analysis
    /// on data the on-device filters have never seen.
    ///
    /// This is the payload behind HR_PACKET_TYPE_IMU. It is emitted only when the
    /// device is sampling faster than its pipeline runs, and only on the link that
    /// was asked for it (USB-CDC); see the raw-output commands.
    ///
    /// At 1 kHz this is 89 bytes per sample, about 89 kB/s before base64 framing
    /// (which adds a third). The 16-deep packet queue therefore holds only 16 ms of
    /// history, so a consumer that stalls will see gaps rather than back-pressure.
    FS_PACKED_BEGIN
    struct fs_imu_high_rate_packet
    {
        uint8_t type;  // Packet type, one of the HR_PACKET_TYPE_* values
        uint32_t time; // Current time (in RTOS ticks)

        /// @brief Count of high-rate samples produced since boot, incrementing by
        ///        one per packet. The packet queue drops its oldest entry when full,
        ///        so a receiver needs this to tell "no data" from "lost data"; the
        ///        time field cannot be relied on for it unless the RTOS tick rate
        ///        happens to equal the sample rate.
        uint32_t sample_index;

        float ax0; // Unprocessed accelerometer value x, IMU 0
        float ay0; // Unprocessed accelerometer value y, IMU 0
        float az0; // Unprocessed accelerometer value z, IMU 0
        float gx0; // Unprocessed gyroscope value x, IMU 0
        float gy0; // Unprocessed gyroscope value y, IMU 0
        float gz0; // Unprocessed gyroscope value z, IMU 0

        float ax1; // Unprocessed accelerometer value x, IMU 1
        float ay1; // Unprocessed accelerometer value y, IMU 1
        float az1; // Unprocessed accelerometer value z, IMU 1
        float gx1; // Unprocessed gyroscope value x, IMU 1
        float gy1; // Unprocessed gyroscope value y, IMU 1
        float gz1; // Unprocessed gyroscope value z, IMU 1

        float ax2; // Unprocessed accelerometer value x, IMU 2
        float ay2; // Unprocessed accelerometer value y, IMU 2
        float az2; // Unprocessed accelerometer value z, IMU 2
        float gx2; // Unprocessed gyroscope value x, IMU 2
        float gy2; // Unprocessed gyroscope value y, IMU 2
        float gz2; // Unprocessed gyroscope value z, IMU 2

        /// @brief Temperature of each IMU, scaled per RESCALE_TEMP_C_TO_INT16().
        ///        Present so the host can redo the temperature compensation itself;
        ///        the on-device path has already applied it by this point.
        int16_t temperature[3];

        uint8_t diagnostic_flag; // Bitflag of fs_device_diagnostic_flags_t
        uint8_t reserved;        // Reserved for future use
    } FS_PACKED_END;
    typedef struct fs_imu_high_rate_packet fs_imu_high_rate_packet_t;
    FS_STATIC_ASSERT(sizeof(fs_imu_high_rate_packet_t) == 89, "fs_imu_high_rate_packet_t size mismatch");

    FS_PACKED_BEGIN
    union fs_packet_union
    {
        fs_imu_composite_packet_t composite;
        fs_imu_regular_packet_t regular;
        fs_imu_composite_packet_2_t composite2;
        fs_imu_composite_packet_64_t composite64;
        fs_imu_regular_packet_64_t regular64;
        fs_imu_composite_packet_64_2_t composite64_2;
        fs_imu_high_rate_packet_t high_rate;
    } FS_PACKED_END;
    typedef union fs_packet_union fs_packet_union_t;
    FS_STATIC_ASSERT(sizeof(fs_packet_union_t) == 185, "fs_packet_union_t size mismatch");

    FS_PACKED_BEGIN
    struct fs_device_broadcast_information_packet
    {
        uint32_t magic_number; // == 0x88886868
        char device_name[32];  // Device name
        char device_ip[39];    // Device IP address in string format (supports IPv6)
    } FS_PACKED_END;
    typedef struct fs_device_broadcast_information_packet fs_device_broadcast_information_packet_t;

#ifdef __cplusplus
}
#endif

#endif