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
