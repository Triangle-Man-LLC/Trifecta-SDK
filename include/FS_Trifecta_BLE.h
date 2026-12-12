/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_BLE_H
#define TRIFECTA_BLE_H

#include "FS_Trifecta_Defs.h"
#include "FS_Trifecta_Interfaces.h"

#include "FS_Trifecta_Device.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /// @brief Scan for and connect to a Trifecta peripheral over BLE.
    ///
    /// Runs service discovery on success, resolves the telemetry/command/informational
    /// characteristic handles, and requests a large ATT MTU. Does not subscribe to
    /// notifications; call fs_ble_start() for that.
    /// @param device_handle Handle to the BLE device.
    /// @return Status of the connect sequence (0 for success, negative for failure).
    int fs_ble_connect(fs_device_info_t *device_handle);

    /// @brief Subscribes to telemetry notifications and starts the device stream.
    ///
    /// Order matters: the firmware only sends notifications to a connection whose CCCD is
    /// enabled, so the subscription must precede the stream command. Subscribing first and
    /// failing to start leaves a harmless subscription; the reverse would burn a full MTU
    /// worth of notifications into a connection nobody is reading.
    /// @param device_handle Handle to the BLE device.
    /// @return Status of the start sequence (0 for success, negative for failure).
    int fs_ble_start(fs_device_info_t *device_handle);

    /// @brief Stops the device stream, unsubscribes, and disconnects.
    /// @param device_handle Handle to the BLE device.
    /// @return Status of the exit sequence (0 for success, negative for failure).
    int fs_ble_exit(fs_device_info_t *device_handle);

    /// @brief Sends a command string to the device over the GATT command characteristic.
    /// @param device_handle Handle to the BLE device.
    /// @param message Command string to transmit.
    /// @param len Length of the message in bytes.
    /// @return Status of the command transmission (0 for success, -1 for failure).
    int fs_ble_send_message(fs_device_info_t *device_handle, char *message, size_t len);

    /// @brief Requests a device restart over BLE.
    /// @param device_handle Handle to the BLE device.
    /// @return Status of the restart command (0 for success, -1 for failure).
    int fs_ble_device_restart(fs_device_info_t *device_handle);

    /// @brief Drains pending telemetry notifications into the device's packet queue.
    ///
    /// Notifications are delivered by the platform's BLE stack into a backend-held buffer;
    /// this moves one through fs_device_parse_packet() so the usual accessors work. Backends
    /// with an event callback may not need this, but a polling caller must invoke it for
    /// packets to appear.
    /// @param device_handle Handle to the BLE device.
    /// @return 1 if a packet was read and enqueued, 0 if nothing was pending (normal, not an
    ///         error), or a negative error code.
    int fs_ble_poll_packets(fs_device_info_t *device_handle);

    /// @brief True if a telemetry notification would fit inside the negotiated ATT MTU.
    ///
    /// An ATT notification carries at most (MTU - 3) bytes and NimBLE does not fragment, so a
    /// telemetry packet larger than that is silently dropped by the stack rather than truncated.
    /// The firmware's composite packet needs an MTU above 148; this exposes that as a boolean
    /// so callers can warn before telemetry appears to work but deliver nothing.
    /// @param device_handle Handle to the BLE device.
    /// @return true if the current MTU can carry the telemetry packet.
    bool fs_ble_mtu_sufficient(fs_device_info_t *device_handle);

#ifdef __cplusplus
}
#endif

#endif