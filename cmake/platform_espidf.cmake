set(TRIFECTA_COMPONENT_DIR ${CMAKE_CURRENT_LIST_DIR}/..)

set(trifecta_component_srcs "esp-idf/FS_Trifecta_Interfaces.c" 
                            "esp-idf/FS_Trifecta_Interfaces_Serial.c" 
                            "esp-idf/FS_Trifecta_Interfaces_Networked.c" 
                            "esp-idf/FS_Trifecta_Interfaces_I2C.c"
                            "common/FS_Trifecta.c" 
                            "common/FS_Trifecta_Device.c" 
                            "common/FS_Trifecta_Device_Utils.c"
                            "common/FS_Trifecta_Serial.c" 
                            "common/FS_Trifecta_Saver.c" 
                            "common/FS_Trifecta_Replay.c" 
                            "common/FS_Trifecta_Networked.c"
                            "common/FS_Trifecta_I2C.c"
                            "common/FS_Trifecta_BLE.c")

# BLE reports unsupported on ESP-IDF, and this is a deliberate decision rather than a gap.
#
# NimBLE allows exactly one host instance per controller. The firmware in this repository is
# the *peripheral*: main/communication/f_communication_ble.c calls nimble_port_init() and
# nimble_port_freertos_init() and advertises a GATT server. A GATT *client* backend here would
# have to bring up its own host against the same controller, which cannot work - and it would
# be dead code that still costs flash and invites a second, conflicting host init.
#
# Two further notes for anyone tempted to add one anyway:
#   - esp_ble_gattc_* is the *Bluedroid* API. It does not exist under CONFIG_BT_NIMBLE_ENABLED.
#     The NimBLE client entry points (ble_gattc_disc_all_svcs, ble_gattc_write, ...) are
#     declared in host/include/host/ble_gatt.h, and driving them means owning the host task.
#   - A client backend belongs in a separate host application that does not also run a server.
# Such an application can compile its own backend and simply not link this stub.
list(APPEND trifecta_component_srcs "common/FS_Trifecta_Interfaces_Unsupported_BLE.c")

set(trifecta_required_components esp_timer 
                                 esp_driver_gpio
                                 esp_driver_uart
                                 esp_driver_i2c
                                 esp_driver_spi
                                 esp_driver_twai)

# esp-idf/FS_Trifecta_Interfaces_I2C.c compiles against either of two I2C master drivers and
# picks one at compile time via FS_TRIFECTA_IDF_LEGACY_I2C (include/FS_Trifecta_Idf_Compat.h).
# On IDF 5.x it uses the legacy cmd-link driver (driver/i2c.h: i2c_param_config,
# i2c_driver_install, i2c_cmd_link_*); on 6.x the bus/device driver (driver/i2c_master.h).
#
# driver/i2c.h lives only in the deprecated `driver` component, at
# components/driver/i2c/include/driver/i2c.h. The granular esp_driver_i2c above ships just the
# newer bus API, so the legacy header genuinely needs `driver` on top of it.
#
# `driver` is a compatibility shim that IDF v6 drops, which is exactly why it was replaced by
# the granular components in "Fix compatibility with v6.x ESP-IDF". Naming it unconditionally
# would therefore re-break v6 at configure time with "component driver not found", so it is
# requested only where it still exists.
#
# @note This guard and FS_TRIFECTA_IDF_LEGACY_I2C must agree.
# Both key off the same IDF major version boundary. If this stops adding `driver` on 5.x while
# the macro still selects the legacy path, the failure is a missing driver/i2c.h - not a silent
# fallback, which is the intended outcome. See FS_Trifecta_Idf_Compat.h for why the header
# probes the version rather than the header.
if(IDF_VERSION_MAJOR LESS 6)
    list(APPEND trifecta_required_components driver)
endif()

if(CONFIG_USB_ENABLED)
    list(APPEND trifecta_required_components usb)
endif()

idf_component_register(
    SRCS "${trifecta_component_srcs}"
    PRIV_REQUIRES ${trifecta_required_components}
    INCLUDE_DIRS
        ${TRIFECTA_COMPONENT_DIR}
        ${TRIFECTA_COMPONENT_DIR}/include
)
