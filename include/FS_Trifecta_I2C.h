/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_I2C_H
#define TRIFECTA_I2C_H

#include "FS_Trifecta_Defs.h"
#include "FS_Trifecta_Interfaces.h"

#include "FS_Trifecta_Device.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /// @brief Send a command string to the device over I2C.
    /// @param device_handle Handle to the I2C device.
    /// @param message Command string to transmit.
    /// @param len Length of the message in bytes.
    /// @return Status of the command transmission (0 for success, -1 for failure).
    int fs_i2c_send_message(fs_device_info_t *device_handle, char *message, size_t len);

    /// @brief Opens the bus, selects the device, and starts the telemetry stream.
    /// @param device_handle Handle to the I2C device.
    /// @return Status of the start sequence (0 for success, negative for failure).
    int fs_i2c_start(fs_device_info_t *device_handle);

    /// @brief Stops the telemetry stream and closes the bus.
    /// @param device_handle Handle to the I2C device.
    /// @return Status of the exit sequence (0 for success, negative for failure).
    int fs_i2c_exit(fs_device_info_t *device_handle);

    /// @brief Requests a device restart over I2C.
    /// @param device_handle Handle to the I2C device.
    /// @return Status of the restart command (0 for success, -1 for failure).
    int fs_i2c_device_restart(fs_device_info_t *device_handle);

    /// @brief Pull one telemetry packet from the device and enqueue it.
    ///
    /// Unlike the serial and TCP paths there is no background thread here, because I2C is a
    /// master-driven bus: nothing arrives until the master clocks it out. Callers that want
    /// continuous telemetry must poll this on their own schedule. The device outputs at
    /// FS_INS_I2C_OUTPUT_RATE_HZ (100 Hz), so polling faster than that only produces misses.
    /// @param device_handle Handle to the I2C device.
    /// @return 0 if a packet was read and enqueued, 1 if the bus was quiet (no sample
    ///         pending, which is normal and not an error), or a negative error code.
    int fs_i2c_poll_packet(fs_device_info_t *device_handle);

#ifdef __cplusplus
}
#endif

#endif