/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_DEFS_H
#define TRIFECTA_DEFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <inttypes.h>
#include <math.h>
#include <time.h>

#include "FS_Trifecta_Defs_Platform_Types.h"
#include "FS_Trifecta_Defs_Packets.h"
#include "FS_Trifecta_Defs_J1939.h"
#include "FS_Trifecta_Defs_I2C.h"
#include "FS_Trifecta_Defs_BLE.h"
#include "FS_Trifecta_Defs_Communication.h"
#include "FS_Trifecta_Defs_Ringbuffer.h"
#include "FS_Trifecta_Defs_Mutex.h"
#include "FS_Trifecta_Defs_Initializers.h"

#define FS_PI 3.14159265358979f

#define FS_MAX_NUMBER_DEVICES 16

#define FS_GYRO_SCALER_DPS 500
#define FS_ACCEL_SCALER_Gs 4

#define DEGREES_TO_RADIANS 0.0174533f

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum fs_device_id
    {
        FS_DEVICE_ID_UNKNOWN = 0,
        FS_DEVICE_ID_TK = 1,    // Trifecta-K (IMU - Unspecified)
        FS_DEVICE_ID_TK0 = 10,  // Trifecta-K0 (IMU - Compact version)
        FS_DEVICE_ID_TK1 = 11,  // Trifecta-K1 (IMU - Standard performance)
        FS_DEVICE_ID_TK2 = 12,  // Trifecta-K2 (IMU - High performance)
        FS_DEVICE_ID_TM = 2,    // Trifecta-M (GNSS/INS - Unspecified)
        FS_DEVICE_ID_TM0 = 20,  // Trifecta-M0 (RTK GNSS/INS - Single Antenna)
        FS_DEVICE_ID_TM1 = 21,  // Trifecta-M1 (RTK GNSS/INS - Dual antenna)
        FS_DEVICE_ID_TM2 = 22,  // Trifecta-M2 (RTK GNSS/INS - Dual antenna)
        FS_DEVICE_ID_STV = 3,   // Super Trifecta (Unspecified)
        FS_DEVICE_ID_STV1 = 31, // Super Trifecta 1
        FS_DEVICE_ID_STV2 = 32, // Super Trifecta 2
    } fs_device_id_t;

    typedef enum fs_run_status
    {
        FS_RUN_STATUS_ERROR = -1,
        FS_RUN_STATUS_IDLE = 0,
        FS_RUN_STATUS_RUNNING = 1,
    } fs_run_status_t;

    typedef struct fs_driver_config
    {
        bool use_serial_interrupt_mode;    // If TRUE, and the platform supports it, then use serial interrupt mode instead of polling
        int serial_data_ready_gpio;        // If the serial interrupt mode is enabled, this is the GPIO corresponding to data ready pin.
        int background_task_priority;      // Priority of the background task for obtaining updates from the device (leave as -1 if no preference)
        int background_task_core_affinity; // Core to pin the background task to (leave as -1 if no preference)
        int read_timeout_micros;           // How long to wait (microseconds) to read data
        int task_wait_ms;                  // How long to wait in between updates of the background task
        int task_stack_size_bytes;         // How much to allocate to the background task
    } fs_driver_config_t;

    typedef struct fs_device_params
    {
        fs_communication_mode_t communication_mode; // Selected communication mode (how this driver is interfacing with the device)
        fs_run_status_t status;                     // 0 = UNINITIALIZED/STOPPED, 1 = RUNNING, -1 = ERROR
        int all_enabled_interfaces;
        char ip_addr[39];
        char ssid[32];
        char ssid_ap[32];
        char pw_ap[64];
        int tcp_port;
        int udp_port;
        fs_sock_t tcp_sock;
        fs_sock_t udp_sock;
        char serial_path[128];          // E.g. "COM<X>" on Windows and "/dev/ttyACM*" on Linux. Not used on most embedded platforms.
        fs_serial_handle_t serial_port; // Opaque handle on Windows and Linux, user interacts with it usually only on embedded platforms.
        int32_t baudrate;
        int32_t ping;          // Time since last received communication from device
        uint64_t hp_timestamp; // If serial interrupt mode is enabled, this enables accurate timestamping of most recent packet.

        // --- I2C mode (this driver is the bus master, the device is the slave) ---
        int i2c_address;       // 7-bit slave address, unshifted. See FS_TRIFECTA_I2C_DEFAULT_ADDRESS.
        int i2c_clock_hz;      // Bus clock in Hz; must match the firmware slave or data corrupts silently.
        int i2c_port;          // Controller/adapter number: I2C_NUM_1 on ESP-IDF and STM32, 1 for "/dev/i2c-1".
        fs_i2c_handle_t i2c_handle; // Platform handle: a Linux/Android file descriptor, NULL elsewhere.
        int i2c_sda_gpio;      // Embedded only, -1 where the pins are fixed by the SoC or unused.
        int i2c_scl_gpio;      // Embedded only, -1 where the pins are fixed by the SoC or unused.
        char i2c_path[128];    // Bus path where the platform needs one, e.g. "/dev/i2c-1".
        bool i2c_driver_open;  // True once the backend has installed a driver; guards shutdown.

        // --- BLE mode (this driver is the GATT client, the device is the peripheral) ---
        char ble_addr[FS_TRIFECTA_BLE_ADDR_STR_LENGTH]; // Remote MAC, e.g. "AA:BB:CC:DD:EE:FF".
        fs_ble_handle_t ble_conn; // Opaque GATT connection handle, managed by the backend.
        uint16_t ble_mtu;         // Negotiated ATT MTU. Zero until discovery completes.
        uint16_t ble_handle_telemetry;   // Resolved characteristic handles from service discovery.
        uint16_t ble_handle_commands;    // Zero means "not yet resolved"; do not write to it.
        uint16_t ble_handle_informational;
        bool ble_telemetry_subscribed;   // True once the CCCD write enabled notifications.
    } fs_device_params_t;

    typedef struct fs_device_descriptor
    {
        fs_device_id_t device_id; // Unique identifier for the device type
        char device_name[32];     //
        char device_fw[32];       //
        char device_desc[64];     //
        char device_sn[32];       //
        char device_model[32];    //
    } fs_device_descriptor_t;

    FS_RINGBUFFER_DECLARE(fs_packet_union_t, fs_packet_ringbuffer_t, FS_MAX_PACKET_QUEUE_LENGTH);
    FS_RINGBUFFER_DECLARE(fs_command_info_t, fs_command_ringbuffer_t, FS_MAX_CMD_QUEUE_LENGTH);
    FS_RINGBUFFER_DECLARE(uint8_t, fs_bytes_ringbuffer_t, FS_MAX_DATA_LENGTH);

    /// @brief Device information container
    typedef struct fs_device_info
    {
        fs_device_descriptor_t device_descriptor; // Device name, etc.

        fs_device_params_t device_params; // Do not modify this, it is managed in backend.
        fs_driver_config_t driver_config; // Device driver configuration (each device has its own thread spawned unless interrupt mode is active)

        fs_mutex_t lock;                    // Do not modify this, it is managed in backend.
        fs_thread_t background_task_handle; // Do not modify this, it is managed in backend.

        fs_packet_union_t last_received_packet; // The most recent packet from the device (read-only)

        fs_bytes_ringbuffer_t data_buffer;       // Do not modify this, it is managed in backend.
        fs_packet_ringbuffer_t packet_buf_queue; // Packet queue buffer for the device (read-only)
        fs_command_ringbuffer_t command_queue;   // Command buffer for the device (read-only)

        void *save_context; // If saving data to file, this is used internally for holding save context
    } fs_device_info_t;

    static inline size_t fs_safe_strnlen(const char *s, size_t maxlen)
    {
        size_t i = 0;
        while (i < maxlen && s[i] != '\0')
            ++i;
        return i;
    }

    static inline void fs_safe_strncpy(char *dest, const char *src, size_t maxlen)
    {
        if (maxlen == 0 || dest == NULL || src == NULL)
            return;

        size_t i = 0;
        while (i < maxlen - 1 && src[i] != '\0')
        {
            dest[i] = src[i];
            ++i;
        }
        dest[i] = '\0';
    }

    /// @brief fgets() with bound checks
    /// @return 1 = success, 0 = EOF (no data read), -1 = line too long (truncated), -2 = read error
    static inline int fs_safe_fgets(FILE *fp, char *buf, size_t buf_size)
    {
        if (!fp || !buf || buf_size < 2)
            return -2;

        size_t idx = 0;
        int c;

        while ((c = fgetc(fp)) != EOF)
        {
            if (idx < buf_size - 1)
            {
                buf[idx++] = (char)c;
            }
            else
            {
                // Buffer full — discard until newline
                while (c != '\n' && c != EOF)
                    c = fgetc(fp);

                buf[buf_size - 1] = '\0';
                return -1; // truncated
            }

            if (c == '\n')
                break;
        }

        if (idx == 0 && c == EOF)
            return 0; // EOF, no data

        buf[idx] = '\0';
        return 1;
    }

#ifdef __cplusplus
}
#endif

#endif