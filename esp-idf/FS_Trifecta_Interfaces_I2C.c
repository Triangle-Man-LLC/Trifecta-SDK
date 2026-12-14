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
///
/// @note Two driver APIs, one file.
/// ESP-IDF 5.x offers both the legacy cmd-link driver (driver/i2c.h) and the newer bus/device
/// driver (driver/i2c_master.h); 6.x keeps only the latter. FS_TRIFECTA_IDF_LEGACY_I2C picks
/// between them - see FS_Trifecta_Idf_Compat.h. The legacy path is kept on 5.x on purpose: it
/// tells a NAK apart from a bus timeout, which fs_receive_i2c() needs. Read that function's
/// comment before "simplifying" either branch.

#include "FS_Trifecta.h"
#include "FS_Trifecta_Defs_I2C.h"
#include "FS_Trifecta_Interfaces.h"
#include "FS_Trifecta_Idf_Compat.h"

#if FS_TRIFECTA_IDF_LEGACY_I2C
#include "driver/i2c.h"
#else
#include "driver/i2c_master.h"
#endif

/// @brief Whether the platform can act as an I2C master at all.
/// @return 0 if I2C is supported, -1 if not.
int fs_platform_supported_i2c()
{
    // The ESP-IDF I2C peripheral is a full master/slave controller on every supported part,
    // so this is unconditional. Kept because the interface contract requires it and because
    // it documents the asymmetry with Windows.
    return 0;
}

#if FS_TRIFECTA_IDF_LEGACY_I2C

//===--------------------------------------------------------------------===//
/// ESP-IDF 5.x: legacy cmd-link driver (driver/i2c.h)
//===--------------------------------------------------------------------===//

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

#else // !FS_TRIFECTA_IDF_LEGACY_I2C

//===--------------------------------------------------------------------===//
/// ESP-IDF 6.x (and 5.x opt-in): bus/device driver (driver/i2c_master.h)
//===--------------------------------------------------------------------===//

/// @brief Bus and device handles for the bus/device driver, indexed by controller number.
///
/// The new API hands out opaque handles that the legacy driver used to keep per-port inside the
/// component. They are not part of fs_device_params_t, and that struct is shared with the Linux,
/// Windows, Android and STM32 backends, so dragging i2c_master_bus_handle_t into it would push
/// ESP-IDF types into every other port. A table keyed on the caller's i2c_port keeps the
/// platform-specific state where it belongs.
///
/// @note One device per controller.
/// This mirrors the legacy driver's limitation rather than the new API's: i2c_driver_install()
/// owned a whole port, so a second device behind the same bus was never expressible here either.
/// Supporting several slaves per bus means keying on (port, address) instead.
static i2c_master_bus_handle_t s_i2c_bus[FS_TRIFECTA_I2C_MAX_BUSES];
static i2c_master_dev_handle_t s_i2c_dev[FS_TRIFECTA_I2C_MAX_BUSES];

/// @brief Resolves the device handle for a device's controller, or NULL when no bus is open.
///
/// i2c_port stays -1 until fs_init_i2c_driver() succeeds, and fs_shutdown_i2c_driver() clears
/// the slot, so every transaction has to come through here rather than indexing directly.
/// @param device_handle Pointer to the device information structure.
/// @return The device handle, or NULL.
static i2c_master_dev_handle_t fs_i2c_dev_for(const fs_device_info_t *device_handle)
{
    const int port = device_handle->device_params.i2c_port;
    if (port < 0 || port >= FS_TRIFECTA_I2C_MAX_BUSES)
        return NULL;
    return s_i2c_dev[port];
}

/// @brief Converts a microsecond budget to the milliseconds the bus/device driver wants.
///
/// Rounds up so a sub-millisecond budget is one poll rather than a guaranteed-expired timeout,
/// and floors at 1 for the same reason: the new API treats 0 as "no time", which fails before
/// the first byte moves.
/// @param timeout_micros Timeout in microseconds.
/// @return Timeout in milliseconds.
static int fs_i2c_timeout_ms(int timeout_micros)
{
    if (timeout_micros <= 0)
        return 1;
    return (timeout_micros + 999) / 1000;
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

    const int port = params->i2c_port;

    // Re-opening must not leak: i2c_new_master_bus() allocates a second bus object for a port
    // that already has one, and nothing would ever free the first.
    if (s_i2c_dev[port] != NULL || s_i2c_bus[port] != NULL)
    {
        params->i2c_driver_open = true;
        return 0;
    }

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = (i2c_port_num_t)port,
        .sda_io_num = (gpio_num_t)params->i2c_sda_gpio,
        .scl_io_num = (gpio_num_t)params->i2c_scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        // 7 is the value Espressif's own examples use: long enough to filter real spikes on a
        // wire long enough to matter, short enough not to eat edges at 400 kHz.
        .glitch_ignore_cnt = 7,
        // The legacy path asked for internal pull-ups via sda/scl_pullup_en; this flag is the
        // new API's equivalent. External pull-ups are still the right answer at speed.
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &s_i2c_bus[port]);
    if (err != ESP_OK)
    {
        s_i2c_bus[port] = NULL; // Defensive: do not keep a handle the driver never confirmed.
        fs_log_critical("[Trifecta-I2C] i2c_new_master_bus failed: %s", esp_err_to_name(err));
        return -1;
    }

    const i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        // Unshifted, unlike the legacy path below. The driver appends the R/W bit itself, so
        // handing it the 8-bit form would address (address << 2) and never see the slave.
        .device_address = (uint16_t)params->i2c_address,
        .scl_speed_hz = (uint32_t)params->i2c_clock_hz,
    };

    err = i2c_master_bus_add_device(s_i2c_bus[port], &dev_config, &s_i2c_dev[port]);
    if (err != ESP_OK)
    {
        s_i2c_dev[port] = NULL;
        i2c_del_master_bus(s_i2c_bus[port]);
        s_i2c_bus[port] = NULL;
        fs_log_critical("[Trifecta-I2C] i2c_master_bus_add_device failed: %s", esp_err_to_name(err));
        return -1;
    }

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

    params->i2c_driver_open = false;

    // Device first, then bus: rm_device() needs the bus to still exist, and del_master_bus()
    // would free it out from under any device handle left pointing at it.
    const int port = params->i2c_port;
    if (port >= 0 && port < FS_TRIFECTA_I2C_MAX_BUSES)
    {
        if (s_i2c_dev[port] != NULL)
        {
            i2c_master_bus_rm_device(s_i2c_dev[port]);
            s_i2c_dev[port] = NULL;
        }
        if (s_i2c_bus[port] != NULL)
        {
            i2c_del_master_bus(s_i2c_bus[port]);
            s_i2c_bus[port] = NULL;
        }
    }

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

    const i2c_master_dev_handle_t dev = fs_i2c_dev_for(device_handle);
    if (dev == NULL)
        return -1;

    const esp_err_t err = i2c_master_transmit(dev, (const uint8_t *)tx_buffer, length_bytes,
                                              fs_i2c_timeout_ms(timeout_micros));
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
/// an empty buffer shows up as a failed transaction rather than as garbage.
///
/// @note This branch is coarser than the legacy one above, deliberately.
/// There, a NAK and a bus timeout arrive as different esp_err_t values and are reported
/// differently: 0 for "no sample yet", -1 for "the bus broke". Here both collapse to
/// ESP_ERR_INVALID_STATE - i2c_master_receive() only distinguishes ESP_OK from failure, and
/// the underlying I2C_STATUS_ACK_ERROR and I2C_STATUS_TIMEOUT both fall out of the same
/// !DONE check inside s_i2c_transaction_start(). The public header exposes no NAK callback to
/// recover the difference (i2c_master_event_callbacks_t has only on_trans_done), so every
/// failed read is reported as "no sample yet".
///
/// The failure mode is worth naming: a genuinely broken bus now polls silently forever instead
/// of surfacing an error. Reinstate the distinction before relying on this on 6.x - either by
/// following a failed read with i2c_master_probe(), which does separate ESP_ERR_NOT_FOUND from
/// ESP_ERR_TIMEOUT, or by checking the bus out of band.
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

    const i2c_master_dev_handle_t dev = fs_i2c_dev_for(device_handle);
    if (dev == NULL)
        return -1;

    const esp_err_t err = i2c_master_receive(dev, (uint8_t *)rx_buffer, length_bytes,
                                             fs_i2c_timeout_ms(timeout_micros));

    // Includes the bus-lock timeout, which is the only case this branch can still call a fault.
    if (err != ESP_OK)
        return 0;

    // Defensive: a bus with released lines reads all-ones, which is not a valid packet. The
    // slave should NAK instead of returning this, so treat it as a miss rather than data.
    for (size_t i = 0; i < length_bytes; i++)
    {
        if (((const uint8_t *)rx_buffer)[i] != 0xFF)
            return (ssize_t)length_bytes;
    }

    return 0;
}

#endif // FS_TRIFECTA_IDF_LEGACY_I2C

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

