/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Shared "this platform cannot do I2C" backend.
///
/// Exists so a platform without an I2C master still links, and so the reason is recorded in
/// one place instead of being rediscovered at runtime. Nothing here pretends to work.
///
/// @note Why Windows is absent rather than partial.
/// Desktop Windows has no user-space general-purpose I2C master. The I2C class driver is for
/// sensor devices fronted by a kernel-mode driver, not for arbitrary bit-banged buses, so
/// there is nothing to call.
///
/// A platform that *can* do I2C should implement the functions in
/// FS_Trifecta_Interfaces.h itself and simply not compile this file.

#include "FS_Trifecta.h"
#include "FS_Trifecta_Interfaces.h"

/// @brief Whether the platform can act as an I2C master at all.
/// @return 0 if I2C is supported, -1 if not.
int fs_platform_supported_i2c()
{
    return -1;
}

/// @brief Opens the I2C bus and selects the device's slave address.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_init_i2c_driver(fs_device_info_t *device_handle)
{
    (void)device_handle;
    fs_log_critical("[Trifecta-I2C] I2C is not available on this platform!");
    return -1;
}

/// @brief Closes the I2C bus and releases the associated platform resources.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_shutdown_i2c_driver(fs_device_info_t *device_handle)
{
    (void)device_handle;
    return 0;
}

/// @brief Writes raw bytes to the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @param tx_buffer Pointer to the data buffer to transmit.
/// @param length_bytes Number of bytes to transmit.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes sent on success, or a negative error code on failure.
ssize_t fs_transmit_i2c(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)device_handle;
    (void)tx_buffer;
    (void)length_bytes;
    (void)timeout_micros;
    return -1;
}

/// @brief Reads raw bytes from the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @param rx_buffer Pointer to the buffer to store received data.
/// @param length_bytes Number of bytes to receive.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes received on success, 0 if no sample was pending, or a negative
///         error code on failure.
ssize_t fs_receive_i2c(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)device_handle;
    (void)rx_buffer;
    (void)length_bytes;
    (void)timeout_micros;
    return -1;
}

/// @brief Attempts to reconnect to the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_attempt_reconnect_i2c(fs_device_info_t *device_handle)
{
    (void)device_handle;
    return -1;
}

