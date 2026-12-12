/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_DEFS_BLE_H
#define TRIFECTA_DEFS_BLE_H

/// @file FS_Trifecta_Defs_BLE.h
/// Constants for talking to a Trifecta device as a BLE GATT client.
///
/// @note Role inversion.
/// The firmware is a GATT *peripheral* that advertises one service and notifies on a
/// characteristic. This driver is the GATT *client*: it scans, connects, discovers the
/// three characteristic handles, writes commands, and subscribes to notifications.
/// Nothing in the existing driver models a discoverable, connecting peer, so these
/// values are the contract both sides must agree on.

/// @brief BLE service UUID exposing the Trifecta telemetry service.
///
/// Must match the firmware's BLE_TRIFECTA_UUID. A 16-bit UUID, so clients can use the
/// shortened form rather than the full 128-bit base.
#define FS_TRIFECTA_BLE_SERVICE_UUID 0x6767

/// @brief TELEMETRY characteristic: device notifies packets to subscribed clients.
///
/// Declared NOTIFY | READ on the peripheral. This is the only path by which a client
/// receives telemetry. Notifications are not queued by the stack; a client that is slow
/// to service them causes the peripheral to drop samples.
#define FS_TRIFECTA_BLE_TELEMETRY_UUID 0x6769

/// @brief COMMANDS characteristic: client writes command strings to the device.
///
/// Declared WRITE on the peripheral. Payloads are the same ";X<n>;" command strings used
/// over serial and TCP, terminated with CMD_TERMINATOR (';').
#define FS_TRIFECTA_BLE_COMMANDS_UUID 0x6969

/// @brief INFORMATIONAL characteristic: device sends status strings to the client.
///
/// Declared NOTIFY on the peripheral. Carries human-readable status, not telemetry.
#define FS_TRIFECTA_BLE_INFORMATIONAL_UUID 0x6967

/// @brief ATT MTU the client should request after connecting.
///
/// The firmware's preferred MTU is 256, and an ATT notification can carry at most
/// MTU - 3 bytes. A full telemetry packet is 85 bytes on the reduced (regular) layout
/// and 145 bytes on the composite layout, so a 23-byte default MTU cannot deliver even
/// one sample and the client will see notifications fail silently until it negotiates.
/// NimBLE does not fragment, so requesting a large MTU here is not optional in practice.
#define FS_TRIFECTA_BLE_REQUESTED_MTU 257

/// @brief Smallest MTU that carries the reduced (regular) telemetry packet in one notification.
///
/// 85-byte packet + 3 bytes of ATT overhead.
#define FS_TRIFECTA_BLE_MIN_MTU_FOR_REGULAR_PACKET 88

/// @brief Smallest MTU that carries the composite telemetry packet in one notification.
///
/// 145-byte packet + 3 bytes of ATT overhead. This is the number that matters in practice:
/// the firmware streams the composite layout by default, so an MTU of 100 looks healthy,
/// accepts the subscription, and then delivers nothing at all.
#define FS_TRIFECTA_BLE_MIN_MTU_FOR_COMPOSITE_PACKET 148

/// @brief Smallest MTU the driver treats as sufficient. Conservative: the composite packet.
///
/// Use the regular/composite-specific constants only if you know which layout the device is
/// sending; see fs_ble_mtu_sufficient().
#define FS_TRIFECTA_BLE_MIN_MTU_FOR_PACKET FS_TRIFECTA_BLE_MIN_MTU_FOR_COMPOSITE_PACKET

/// @brief Default scan window and interval for device discovery, in milliseconds.
///
/// Chosen to give reliable capture of advertising packets without pinning the radio.
#define FS_TRIFECTA_BLE_SCAN_WINDOW_MILLIS 30
#define FS_TRIFECTA_BLE_SCAN_INTERVAL_MILLIS 60

/// @brief Timeout for the connect and GATT-discovery sequence, in milliseconds.
#define FS_TRIFECTA_BLE_CONNECT_TIMEOUT_MILLIS 10000

/// @brief Maximum number of simultaneous device connections this driver will track.
///
/// The firmware supports up to 3 connections (CONFIG_BT_NIMBLE_MAX_CONNECTIONS). Exceeding
/// it makes the peripheral refuse new connections, so the driver should not try.
#define FS_TRIFECTA_BLE_MAX_CONNECTIONS 3

/// @brief Maximum length of a BLE device address string, e.g. "AA:BB:CC:DD:EE:FF".
#define FS_TRIFECTA_BLE_ADDR_STR_LENGTH 18

/// @brief Timeout for a single GATT operation, in microseconds.
///
/// GATT operations round-trip through the radio and are orders of magnitude slower than a
/// register access, so this is far looser than the I2C transaction timeout.
#define FS_TRIFECTA_BLE_TIMEOUT_MICROS 200000

/// @brief How long a discovery scan runs, in microseconds.
///
/// Passive scanning has to catch however often the peripheral happens to advertise, which is
/// not something the client controls.
#define FS_TRIFECTA_BLE_SCAN_TIMEOUT_MICROS 5000000

/// @brief Largest command payload the driver will write to the COMMANDS characteristic.
///
/// Bounded by the ATT MTU in principle, but GATT long writes need the prepare/execute
/// procedure, which the firmware does not implement. Commands are short, so treat anything
/// approaching this as a programming error.
#define FS_TRIFECTA_BLE_MAX_COMMAND_LENGTH 512

/// @brief Size of the buffer used to receive one notification.
///
/// Sized for the composite layout plus ATT headroom rather than the negotiated MTU, which is
/// not known until after connection.
#define FS_TRIFECTA_BLE_RX_BUFFER_LENGTH 256

#endif // TRIFECTA_DEFS_BLE_H