/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// ESP-IDF I2C master backend.
///
/// The counterpart of the firmware's slave implementation in f_communication_i2c.c. The
/// driver's own firmware never uses this file - it exists for an external host (another
/// ESP32, or a dev board wired to a Trifecta) that wants to read a Trifecta over I2C.
///
/// @note Controller selection.
/// The firmware occupies I2C_NUM_1 at address 67 on pins K1/K2. A host running this backend
/// must be on a *different* controller than the device it talks to; i2c_port names the local
/// controller, not the bus's position in the universe.

#include "FS_Trifecta.h"
#include "FS_Trifecta_Defs_I2C.h"
#include "FS_Trifecta_Interfaces.h"

#include "driver/i2c.h"

/// @brief Whether the platform can act as an I2C master at all.
/// @return 0 if I2C is supported, -1 if not.
int fs_platform_supported_i2c()
{
    // The ESP-IDF I2C peripheral is a full master/slave controller on every supported part,
    // so this is unconditional. Kept because the interface contract requires it and because
    // it documents the asymmetry with Windows.
    return 0;
}

/// @brief Opens the I2C bus and selects the device's slave address.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_init_i2c_driver(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;

    // The peripheral refuses to configure without valid pins. -1 means the caller left them
    // unset, and guessing here would silently drive whatever GPIO happens to be free.
    if (params->i2c_sda_gpio < 0 || params->i2c_scl_gpio < 0)
    {
        fs_log_critical("[Trifecta-I2C] SDA/SCL GPIOs must be set explicitly (got %d/%d).",
                        params->i2c_sda_gpio, params->i2c_scl_gpio);
        return -1;
    }

    if (params->i2c_port < 0 || params->i2c_port >= FS_TRIFECTA_I2C_MAX_BUSES)
    {
        fs_log_critical("[Trifecta-I2C] I2C port %d is out of range on this target!", params->i2c_port);
        return -1;
    }

    const i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = params->i2c_sda_gpio,
        .scl_io_num = params->i2c_scl_gpio,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = params->i2c_clock_hz,
        // Clk flags left at zero: the peripheral's internal flags are correct for Fast Mode
        // and overriding them is a classic way to get a bus that works slowly or not at all.
    };

    esp_err_t err = i2c_param_config(params->i2c_port, &conf);
    if (err != ESP_OK)
    {
        fs_log_critical("[Trifecta-I2C] i2c_param_config failed: %s", esp_err_to_name(err));
        return -1;
    }

    // The slave holds no TX buffer until it has a sample, so install with a small RX buffer
    // and nothing on the TX side. Depth is bounded by how far this host can fall behind.
    err = i2c_driver_install(params->i2c_port, I2C_MODE_MASTER,
                             FS_TRIFECTA_I2C_PACKET_LENGTH * FS_TRIFECTA_I2C_MAX_PENDING_READS,
                             0, 0);
    if (err != ESP_OK)
    {
        fs_log_critical("[Trifecta-I2C] i2c_driver_install failed: %s", esp_err_to_name(err));
        return -1;
    }

    // Stored so fs_shutdown_i2c_driver() can tell whether there is anything to release.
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

    i2c_driver_delete(params->i2c_port);
    params->i2c_driver_open = false;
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
    if (device_handle == NULL || tx_buffer == NULL || length_bytes == 0)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    if (cmd == NULL)
        return -1;

    i2c_master_start(cmd);
    // The ESP-IDF peripheral wants the 8-bit address, already shifted. The driver stores the
    // 7-bit form everywhere else, so this is the one place the conversion happens.
    i2c_master_write_byte(cmd, (uint8_t)(params->i2c_address << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, tx_buffer, length_bytes, true);
    i2c_master_stop(cmd);

    const esp_err_t err = i2c_master_cmd_begin(params->i2c_port, cmd,
                                               pdMS_TO_TICKS((timeout_micros + 999) / 1000));
    i2c_cmd_link_delete(cmd);

    if (err != ESP_OK)
    {
        fs_log_output("[Trifecta-I2C] Write failed: %s", esp_err_to_name(err));
        return -1;
    }

    return (ssize_t)length_bytes;
}

/// @brief Reads raw bytes from the device over I2C.
///
/// No probe is needed. The firmware's slave NAKs the read when it has not posted a sample, so
/// an empty buffer shows up as a failed transaction rather than as garbage - which is why
/// fs_i2c_poll_packet() can tell "nothing yet" from "the bus broke" without a second trip.
/// @param device_handle Pointer to the device information structure.
/// @param rx_buffer Pointer to the buffer to store received data.
/// @param length_bytes Number of bytes to receive.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes received on success, 0 if no sample was pending, or a negative
///         error code on failure.
ssize_t fs_receive_i2c(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros)
{
    if (device_handle == NULL || rx_buffer == NULL || length_bytes == 0)
        return -1;

    fs_device_params_t *params = &device_handle->device_params;

    i2c_cmd_handle_t read = i2c_cmd_link_create();
    if (read == NULL)
        return -1;

    i2c_master_start(read);
    i2c_master_write_byte(read, (uint8_t)(params->i2c_address << 1) | I2C_MASTER_READ, true);
    i2c_master_read(read, rx_buffer, length_bytes, I2C_MASTER_LAST_NACK);
    i2c_master_stop(read);

    const esp_err_t err = i2c_master_cmd_begin(params->i2c_port, read,
                                               pdMS_TO_TICKS((timeout_micros + 999) / 1000));
    i2c_cmd_link_delete(read);

    if (err == ESP_ERR_TIMEOUT)
        return -1; // The slave is holding SCL: a real fault, not an empty buffer.

    if (err != ESP_OK)
        return 0; // NAK: the slave has no sample queued. Normal when polling faster than 100 Hz.

    // Defensive: a bus with released lines reads all-ones, which is not a valid packet. The
    // slave should NAK instead of returning this, so treat it as a miss rather than data.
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

    // I2C has no connection to re-establish - there is no handshake state to lose. A failed
    // transaction almost always means the peripheral was left installed or the bus was wedged
    // by a clock-stretch timeout, both of which a full teardown and re-init clears.
    fs_shutdown_i2c_driver(device_handle);
    return fs_init_i2c_driver(device_handle);
}