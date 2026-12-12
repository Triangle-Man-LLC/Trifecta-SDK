/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_INTERFACES_H
#define TRIFECTA_INTERFACES_H

#include "FS_Trifecta_Defs.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /// -- Platform-specific methods --
    /// -- Be sure to implement these when porting to a new platform --

    /// @brief Initializes a TCP network driver for the given device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_init_network_tcp_driver(fs_device_info_t *device_handle);

    /// @brief Initializes a UDP network driver for the given device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_init_network_udp_driver(fs_device_info_t *device_handle);

    /// @brief Initializes a serial communication driver for the given device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_init_serial_driver(fs_device_info_t *device_handle);

    /// @brief Whether interrupt-driven UART etc. is supported by the platform.
    /// Many RTOSes support this, but Linux does not, etc.
    /// @return OR FLAG of serial interfaces which support interrupts.
    /// If the return is FS_COMMUNICATION_MODE_UNINITIALIZED, then no interrupt-driven serial is allowed.
    int fs_platform_supported_serial_interrupts();

    /// @brief Start serial in interrupt mode on platforms that support it.
    /// This enables more precise and low latency serial reads than polling.
    /// It works by using the DRDY notification of the GPIO.
    /// @param device_handle
    /// @return 0 on success, -1 on fail (e.g. not supported on platform)
    int fs_init_serial_interrupts(fs_device_info_t *device_handle);

    /// @brief Wait for the next serial interrupt on the device handle.
    /// This will yield the task until the interrupt has occurred.
    /// @param device_handle
    /// @return 0 on success, -1 on fail (e.g. not supported on platform)
    int fs_wait_until_next_serial_interrupt(fs_device_info_t *device_handle);

    /// @brief Platform-specific start thread given a function handle.
    /// @param thread_func Pointer to the thread function handle.
    /// @param params Parameters to pass to the thread function.
    /// @param thread_running_flag Pointer to the flag used to indicate thread status.
    /// @param thread_handle_ptr Pointer to the task handle.
    /// @param stack_size Size of the stack allocated for the thread.
    /// @param priority Priority level of the thread.
    /// @param core_affinity -1 for indifference, else preferred core number
    /// @return Status of the thread creation (0 for success, -1 for failure).
    int fs_thread_start(fs_thread_func_t (*thread_func)(void *), void *params, fs_run_status_t *thread_running_flag, fs_thread_t *thread_handle, size_t stack_size, int priority, int core_affinity);

    /// @brief Exits the currently running thread.
    /// @param thread_handle Pointer to the thread handle.
    /// Some platforms (e.g. FreeRTOS) allow forceful deletion of the thread using the handle,
    /// while most POSIX and std::thread implementations do not. If unused, use NULL.
    /// @return 0 on success, or a negative error code on failure.
    int fs_thread_exit(void *thread_handle);

    /// @brief Listens for UDP broadcasts from devices on the network and retrieves their IP addresses.
    /// This is useful for device discovery when the IP address is not known beforehand.
    /// @param ip_addr_list 
    /// @param num_devices 
    /// @param timeout_micros 
    /// @return Number of devices discovered on success, or a negative error code on failure.
    ssize_t fs_listen_for_udp_broadcasts(char ip_addr_list[FS_MAX_NUMBER_DEVICES][64], int timeout_micros);
    
    /// @brief Sends data via TCP to the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @param tx_buffer Pointer to the data buffer to transmit.
    /// @param length_bytes Number of bytes to transmit.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes sent on success, or a negative error code on failure.
    ssize_t fs_transmit_networked_tcp(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Sends data via UDP to the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @param tx_buffer Pointer to the data buffer to transmit.
    /// @param length_bytes Number of bytes to transmit.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes sent on success, or a negative error code on failure.
    ssize_t fs_transmit_networked_udp(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Sends data via serial communication to the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @param tx_buffer Pointer to the data buffer to transmit.
    /// @param length_bytes Number of bytes to transmit.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes sent on success, or a negative error code on failure.
    ssize_t fs_transmit_serial(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Receives data via TCP from the specified device.
    /// @param device_list Pointer to the list of connected devices.
    /// @param device_handle Pointer to the device that received the message.
    /// @param rx_buffer Pointer to the buffer to store received data.
    /// @param length_bytes Number of bytes to receive.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes received on success, or a negative error code on failure.
    ssize_t fs_receive_networked_tcp(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Receives data via UDP from the specified device.
    /// @param device_list Pointer to the list of connected devices.
    /// @param device_handle Pointer to the device that received the message.
    /// @param rx_buffer Pointer to the buffer to store received data.
    /// @param length_bytes Number of bytes to receive.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes received on success, or a negative error code on failure.
    ssize_t fs_receive_networked_udp(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Receives data via serial communication from the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @param rx_buffer Pointer to the buffer to store received data.
    /// @param length_bytes Number of bytes to receive.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes received on success, or a negative error code on failure.
    ssize_t fs_receive_serial(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Shuts down the TCP network driver for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_shutdown_network_tcp_driver(fs_device_info_t *device_handle);

    /// @brief Shuts down the UDP network driver for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_shutdown_network_udp_driver(fs_device_info_t *device_handle);

    /// @brief Shuts down the serial communication driver for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_shutdown_serial_driver(fs_device_info_t *device_handle);

    /// @brief Attempts to reconnect the TCP connection for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_attempt_reconnect_network_tcp(fs_device_info_t *device_handle);

    /// @brief Attempts to reconnect the UDP connection for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_attempt_reconnect_network_udp(fs_device_info_t *device_handle);

    /// @brief Attempts to reconnect the serial communication for the specified device.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_attempt_reconnect_serial(fs_device_info_t *device_handle);

    /// -- I2C: this driver is the bus master, the device is the slave --

    /// @brief Whether the platform can act as an I2C master at all.
    /// Follows the same convention as fs_platform_supported_serial_interrupts(): a device
    /// handle of a negative value means "not available on this platform", and callers must
    /// not attempt to open the bus. Desktop Windows has no usable general-purpose I2C
    /// master, so it reports unsupported rather than failing at runtime.
    /// @return 0 if I2C is supported, -1 if not.
    int fs_platform_supported_i2c();

    /// @brief Opens the I2C bus and selects the device's slave address.
    /// Stores the resulting bus handle in device_handle->device_params.i2c_port.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_init_i2c_driver(fs_device_info_t *device_handle);

    /// @brief Closes the I2C bus and releases the associated platform resources.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_shutdown_i2c_driver(fs_device_info_t *device_handle);

    /// @brief Writes raw bytes to the device over I2C.
    ///
    /// Used for control only. There is no telemetry path here: the device is a slave and
    /// cannot push, so all telemetry arrives via fs_receive_i2c().
    /// @param device_handle Pointer to the device information structure.
    /// @param tx_buffer Pointer to the data buffer to transmit.
    /// @param length_bytes Number of bytes to transmit.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes sent on success, or a negative error code on failure.
    ssize_t fs_transmit_i2c(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Reads raw bytes from the device over I2C.
    ///
    /// I2C carries no framing, so the caller must request exactly
    /// FS_TRIFECTA_I2C_PACKET_LENGTH bytes in a single transaction. Because the device
    /// only pushes a sample when it has one, a read may legitimately find the slave buffer
    /// empty; backends must report that as a miss rather than returning all-0xFF bytes,
    /// which would be indistinguishable from real data to the packet parser.
    /// @param device_handle Pointer to the device information structure.
    /// @param rx_buffer Pointer to the buffer to store received data.
    /// @param length_bytes Number of bytes to receive.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes received on success, 0 if no sample was pending, or a
    ///         negative error code on failure.
    ssize_t fs_receive_i2c(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros);

    /// -- BLE: this driver is the GATT client, the device is the peripheral --

    /// @brief Whether the platform has any BLE capability.
    /// @return 0 if BLE is supported, -1 if not.
    int fs_platform_supported_ble();

    /// @brief Scans for nearby Trifecta devices and fills in their addresses.
    ///
    /// Discovery is inherently platform-specific and blocking for the duration of the scan.
    /// Backends should filter on FS_TRIFECTA_BLE_SERVICE_UUID so callers only see devices
    /// that actually run this firmware.
    /// @param ip_addr_list Buffer of at least FS_MAX_NUMBER_DEVICES address strings, each
    ///                      FS_TRIFECTA_BLE_ADDR_STR_LENGTH bytes. Receives MAC addresses.
    /// @param num_devices On input the capacity of ip_addr_list, on output the number found.
    /// @param timeout_micros How long to scan for.
    /// @return Number of devices discovered, or a negative error code on failure.
    ssize_t fs_ble_scan_for_devices(char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_TRIFECTA_BLE_ADDR_STR_LENGTH], int *num_devices, int timeout_micros);

    /// @brief Connects to the device over BLE and performs GATT service discovery.
    ///
    /// On success this resolves the three characteristic handles and requests the MTU from
    /// FS_TRIFECTA_BLE_REQUESTED_MTU. Notification subscription is a separate step
    /// (fs_ble_subscribe_telemetry) because it must happen after the caller is ready to
    /// receive, and because a failed subscription leaves the connection usable for commands.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_init_ble_driver(fs_device_info_t *device_handle);

    /// @brief Disconnects from the device and releases all BLE resources.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_shutdown_ble_driver(fs_device_info_t *device_handle);

    /// @brief Enables telemetry notifications by writing the TELEMETRY CCCD.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_ble_subscribe_telemetry(fs_device_info_t *device_handle);

    /// @brief Writes a command string to the device's COMMANDS characteristic.
    ///
    /// GATT writes are capped at MTU - 3 bytes; longer payloads must be rejected by the
    /// backend rather than silently truncated, or the device will parse a partial command.
    /// @param device_handle Pointer to the device information structure.
    /// @param tx_buffer Pointer to the data buffer to transmit.
    /// @param length_bytes Number of bytes to transmit.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes sent on success, or a negative error code on failure.
    ssize_t fs_transmit_ble(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Receives the next telemetry notification from the device.
    ///
    /// Notifications are delivered asynchronously by the platform stack, so this typically
    /// waits on a semaphore or callback rather than polling the bus. Returns 0 on timeout
    /// with nothing received.
    /// @param device_handle Pointer to the device information structure.
    /// @param rx_buffer Pointer to the buffer to store received data.
    /// @param length_bytes Maximum bytes to receive.
    /// @param timeout_micros Timeout for the operation in microseconds.
    /// @return Number of bytes received, 0 on timeout, or a negative error code on failure.
    ssize_t fs_receive_ble(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros);

    /// @brief Attempts to reconnect to the device over I2C.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_attempt_reconnect_i2c(fs_device_info_t *device_handle);

    /// @brief Attempts to reconnect to the device over BLE.
    /// @param device_handle Pointer to the device information structure.
    /// @return 0 on success, or a negative error code on failure.
    int fs_attempt_reconnect_ble(fs_device_info_t *device_handle);

    /// @brief Logs a formatted message to the output stream.
    /// @param format Format string for the log message.
    /// @param ... Additional arguments for the format string.
    /// @return 0 on success, or a negative error code on failure.
    int fs_log_output(const char *format, ...);

    /// @brief Logs a formatted message to the output stream,
    /// even if logging is disabled.
    /// @param format Format string for the log message.
    /// @param ... Additional arguments for the format string.
    /// @return 0 on success, or a negative error code on failure.
    int fs_log_critical(const char *format, ...);

    /// @brief Enables or disables logging.
    /// @param do_log Set to true to enable logging, false to disable it.
    /// @return 0 on success, or a negative error code on failure.
    int fs_toggle_logging(bool do_log);

    /// @brief Redirect logs to the indicated path.
    /// Only some platforms support this. (E.g. a filesystem needed.)
    /// @param context The path to store logs into.
    /// @return 0 on success, or a negative error code on failure.
    int fs_set_log_location(const char *directory);

    /// @brief Delays execution for a specified number of milliseconds.
    /// @param millis Number of milliseconds to delay.
    /// @return 0 on success, or a negative error code on failure.
    int fs_delay(int millis);

    /// @brief Delays execution until a specified time has elapsed.
    /// @param current_time Pointer to the current time value.
    /// @param millis Number of milliseconds to delay.
    /// @return 0 on success, or a negative error code on failure.
    int fs_delay_for(uint64_t *current_time, int millis);

    /// @brief Retrieves the current system time in milliseconds.
    /// @param current_time Pointer to store the current time.
    /// @return 0 on success, or a negative error code on failure.
    int fs_get_current_time(uint64_t *current_time);

    int fs_get_local_time(fs_tm_t *out);

#ifdef __cplusplus
}
#endif

#endif