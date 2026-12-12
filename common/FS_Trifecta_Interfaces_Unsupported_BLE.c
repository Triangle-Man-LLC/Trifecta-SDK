/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Shared "this platform has no BLE" backend.
///
/// Exists so a platform without Bluetooth still links, and so the reason is recorded in one
/// place instead of being rediscovered at runtime. Nothing here pretends to work.
///
/// @note Android and Windows do have radios, but not reachable ones from here.
/// Android's BLE lives in BluetoothGatt behind JNI, and Windows' in WinRT behind a COM
/// apartment. Both are real ports rather than gaps in this file; they are named here so the
/// absence reads as a decision instead of an oversight.
///
/// @note This file is I2C-free on purpose.
/// It defines only the fs_*ble* symbols, so a platform can compile this alongside its own
/// I2C backend (or its own BLE backend) without duplicate definitions. See
/// FS_Trifecta_Interfaces_Unsupported_I2C.c for the matching I2C stub.

#include "FS_Trifecta.h"
#include "FS_Trifecta_Defs_BLE.h"
#include "FS_Trifecta_Interfaces.h"

/// @brief Whether the platform has any BLE capability.
/// @return 0 if BLE is supported, -1 if not.
int fs_platform_supported_ble()
{
    return -1;
}

/// @brief Scans for nearby Trifecta devices and fills in their addresses.
/// @param ip_addr_list Buffer of at least FS_MAX_NUMBER_DEVICES address strings.
/// @param num_devices On input the capacity, on output the number found.
/// @param timeout_micros How long to scan for.
/// @return Number of devices discovered, or a negative error code on failure.
ssize_t fs_ble_scan_for_devices(char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_TRIFECTA_BLE_ADDR_STR_LENGTH], int *num_devices, int timeout_micros)
{
    (void)ip_addr_list;
    (void)num_devices;
    (void)timeout_micros;
    return -1;
}

/// @brief Connects to the device over BLE and performs GATT service discovery.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_init_ble_driver(fs_device_info_t *device_handle)
{
    (void)device_handle;
    fs_log_critical("[Trifecta-BLE] BLE is not available on this platform!");
    return -1;
}

/// @brief Disconnects from the device and releases all BLE resources.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_shutdown_ble_driver(fs_device_info_t *device_handle)
{
    (void)device_handle;
    return 0;
}

/// @brief Enables telemetry notifications by writing the TELEMETRY CCCD.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_ble_subscribe_telemetry(fs_device_info_t *device_handle)
{
    (void)device_handle;
    fs_log_critical("[Trifecta-BLE] BLE is not available on this platform!");
    return -1;
}

/// @brief Writes a command string to the device's COMMANDS characteristic.
/// @param device_handle Pointer to the device information structure.
/// @param tx_buffer Pointer to the data buffer to transmit.
/// @param length_bytes Number of bytes to transmit.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes sent on success, or a negative error code on failure.
ssize_t fs_transmit_ble(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)device_handle;
    (void)tx_buffer;
    (void)length_bytes;
    (void)timeout_micros;
    return -1;
}

/// @brief Receives the next telemetry notification from the device.
/// @param device_handle Pointer to the device information structure.
/// @param rx_buffer Pointer to the buffer to store received data.
/// @param length_bytes Maximum bytes to receive.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes received, 0 on timeout, or a negative error code on failure.
ssize_t fs_receive_ble(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)device_handle;
    (void)rx_buffer;
    (void)length_bytes;
    (void)timeout_micros;
    return -1;
}

/// @brief Attempts to reconnect to the device over BLE.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_attempt_reconnect_ble(fs_device_info_t *device_handle)
{
    (void)device_handle;
    return -1;
}