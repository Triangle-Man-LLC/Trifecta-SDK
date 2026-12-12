/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Linux I2C master backend, using the user-space /dev/i2c-N character devices.
///
/// The kernel's I2C dev driver is synchronous per-transaction, so there is no driver to
/// install and no command queue to build - the fd *is* the bus handle. Timeouts are not
/// expressible through read()/write(), which is why timeout_micros is accepted and ignored;
/// the I2C_CORE layer applies its own adapter timeout.

#include "FS_Trifecta.h"
#include "FS_Trifecta_Defs_I2C.h"
#include "FS_Trifecta_Interfaces.h"

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

/// @brief Whether the platform can act as an I2C master at all.
///
/// True for any Linux build, but the bus device node must exist and the caller needs
/// permission to open it - on a stock system that means the i2c-dev module loaded and the
/// user in the "i2c" group, or the process running as root. fs_init_i2c_driver() reports the
/// specific failure rather than this function trying to probe for one.
/// @return 0 if I2C is supported, -1 if not.
int fs_platform_supported_i2c()
{
    return 0;
}

/// @brief Opens the I2C bus and selects the device's slave address.
///
/// The address handed to I2C_SLAVE is the 7-bit value, unlike the ESP-IDF and STM32 backends
/// which want it shifted left by one. That asymmetry is the single most common way to get a
/// bus that talks to nobody.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_init_i2c_driver(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;

    // The bus path is what identifies the adapter here; i2c_port is kept in sync for callers
    // that think in controller numbers and for anything that wants to log which bus failed.
    char path[FS_MAX_DEVICE_PATH_LENGTH];
    if (params->i2c_path[0] != '\0')
        strncpy(path, params->i2c_path, sizeof(path) - 1);
    else
        snprintf(path, sizeof(path), "/dev/i2c-%d", params->i2c_port >= 0 ? params->i2c_port : 1);
    path[sizeof(path) - 1] = '\0';

    const int fd = open(path, O_RDWR);
    if (fd < 0)
    {
        fs_log_critical("[Trifecta-I2C] Could not open %s: %s. Is i2c-dev loaded and do you have permission?",
                        path, strerror(errno));
        return -1;
    }

    if (ioctl(fd, I2C_SLAVE, params->i2c_address) < 0)
    {
        fs_log_critical("[Trifecta-I2C] Could not select slave address %d on %s: %s",
                        params->i2c_address, path, strerror(errno));
        close(fd);
        return -1;
    }

    params->i2c_handle = (fs_i2c_handle_t)(intptr_t)fd;
    params->i2c_driver_open = true;
    return 0;
}

/// @brief Closes the I2C bus and releases the associated platform resources.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_shutdown_i2c_driver(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;
    if (!params->i2c_driver_open)
        return 0;

    const int fd = (int)(intptr_t)params->i2c_handle;
    if (fd >= 0)
        close(fd);

    params->i2c_handle = (fs_i2c_handle_t)0;
    params->i2c_driver_open = false;
    return 0;
}

/// @brief Writes raw bytes to the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @param tx_buffer Pointer to the data buffer to transmit.
/// @param length_bytes Number of bytes to transmit.
/// @param timeout_micros Timeout for the operation; not expressible via write(), so ignored.
/// @return Number of bytes sent on success, or a negative error code on failure.
ssize_t fs_transmit_i2c(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)timeout_micros; // The I2C dev interface offers no per-transaction timeout.

    if (device_handle == NULL || tx_buffer == NULL || length_bytes == 0)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;
    if (!params->i2c_driver_open)
        return -1;

    const int fd = (int)(intptr_t)params->i2c_handle;

    // A partial write would leave the slave holding a truncated command with no way to know
    // it was truncated, so treat short counts as failure rather than reporting progress.
    const ssize_t written = write(fd, tx_buffer, length_bytes);
    if (written != (ssize_t)length_bytes)
    {
        fs_log_output("[Trifecta-I2C] Write failed (%zd of %zu bytes): %s",
                      written, length_bytes, strerror(errno));
        return -1;
    }

    return (ssize_t)length_bytes;
}

/// @brief Reads raw bytes from the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @param rx_buffer Pointer to the buffer to store received data.
/// @param length_bytes Number of bytes to receive.
/// @param timeout_micros Timeout for the operation; not expressible via read(), so ignored.
/// @return Number of bytes received on success, 0 if no sample was pending, or a negative
///         error code on failure.
ssize_t fs_receive_i2c(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros)
{
    (void)timeout_micros;

    if (device_handle == NULL || rx_buffer == NULL || length_bytes == 0)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;
    if (!params->i2c_driver_open)
        return -1;

    const int fd = (int)(intptr_t)params->i2c_handle;

    const ssize_t received = read(fd, rx_buffer, length_bytes);
    if (received < 0)
    {
        // ENXIO is what the adapter returns when the slave does not acknowledge - i.e. the
        // firmware has no sample posted yet. That is the expected answer when polling faster
        // than the device produces, not an error worth surfacing.
        if (errno == ENXIO)
            return 0;

        fs_log_output("[Trifecta-I2C] Read failed: %s", strerror(errno));
        return -1;
    }

    if (received != (ssize_t)length_bytes)
        return -1;

    // Same defensive check as the embedded backends: a released bus reads all-ones.
    for (size_t i = 0; i < length_bytes; i++)
    {
        if (((const uint8_t *)rx_buffer)[i] != 0xFF)
            return (ssize_t)length_bytes;
    }

    return 0;
}

/// @brief Attempts to reconnect to the device over I2C.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_attempt_reconnect_i2c(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    // There is no session to re-establish over I2C, but the fd can still be stale - the
    // adapter was unplugged, or the device lost power and stopped answering its address.
    // Re-opening re-runs I2C_SLAVE, which is what detects that.
    fs_shutdown_i2c_driver(device_handle);
    return fs_init_i2c_driver(device_handle);
}