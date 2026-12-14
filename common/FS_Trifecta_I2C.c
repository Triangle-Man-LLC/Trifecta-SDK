/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Platform-independent I2C transport.
///
/// This inverts the role the device plays on every other bus. On UART, TCP, and BLE the
/// device is the speaker: it pushes telemetry and the host only listens. On I2C the device is
/// a passive slave - it never initiates anything - so the host must be the one to start the
/// stream and then clock samples out of it. That makes fs_i2c_start() the counterpart of
/// fs_serial_start() but makes the read side pull-based rather than thread-driven, which is
/// why there is no background task here and why fs_i2c_poll_packet() exists.
///
/// Everything that actually touches a bus lives behind fs_transmit_i2c/fs_receive_i2c in
/// FS_Trifecta_Interfaces.h, so this file is the same on every platform.

#include "FS_Trifecta.h"
#include "FS_Trifecta_I2C.h"

#include "FS_Trifecta_Interfaces.h"
#include "FS_Trifecta_Device.h"

#include <stdio.h>
#include <string.h>

/// @brief Send a command string to the device over I2C.
///
/// The I2C peripheral has no notion of a message boundary beyond the transaction itself, so a
/// whole command is written in a single transaction. That differs from the serial path, where
/// ";%c%d;" is framed by the byte stream; here the leading terminator is simply an extra byte
/// the device's parser skips over.
/// @param device_handle Handle to the I2C device.
/// @param message Command string to transmit.
/// @param len Length of the message in bytes.
/// @return Status of the command transmission (0 for success, -1 for failure).
int fs_i2c_send_message(fs_device_info_t *device_handle, char *message, size_t len)
{
    if (device_handle == NULL || message == NULL || len == 0)
        return -1;

    // A transaction cannot exceed what the slave is willing to accept. Note the driver's own
    // FS_MAX_CMD_LENGTH is larger than the device's I2C buffer, so a command that fits the
    // serial path does not necessarily fit here. Refusing up front beats a transfer that
    // fails partway through and leaves the slave holding a partial command.
    if (len > FS_TRIFECTA_I2C_MAX_COMMAND_LENGTH)
    {
        fs_log_critical("[Trifecta-I2C] Command length %zu exceeds the device's %d-byte I2C buffer!",
                        len, FS_TRIFECTA_I2C_MAX_COMMAND_LENGTH);
        return -1;
    }

    // The firmware reads its command buffer on a slow poll. Retrying a rejected write here is
    // cheaper than failing the command and making the caller deal with it.
    for (int attempt = 0; attempt < FS_TRIFECTA_I2C_MAX_RETRIES; attempt++)
    {
        if (fs_transmit_i2c(device_handle, message, len, FS_TRIFECTA_I2C_TIMEOUT_MICROS) == (ssize_t)len)
            return 0;

        fs_log_output("[Trifecta-I2C] Write attempt %d of %d failed!",
                      attempt + 1, FS_TRIFECTA_I2C_MAX_RETRIES);
        fs_attempt_reconnect_i2c(device_handle);
    }

    fs_log_critical("[Trifecta-I2C] Could not send command after %d attempts!",
                    FS_TRIFECTA_I2C_MAX_RETRIES);
    return -1;
}

/// @brief Opens the bus, selects the device, and starts the telemetry stream.
/// @param device_handle Handle to the I2C device.
/// @return Status of the start sequence (0 for success, negative for failure).
int fs_i2c_start(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    if (!fs_platform_supported_i2c())
    {
        fs_log_critical("[Trifecta-I2C] I2C is not supported on this platform!");
        return -1;
    }

    if (device_handle->device_params.status == FS_RUN_STATUS_RUNNING)
        return 0;

    // Zero and empty mean "not set" for the same reason they do on the serial path: the
    // caller supplies a partially-filled fs_device_info_t and the transport fills the gaps.
    // i2c_port is left alone - it is an opaque bus handle owned by the backend, not a number.
    if (device_handle->device_params.i2c_address == 0)
    {
        fs_log_output("[Trifecta-I2C] No I2C address was specified, using default %d",
                      FS_TRIFECTA_I2C_DEFAULT_ADDRESS);
        device_handle->device_params.i2c_address = FS_TRIFECTA_I2C_DEFAULT_ADDRESS;
    }

    if (device_handle->device_params.i2c_clock_hz == 0)
        device_handle->device_params.i2c_clock_hz = FS_TRIFECTA_I2C_DEFAULT_CLOCK_HZ;

    if (device_handle->device_params.i2c_path[0] == '\0')
    {
        fs_log_output("[Trifecta-I2C] No I2C bus was specified, using %s",
                      FS_TRIFECTA_I2C_DEFAULT_BUS_PATH);
        strncpy(device_handle->device_params.i2c_path,
                FS_TRIFECTA_I2C_DEFAULT_BUS_PATH,
                sizeof(device_handle->device_params.i2c_path) - 1);
    }

    if (fs_init_i2c_driver(device_handle) != 0)
    {
        fs_log_critical("[Trifecta-I2C] Failed to initialize the I2C driver!");
        return -1;
    }

    // The device only produces samples once it is told to, so this is the moment streaming
    // actually begins - unlike the serial path, where connecting and streaming are separate.
    char message[12];
    int len = snprintf(message, sizeof(message), ";%c%d;", CMD_STREAM, 1);
    if (fs_i2c_send_message(device_handle, message, (size_t)len) != 0)
    {
        fs_log_critical("[Trifecta-I2C] Failed to start the stream!");
        fs_shutdown_i2c_driver(device_handle);
        return -1;
    }

    device_handle->device_params.status = FS_RUN_STATUS_RUNNING;
    return 0;
}

/// @brief Stops the telemetry stream and closes the bus.
/// @param device_handle Handle to the I2C device.
/// @return Status of the exit sequence (0 for success, negative for failure).
int fs_i2c_exit(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    // Best effort: a device that is still reachable deserves a clean stop, but a bus that has
    // gone away must still be released rather than leaking the handle.
    if (device_handle->device_params.status == FS_RUN_STATUS_RUNNING)
    {
        char message[12];
        int len = snprintf(message, sizeof(message), ";%c%d;", CMD_STREAM, 0);
        fs_i2c_send_message(device_handle, message, (size_t)len);
    }

    fs_shutdown_i2c_driver(device_handle);
    device_handle->device_params.status = FS_RUN_STATUS_IDLE;
    return 0;
}

/// @brief Requests a device restart over I2C.
/// @param device_handle Handle to the I2C device.
/// @return Status of the restart command (0 for success, -1 for failure).
int fs_i2c_device_restart(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    char message[12];
    int len = snprintf(message, sizeof(message), ";%c%d;", CMD_RESTART, 0);
    if (fs_i2c_send_message(device_handle, message, (size_t)len) != 0)
    {
        fs_log_critical("[Trifecta-I2C] Failed to send the restart command!");
        return -1;
    }

    // The device is going to reboot, so there is nothing left to tear down on this side
    // beyond marking the link down. Unlike TCP or BLE there is no socket or connection to
    // close: the bus is shared and stays installed, so a later fs_i2c_start() reuses it.
    device_handle->device_params.status = FS_RUN_STATUS_IDLE;
    return 0;
}

/// @brief Pull one telemetry packet from the device and enqueue it.
///
/// Unlike the serial and TCP paths there is no background thread here, because I2C is a
/// master-driven bus: nothing arrives until the master clocks it out. Callers that want
/// continuous telemetry must poll this on their own schedule. The device outputs at
/// FS_INS_I2C_OUTPUT_RATE_HZ (100 Hz), so polling faster than that only produces misses.
/// @param device_handle Handle to the I2C device.
/// @return 0 if a packet was read and enqueued, 1 if the bus was quiet (no sample
///         pending, which is normal and not an error), or a negative error code.
int fs_i2c_poll_packet(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    if (device_handle->device_params.status != FS_RUN_STATUS_RUNNING)
        return -1;

    uint8_t packet[FS_TRIFECTA_I2C_PACKET_LENGTH];
    const ssize_t received = fs_receive_i2c(device_handle, packet, sizeof(packet),
                                           FS_TRIFECTA_I2C_TIMEOUT_MICROS);

    // The firmware answers a read when no sample is ready by returning zeros. That is not a
    // transport failure, so it must not be reported as one - a caller polling faster than the
    // device produces samples would otherwise see a stream of errors.
    if (received == 0)
        return 1;

    if (received < 0)
    {
        fs_log_output("[Trifecta-I2C] Read failed!");
        fs_attempt_reconnect_i2c(device_handle);
        return -1;
    }

    // A short read is a torn transaction, not a packet. I2C has no framing to resynchronise
    // on, so anything less than a whole packet is discarded rather than handed to the parser.
    if (received != (ssize_t)sizeof(packet))
    {
        fs_log_output("[Trifecta-I2C] Short read: got %zd of %d bytes!",
                      received, FS_TRIFECTA_I2C_PACKET_LENGTH);
        return 1;
    }

    fs_device_parse_packet(device_handle, packet, received, FS_COMMUNICATION_MODE_I2C);
    return 0;
}