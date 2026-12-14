/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Platform-independent BLE GATT-client transport.
///
/// This is the only transport here where the driver is a client of something that initiates
/// the exchange: the device is a peripheral, so connecting means scanning for its address,
/// opening a GATT connection, discovering services, and resolving handles before a single
/// byte of telemetry can move. Those steps live in the backends; this file is the sequence
/// that is identical everywhere, plus the MTU rule that is easy to get wrong.
///
/// @note The MTU constraint is not advisory.
/// An ATT notification carries at most (MTU - 3) payload bytes, and NimBLE does not fragment
/// notifications - ble_att_clt_tx_notify() concatenates and transmits, and a too-long write
/// simply fails. The firmware's composite packet is 145 bytes, so telemetry is silently dead
/// unless the client negotiates an MTU above 148. Nothing errors at the application layer;
/// packets just never arrive. See fs_ble_start() and fs_ble_mtu_sufficient().

#include "FS_Trifecta.h"
#include "FS_Trifecta_BLE.h"

#include "FS_Trifecta_Interfaces.h"
#include "FS_Trifecta_Device.h"

#include <stdio.h>
#include <string.h>

/// @brief Sends a command string to the device over the GATT command characteristic.
///
/// Unlike the serial and I2C paths the leading terminator is not optional decoration here:
/// the firmware splits inbound writes on CMD_TERMINATOR, so a command must carry one to be
/// dispatched at all.
/// @param device_handle Handle to the BLE device.
/// @param message Command string to transmit.
/// @param len Length of the message in bytes.
/// @return Status of the command transmission (0 for success, -1 for failure).
int fs_ble_send_message(fs_device_info_t *device_handle, char *message, size_t len)
{
    if (device_handle == NULL || message == NULL || len == 0)
        return -1;

    // A GATT write is capped by the ATT MTU, and long writes require the prepare/execute
    // dance which the firmware does not implement. Commands are short, so refuse anything
    // oversized rather than letting the stack truncate it into an invalid command.
    if (len > FS_TRIFECTA_BLE_MAX_COMMAND_LENGTH)
    {
        fs_log_critical("[Trifecta-BLE] Command length %zu exceeds the maximum of %u bytes!",
                        len, (unsigned)FS_TRIFECTA_BLE_MAX_COMMAND_LENGTH);
        return -1;
    }

    if (!fs_ble_mtu_sufficient(device_handle) && len > 20)
    {
        // Below the default ATT MTU only ~20 bytes ride along. Short commands still work,
        // so this is a warning rather than a refusal.
        fs_log_output("[Trifecta-BLE] Sending a %zu-byte command over a %u-byte MTU; keep commands short until MTU exchange completes.",
                      len, (unsigned)device_handle->device_params.ble_mtu);
    }

    const ssize_t sent = fs_transmit_ble(device_handle, message, len, FS_TRIFECTA_BLE_TIMEOUT_MICROS);
    return sent == (ssize_t)len ? 0 : -1;
}

/// @brief Scan for and connect to a Trifecta peripheral over BLE.
///
/// Runs service discovery on success, resolves the telemetry/command/informational
/// characteristic handles, and requests a large ATT MTU. Does not subscribe to
/// notifications; call fs_ble_start() for that.
/// @param device_handle Handle to the BLE device.
/// @return Status of the connect sequence (0 for success, negative for failure).
int fs_ble_connect(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    if (!fs_platform_supported_ble())
    {
        fs_log_critical("[Trifecta-BLE] BLE is not supported on this platform!");
        return -1;
    }

    if (device_handle->device_params.status == FS_RUN_STATUS_RUNNING)
        return 0;

    if (device_handle->device_params.ble_addr[0] == '\0')
    {
        // No address means we have to find one. Scanning is the only way in, and it is slow
        // enough that callers should pass a known address when they have it.
        //
        // When several are found the first one wins. That is a deliberate simplification:
        // picking among them needs a policy (strongest RSSI? newest? user's choice?) that
        // belongs to the application, and silently choosing is better than connecting to an
        // arbitrary one without saying which.
        fs_log_output("[Trifecta-BLE] No address was specified, scanning for Trifecta devices...");

        char found[FS_MAX_NUMBER_DEVICES][FS_TRIFECTA_BLE_ADDR_STR_LENGTH];
        int capacity = FS_MAX_NUMBER_DEVICES;

        const ssize_t scanned = fs_ble_scan_for_devices(found, &capacity, FS_TRIFECTA_BLE_SCAN_TIMEOUT_MICROS);
        if (scanned <= 0)
        {
            fs_log_critical("[Trifecta-BLE] Scan found no devices!");
            return -1;
        }

        if (scanned > 1)
            fs_log_output("[Trifecta-BLE] Found %zd devices; connecting to the first (%s). Pass ble_addr explicitly to choose.",
                          scanned, found[0]);

        strncpy(device_handle->device_params.ble_addr,
                found[0],
                sizeof(device_handle->device_params.ble_addr) - 1);
    }

    if (fs_init_ble_driver(device_handle) != 0)
    {
        fs_log_critical("[Trifecta-BLE] Failed to initialize the BLE driver!");
        return -1;
    }

    if (device_handle->device_params.ble_handle_telemetry == 0)
    {
        fs_log_critical("[Trifecta-BLE] Service discovery did not find a telemetry characteristic!");
        fs_shutdown_ble_driver(device_handle);
        return -1;
    }

    device_handle->device_params.status = FS_RUN_STATUS_RUNNING;
    return 0;
}

/// @brief Subscribes to telemetry notifications and starts the device stream.
///
/// Order matters: the firmware only sends notifications to a connection whose CCCD is
/// enabled, so the subscription must precede the stream command. Subscribing first and
/// failing to start leaves a harmless subscription; the reverse would burn a full MTU
/// worth of notifications into a connection nobody is reading.
/// @param device_handle Handle to the BLE device.
/// @return Status of the start sequence (0 for success, negative for failure).
int fs_ble_start(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    if (device_handle->device_params.status != FS_RUN_STATUS_RUNNING)
    {
        fs_log_critical("[Trifecta-BLE] Cannot start: not connected!");
        return -1;
    }

    if (!device_handle->device_params.ble_telemetry_subscribed)
    {
        if (fs_ble_subscribe_telemetry(device_handle) != 0)
        {
            fs_log_critical("[Trifecta-BLE] Failed to subscribe to telemetry notifications!");
            return -1;
        }
        device_handle->device_params.ble_telemetry_subscribed = true;
    }

    // The MTU is negotiated after connecting, so by here it is settled. If it is still too
    // small the firmware will compute a 145-byte notification that the ATT layer cannot
    // carry, and every notification will fail without reaching this host. Say so loudly;
    // without this the symptom is indistinguishable from a broken device.
    if (!fs_ble_mtu_sufficient(device_handle))
    {
        fs_log_critical("[Trifecta-BLE] Negotiated MTU is %u but the telemetry packet needs at least %d. Telemetry will NOT be delivered - the device is not fragmenting. Raise the client's preferred MTU above %d.",
                        (unsigned)device_handle->device_params.ble_mtu,
                        FS_TRIFECTA_BLE_MIN_MTU_FOR_PACKET,
                        FS_TRIFECTA_BLE_MIN_MTU_FOR_PACKET);
        // Deliberately continue: the stream still starts, informational notifications and
        // command responses are small enough to work, and refusing here would hide that.
    }

    char message[12];
    int len = snprintf(message, sizeof(message), ";%c%d;", CMD_STREAM, 1);
    if (fs_ble_send_message(device_handle, message, (size_t)len) != 0)
    {
        fs_log_critical("[Trifecta-BLE] Failed to start the stream!");
        device_handle->device_params.ble_telemetry_subscribed = false;
        return -1;
    }

    return 0;
}

/// @brief Stops the device stream, unsubscribes, and disconnects.
/// @param device_handle Handle to the BLE device.
/// @return Status of the exit sequence (0 for success, negative for failure).
int fs_ble_exit(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    // Best effort: tell a live device to stop before dropping the link, so it does not keep
    // computing and dropping samples for the next client that connects.
    if (device_handle->device_params.status == FS_RUN_STATUS_RUNNING)
    {
        char message[12];
        int len = snprintf(message, sizeof(message), ";%c%d;", CMD_STREAM, 0);
        fs_ble_send_message(device_handle, message, (size_t)len);
    }

    fs_shutdown_ble_driver(device_handle);
    device_handle->device_params.ble_telemetry_subscribed = false;
    device_handle->device_params.ble_handle_telemetry = 0;
    device_handle->device_params.ble_handle_commands = 0;
    device_handle->device_params.ble_handle_informational = 0;
    device_handle->device_params.status = FS_RUN_STATUS_IDLE;
    return 0;
}

/// @brief Requests a device restart over BLE.
/// @param device_handle Handle to the BLE device.
/// @return Status of the restart command (0 for success, -1 for failure).
int fs_ble_device_restart(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    char message[12];
    int len = snprintf(message, sizeof(message), ";%c%d;", CMD_RESTART, 0);
    if (fs_ble_send_message(device_handle, message, (size_t)len) != 0)
    {
        fs_log_critical("[Trifecta-BLE] Failed to send the restart command!");
        return -1;
    }

    // The device reboots, so the connection drops underneath us. Drop every handle so the
    // next fs_ble_connect() rediscovers the GATT services from scratch rather than writing
    // to characteristics that no longer exist under the same identifiers.
    device_handle->device_params.ble_mtu = 0;
    device_handle->device_params.ble_telemetry_subscribed = false;
    device_handle->device_params.ble_handle_telemetry = 0;
    device_handle->device_params.status = FS_RUN_STATUS_IDLE;
    return 0;
}

/// @brief Drains pending telemetry notifications into the device's packet queue.
///
/// Notifications are delivered by the platform's BLE stack into a backend-held buffer;
/// this moves them through fs_device_parse_packet() so the usual accessors work. Backends
/// with an event callback may not need this, but a polling caller must invoke it for
/// packets to appear.
/// @param device_handle Handle to the BLE device.
/// @return Number of packets parsed, or a negative error code.
int fs_ble_poll_packets(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    if (device_handle->device_params.status != FS_RUN_STATUS_RUNNING)
        return -1;

    // Sized to the composite packet rather than the regular one, so a device configured to
    // send the larger layout does not have its tail silently cut off.
    uint8_t packet[FS_TRIFECTA_BLE_RX_BUFFER_LENGTH];

    const ssize_t received = fs_receive_ble(device_handle, packet, sizeof(packet),
                                           FS_TRIFECTA_BLE_TIMEOUT_MICROS);
    if (received <= 0)
        return received; // 0 means nothing was pending, which is not an error.

    fs_device_parse_packet(device_handle, packet, received, FS_COMMUNICATION_MODE_BLE);
    return 1;
}

/// @brief True if a telemetry notification would fit inside the negotiated ATT MTU.
///
/// An ATT notification carries at most (MTU - 3) payload bytes and NimBLE does not fragment,
/// so a telemetry packet larger than that is silently dropped by the stack rather than
/// truncated. The firmware's composite packet needs an MTU above 148; this exposes that as a
/// boolean so callers can warn before telemetry appears to work but deliver nothing.
/// @param device_handle Handle to the BLE device.
/// @return true if the current MTU can carry the telemetry packet.
bool fs_ble_mtu_sufficient(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return false;

    return device_handle->device_params.ble_mtu >= FS_TRIFECTA_BLE_MIN_MTU_FOR_PACKET;
}