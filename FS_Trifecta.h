/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_H
#define TRIFECTA_H

#include "FS_Trifecta_Defs.h"
#include "FS_Trifecta_Replay.h"
#include "FS_Trifecta_Saver.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /// @section Device allocation/deallocation/enumeration

    /// @brief Allocate a new device handle for use externally.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// @return A default-initialized device handle.
    FS_API fs_device_info_t *fs_export_allocate_device();

    /// @brief Deallocate the exported device handle.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// @param device The DYNAMICALLY ALLOCATED device handle
    /// @return None
    FS_API void fs_export_free_device(fs_device_info_t *device);

    /// @brief Retrieves a list of IP address of available devices on the network.
    /// Every time this is called, it will add any newly discovered devices to the list until the max number of devices is reached.
    /// This is done by listening for UDP broadcasts from devices on the network, so it does not require knowing the IP address beforehand.
    /// The function will block for the indicated timeout. It is strongly recommended to ensure only one thread is calling this function at a time,
    /// as they will all receive the same UDP broadcasts and cause race conditions in the device list.
    /// @param ip_addr_list A pre-allocated list of strings to store the discovered IP addresses.
    /// The list should have a size of at least FS_MAX_NUMBER_DEVICES.
    /// @param timeout_micros The amount of time to listen for UDP broadcasts (microseconds)
    /// @return The number of devices discovered.
    FS_API ssize_t fs_obtain_network_devices_list(char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_MAX_IP_ADDRESS_LENGTH], int timeout_micros);

    /// @brief Retrieves a list of available serial devices on the system.
    /// On embedded platforms, this will depend on the platform capabilities and may not be supported.
    /// On Linux, this will scan for devices with paths matching "/dev/ttyACM*" and "/dev/ttyUSB*".
    /// On Windows, this will scan for devices with paths matching "COM*".
    /// @param device_path_list A pre-allocated list of strings to store the discovered device paths.
    /// The list should have a size of at least FS_MAX_NUMBER_DEVICES.
    /// @param timeout_micros The amount of time to scan for serial devices (microseconds).
    /// Note that on some platforms, the scanning can be slow,
    /// so it is recommended to set a longer timeout (e.g. 1 second = 1000000 microseconds).
    /// @return The number of serial devices discovered.
    FS_API ssize_t fs_obtain_serial_devices_list(char device_path_list[FS_MAX_NUMBER_DEVICES][FS_MAX_DEVICE_PATH_LENGTH], int timeout_micros);

    /// @section Device initialization functions

    /// @brief Sets the connection configuration parameters for the device.
    /// Defaults to FS_DRIVER_CONFIG_DEFAULT if you do not call this function.
    /// @param device_handle Device handle
    /// @param device_handle Device handle
    /// @param driver_config Pointer to the device configuration definition.
    /// @return 0 on success.
    FS_API int fs_set_driver_parameters(fs_device_info_t *device_handle, fs_driver_config_t *driver_config);

    /// @brief Start the device in networked mode, this will attempt to connect to the device at given IP address.
    /// @param device_handle Device handle
    /// @param device_handle Device handle
    /// @param device_ip_address String representation of the device IP address. If set to "\0", the driver will auto-scan ports (on supported platforms).
    /// @return 0 on success.
    FS_API int fs_initialize_networked(fs_device_info_t *device_handle, const char *device_ip_address);

    /// @brief Start the device in wired serial mode, this will attempt to connect to the device at the given port.
    /// If the device_handle has a name set, it will only connect to a device with that name.
    /// @param device_handle Device handle
    /// @param context On embedded platforms, pass the UART/I2C/SPI/CAN/USB handle.
    /// On Linux, Windows, Android, pass the "COM#" or "/dev/ttyACM*" path.
    /// @param serial_mode FS_COMMUNICATION_MODE_<>
    /// @return 0 on success.
    FS_API int fs_initialize_serial(fs_device_info_t *device_handle, fs_serial_handle_t context, fs_communication_mode_t serial_mode);

    /// @brief Deallocate the resources for the indicated device.
    /// Note that if you have obtained the handle through dynamic allocation, you will still need to free
    /// @param device_handle Device handle
    /// @return 0 on success.
    FS_API int fs_closedown(fs_device_info_t *device_handle);

    /// @section Stream control

    /// @brief Request the device to asynchronously stream data. This data will arrive at the native speed (e.g. 200 Hz on Trifecta-K).
    /// Due to the high data rate, this may not work well on smaller host platforms, with large numbers of devices, or at slow baud rates.
    /// For resource constrained situations, it is recommended to periodically call fs_read_one_shot() instead.
    /// @param device_handle Device handle
    /// @return 0 on success.
    FS_API int fs_start_stream(fs_device_info_t *device_handle);

    /// @brief Stop the asynchronous data stream from the indicated device.
    /// @param device_handle Device handle
    /// @return 0 on success.
    FS_API int fs_stop_stream(fs_device_info_t *device_handle);

    /// @brief Request a single reading from the device. The updated reading will arrive within 5 ms.
    /// @param device_handle Device handle
    /// @return 0 on success.
    FS_API int fs_read_one_shot(fs_device_info_t *device_handle);

    /// @brief Trigger a device restart. Afterwards, you must re-scan for the device.
    /// This function internally calls fs_closedown() to shut down the device handle.
    /// @param device_handle Device handle
    /// @return 0 on success.
    FS_API int fs_reboot_device(fs_device_info_t *device_handle);

    /// @section Data export/viewing

    /// @brief Retrieve the internal timestamp of the last received transmission from the device.
    /// @param device_handle Device handle
    /// @param device_handle Device handle
    /// @param time Pointer to the buffer for storing the timestamp.
    /// @return 0 on success.
    FS_API int fs_get_last_timestamp(fs_device_info_t *device_handle, uint32_t *time);

    /// @brief Retrieve the latest device data packet.
    /// @param device_handle Device handle
    /// @param packet_buffer Pointer to the packet buffer.
    /// @return 0 on success.
    FS_API int fs_get_raw_packet(fs_device_info_t *device_handle, fs_packet_union_t *packet_buffer);

    /// @brief Retrieve the current size of the packet queue.
    /// @param device_handle Device handle
    /// @param packet_buffer Pointer to the packet buffer.
    /// @return 0 on success.
    FS_API int fs_get_raw_packet_queue_size(fs_device_info_t *device_handle);

    /// @brief Retrieve the indicated packet number from the queue.
    /// @param device_handle Device handle
    /// @param packet_buffer Pointer to the packet buffer.
    /// @param pos The position in queue to obtain, starting from earliest first.
    /// @return 0 on success.
    FS_API int fs_get_raw_packet_from_queue(fs_device_info_t *device_handle, fs_packet_union_t *packet_buffer, int pos);

    /// @brief Pop the oldest packet from the queue.
    /// This is useful for draining all updated packets, as opposed to the peeking function fs_get_raw_packet_from_queue().
    /// @param device_handle Device handle
    /// @param packet_buffer Pointer to the packet buffer.
    /// @return 0 on success.
    FS_API int fs_pop_raw_packet_from_queue(fs_device_info_t *device_handle, fs_packet_union_t *packet_buffer);

    /// @brief Retrieve the latest device orientation (quaternion).
    /// @param device_handle Device handle
    /// @param orientation_buffer Pointer to the orientation buffer.
    /// @return 0 on success.
    FS_API int fs_get_orientation(fs_device_info_t *device_handle, fs_quaternion_t *orientation_buffer);

    /// @brief Retrieve the latest device orientation (euler angles)
    /// @param device_handle Device handle
    /// @param orientation_buffer Pointer to the orientation buffer
    /// @param degrees TRUE to output degrees, FALSE to output radians
    /// @return 0 on success.
    FS_API int fs_get_orientation_euler(fs_device_info_t *device_info, fs_vector3_t *orientation_buffer, bool degrees);

    /// @brief Retrieve the latest device acceleration.
    /// @param device_handle Device handle
    /// @param acceleration_buffer Pointer to the acceleration buffer.
    /// @return 0 on success.
    FS_API int fs_get_acceleration(fs_device_info_t *device_handle, fs_vector3_t *acceleration_buffer);

    /// @brief Retrieve the latest device angular velocity.
    /// @param device_handle Device handle
    /// @param angular_velocity_buffer Pointer to the angular velocity buffer.
    /// @return 0 on success.
    FS_API int fs_get_angular_velocity(fs_device_info_t *device_handle, fs_vector3_t *angular_velocity_buffer);

    /// @brief Retrieve the latest device magnetometer values.
    /// @param device_handle Device handle
    /// @param angular_velocity_buffer Pointer to the magnetometer values buffer. Will be NaN if no magnetometer supported.
    /// @return 0 on success.
    FS_API int fs_get_magnetic_field(fs_device_info_t *device_handle, fs_vector3_t *mag_buffer);

    /// @brief Retrieve the latest measured device velocity.
    /// @param device_handle Device handle
    /// @param velocity_buffer Pointer to the velocity buffer.
    /// @return 0 on success.
    FS_API int fs_get_velocity(fs_device_info_t *device_handle, fs_vector3_t *velocity_buffer);

    /// @brief Retrieve the latest measured device movement state.
    /// @param device_handle Device handle
    /// @param device_state_buffer Pointer to the buffer for storing the state.
    /// FS_RUN_STATUS_RUNNING when moving, FS_RUN_STATUS_IDLE when stationary.
    /// @return 0 on success.
    FS_API int fs_get_movement_state(fs_device_info_t *device_handle, fs_run_status_t *device_state_buffer);

    /// @brief Retrieve the latest device position.
    /// Note that for non-GNSS stabilized systems, there is very little meaning to this value.
    /// Only long-format (C2/C642) packets carry GNSS position fields; other
    /// packet layouts return -1.
    /// @param device_handle Device handle
    /// @param position_buffer Pointer to the position buffer.
    /// @return 0 on success.
    FS_API int fs_get_position(fs_device_info_t *device_handle, fs_vector3_d_t *position_buffer);

    /// @brief Retrieve the diagnostic status bitflags (fs_device_diagnostic_flags_t)
    /// of the last received packet: GNSS availability / RTK solution status,
    /// UTC sync state, IMU health, etc.
    /// @param device_handle Device handle
    /// @param diagnostic_flags Output buffer for the diagnostic flags bitmask.
    /// @return 0 on success.
    FS_API int fs_get_device_diagnostics(fs_device_info_t *device_handle, uint8_t *diagnostic_flags);

    /// @section Helper methods for extracting information from packets.

    /// @brief Retrieve an euler angles from a packet (given that packets by default report quaternions)
    /// @param packet The packet.
    /// @param euler_angles_out Output buffer for Euler angles (deg).
    /// @return 0 on success.
    FS_API int fs_euler_angles_from_packet(const fs_packet_union_t *packet, fs_vector3_t *euler_angles_out);

    /// @brief Retrieve the latitude, longitude, and height from the packet.
    /// @param packet The packet.
    /// @param lat_long_height Output buffer for a fs_vector3_d_t containing .x == LATITUDE, .y == LONGITUDE, .z == HEIGHT (m)
    /// @return 0 on success.
    FS_API int fs_lat_long_from_packet(const fs_packet_union_t *packet, fs_vector3_d_t *lat_long_height);

    /// @brief Retrieve the angular velocity (deg/s) from the packet.
    /// @param packet The packet.
    /// @param angular_velocity Output buffer for the angular velocity, in deg/s, with axes in the sensor body frame.
    /// @return 0 on success.
    FS_API int fs_angular_velocity_from_packet(const fs_packet_union_t *packet, fs_vector3_t *angular_velocity);

    /// @brief Retrieve the raw angular velocity (deg/s) from the packet.
    /// Preferred to use fs_angular_velocity_from_packet() for most use cases, as that one is typically a cleaner signal.
    /// @param packet
    /// @param angular_velocity
    /// @return 0 on success.
    FS_API int fs_angular_velocity_raw_from_packet(const fs_packet_union_t *packet, fs_vector3_t *angular_velocity);

    /// @brief Retrieve the acceleration (m/s^2) from the packet.
    /// @param packet The packet.
    /// @param angular_velocity Output buffer for the acceleration (m/s^2), with axes in the sensor body frame.
    /// @return 0 on success.
    FS_API int fs_acceleration_from_packet(const fs_packet_union_t *packet, fs_vector3_t *acceleration);

    /// @brief Retrieve the raw acceleration (m/s^2) from the packet.
    /// Preferred to use fs_angular_velocity_from_packet() for most use cases, as that one is typically a cleaner signal.
    /// @param packet
    /// @param acceleration
    /// @return 0 on success.
    FS_API int fs_acceleration_raw_from_packet(const fs_packet_union_t *packet, fs_vector3_t *acceleration);

    /// @brief Retrieves the magnetometer values (mG) from the packet. Note that only devices with an actual magnetometer can do this.
    /// @param packet The packet.
    /// @param mag_values Buffer to store the values. If no magnetometer on board, will be all NaN.
    /// @return 0 on success.
    FS_API int fs_magnetic_field_from_packet(const fs_packet_union_t *packet, fs_vector3_t *mag_values);

    /// @brief Retrieve the barometric pressure (Pa) from the packet.
    /// @param packet The packet.
    /// @param pres_value Output buffer for the pressure, in Pa.
    /// @return 0 on success.
    FS_API int fs_barometric_pressure_from_packet(const fs_packet_union_t *packet, float *pres_value);

    /// @brief Retrieve velocity (m/s) from the packet. This is only applicable to Trifecta-M devices.
    /// @param packet The packet.
    /// @param velocity Output buffer for the velocity (m/s).
    /// @return 0 on success.
    FS_API int fs_velocity_from_packet(const fs_packet_union_t *packet, fs_vector3_t *velocity);

    /// @brief Retrieve the heading (yaw angle, deg) from the packet's quaternion.
    /// For GNSS-stabilized heading, verify FS_DEVICE_DIAG_GNSS_RTK_MB via
    /// fs_gnss_status_from_packet() first.
    /// @param packet The packet.
    /// @param heading_deg Output buffer for the heading in degrees.
    /// @return 0 on success.
    FS_API int fs_heading_from_packet(const fs_packet_union_t *packet, float *heading_deg);

    /// @brief Retrieve the GNSS/INS diagnostic status bitflags from the packet
    /// (fs_device_diagnostic_flags_t bitmask: GNSS availability, RTK fix/float/
    /// moving-baseline status, UTC sync, IMU health, ...).
    /// @param packet The packet.
    /// @param diagnostic_flags Output buffer for the diagnostic flags bitmask.
    /// @return 0 on success.
    FS_API int fs_gnss_status_from_packet(const fs_packet_union_t *packet, uint8_t *diagnostic_flags);

    /// @section Device configuration methods

    /// @brief Sets the device name. Note that changes are applied on restart.
    /// @param device_handle
    /// @param name
    /// @return 0 on success.
    FS_API int fs_set_device_name(fs_device_info_t *device_handle, const char name[32]);

    /// @brief Set all enabled communication modes of the device. Note that changes are applied on restart.
    /// @param device_handle Device handle
    /// @param modes The device operating modes, should be an OR flag of fs_communication_mode_t
    /// @return 0 on success.
    FS_API int fs_set_communication_mode(fs_device_info_t *device_handle, int modes);

    /// @brief Set the network SSID/PW of the device. Note that changes are applied on restart.
    /// @param device_handle
    /// @param ssid
    /// @param pw
    /// @param access_point TRUE to set for AP mode, FALSE to set for STA mode.
    /// @return 0 on success.
    FS_API int fs_set_network_parameters(fs_device_info_t *device_handle, const char ssid[32], const char pw[64], bool access_point);

    /// @brief Device UDP port is typically controlled in the backend, but can be changed if necessary. Non-volatile.
    /// @param device_handle Device handle (Wi-Fi mode should be enabled)
    /// @param port Between 1024-65535
    /// @return 0 on success.
    FS_API int fs_set_network_udp_port(fs_device_info_t *device_handle, int port);

    /// @brief Set baudrate of UART interface.
    /// @param device_handle
    /// @param baudrate Allowed range: 921,600 - 3,000,000. Exceeding these limits may cause lag or instability.
    /// @return 0 on success.
    FS_API int fs_set_serial_uart_baudrate(fs_device_info_t *device_handle, int baudrate);

    /// @brief Set the GNSS baseline. Only applicable for GNSS-enabled devices, such as Trifecta-M series.
    /// @param device_handle
    /// @param baseline <x,y,z> baseline between GNSS_1 and GNSS_0 antennas. Unit in meters [m].
    /// @return 0 on success.
    FS_API int fs_set_gnss_baseline(fs_device_info_t *device_handle, fs_vector3_t baseline);

    /// @brief Set the GNSS lever arm. Only applicable for GNSS-enabled devices, such as Trifecta-M series.
    /// @param device_handle
    /// @param lever_arm <x,y,z> lever arm between GNSS_0 antenna and the IMU mounting point. Unit in meters [m].
    /// @return 0 on success.
    FS_API int fs_set_gnss_lever_arm(fs_device_info_t *device_handle, fs_vector3_t lever_arm);

    /// @brief Manually set the AHRS yaw angle to a known value. Non-volatile.
    /// NOTE: However, this procedure is usually performed automatically when connected with a compatible GNSS.
    /// @param device_handle Device handle
    /// @param heading_deg The desired angle.
    /// @return 0 on success.
    FS_API int fs_set_ahrs_heading(fs_device_info_t *device_handle, float heading_deg);

    /// @brief Manually set the INS position, this is typically used to update the device position from an
    /// external GNSS system. The position is sent as WGS84 latitude/longitude/height.
    /// @param device_handle Device handle
    /// @param position WGS84 position: .x == latitude [deg], .y == longitude [deg], .z == height [m].
    /// @return 0 on success.
    FS_API int fs_set_ins_position(fs_device_info_t *device_handle, fs_vector3_d_t *position);

    /// @brief Set the device date/time. If a PPS signal was detected in the last
    /// second, the device will backdate the time to the PPS edge.
    /// @param device_handle Device handle
    /// @param day Day of month (1-31)
    /// @param month Month (1-12)
    /// @param year Full year (>= 2020)
    /// @param hour Hour (0-23)
    /// @param minute Minute (0-59)
    /// @param second Second (0-60, leap seconds allowed)
    /// @param millisecond Millisecond (0-999)
    /// @param timezone_hours Time zone offset from UTC in hours (-14..+14)
    /// @return 0 on success.
    FS_API int fs_set_date_time(fs_device_info_t *device_handle, int day, int month, int year,
                                int hour, int minute, int second, int millisecond, int timezone_hours);

    /// @section

    /// @brief
    /// @param device_handle
    /// @param device_config_info
    /// @return 0 on success.
    FS_API int fs_get_device_operating_state(fs_device_info_t *device_handle, fs_device_params_t *device_params_info);

    /// @brief
    /// @param device_handle
    /// @param desc
    /// @return 0 on success.
    FS_API int fs_get_device_descriptors(fs_device_info_t *device_handle, fs_device_descriptor_t *desc);

    /// @section Utilities

    /// @brief Quaternion to euler angle conversion
    /// @param euler_angles
    /// @param quaternion
    /// @return
    FS_API int fs_eulers_from_quaternion(fs_vector3_t *euler_angles, const fs_quaternion_t *quaternion);

    /// @section Replaying

    /// @brief Allocate a new device handle for use externally.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// @return A default-initialized device handle.
    FS_API fs_replay_t *fs_export_allocate_replay();

    /// @brief Deallocate the exported device handle.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// This should only be called AFTER fs_replay_close().
    /// @param device The DYNAMICALLY ALLOCATED device handle
    /// @return None
    FS_API void fs_export_free_replay(fs_replay_t *replay);

    /// @brief Attempts to open the replay file at given path.
    /// @param r Replay handle (This is managed by the backend, so treat it as opaque.)
    /// @param path The path to the file to load, should be a CSV exported by this library.
    /// @param sparse_step This value is typically set to FS_REPLAY_DEFAULT_STEP.
    /// @return 0 on success.
    FS_API int fs_replay_open(fs_replay_t *r, const char *path, uint32_t sparse_step);

    /// @brief Gets the size of the replay file. Must already have been loaded by fs_replay_open().
    /// @param r r Replay handle (This is managed by the backend, so treat it as opaque.)
    /// @return The number of elements in the replay.
    FS_API size_t fs_replay_get_size(const fs_replay_t *r);

    /// @brief Advance to the next timestep in the saved data.
    /// @param r Replay handle (This is managed by the backend, so treat it as opaque.)
    /// @param out The fs_packet_union_t to copy the data into.
    /// @return 0 on success.
    FS_API int fs_replay_read_next(fs_replay_t *r, fs_packet_union_t *out);

    /// @brief Advance to the arbitrary index in the saved data.
    /// @param r Replay handle (This is managed by the backend, so treat it as opaque.)
    /// @param line_index The index of the line that we want to skip to.
    /// @param out The fs_packet_union_t to copy the data into.
    /// @return 0 on success.
    FS_API int fs_replay_read_line(fs_replay_t *r, uint32_t line_index, fs_packet_union_t *out);

    /// @brief Close the replay handle. This is important, since fs_replay_t contains dynamic memory allocation.
    /// @param r Replay handle (This is managed by the backend, so treat it as opaque.)
    /// @return None.
    FS_API void fs_replay_close(fs_replay_t *r);

    /// @section Saving

    /// @brief Allocate a new save handle for use externally.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// @return A default-initialized save handle.
    FS_API fs_save_device_t *fs_export_allocate_save();

    /// @brief Deallocate the exported save handle.
    /// This should only be used for purposes of external bindings (e.g. C# or Python)
    /// For native C/C++ uses, it is much more preferable to statically allocate.
    /// @param device The DYNAMICALLY ALLOCATED save handle
    /// @return None
    FS_API void fs_export_free_save(fs_save_device_t *device);

    /// @brief Create and initialize a saver context with the given configuration.
    /// @param saver Pointer to saver context to initialize (must not be NULL)
    /// @param cfg Configuration for the saver (if NULL, defaults will be used)
    /// @return 0 on success, non-zero on error
    FS_API int fs_save_init(fs_save_device_t *device, const fs_save_config_t *cfg);

    /// @brief Destroy saver context and close all open files
    FS_API void fs_save_destroy(fs_save_device_t *device);

    /// @brief Begin saving for a specific device.
    /// Uses fs_device_info_t to derive filename, metadata, etc.
    /// Returns 0 on success, non-zero on error.
    FS_API int fs_save_begin_device(fs_save_device_t *device, fs_device_info_t *dev);

    /// @brief Stop saving for a specific device and close its file.
    /// Safe to call multiple times; returns 0 on success.
    FS_API int fs_save_end_device(fs_save_device_t *device, fs_device_info_t *dev);

    /// @section Debug utilities - This should typically not be used at all.

    /// @brief Toggle logging (logging is disabled by default because it is a latency penalty).
    /// You should not enable it unless debugging some specific issue, like during driver porting.
    /// @param do_enable TRUE to turn logging on.
    /// @return 0 on success.
    FS_API int fs_enable_logging(bool do_enable);

    /// @brief Toggle logging, but redirect it to a given path (logging is disabled by default because it is a latency penalty).
    /// You should not enable it unless debugging some specific issue, like during driver porting.
    /// @param do_enable TRUE to turn logging on.
    /// @return 0 on success.
    FS_API int fs_enable_logging_at_path(const char *path, bool do_enable);

    /// @brief Danger! Factory reset clears all user configurations. Use only when needed.
    /// @param device_handle
    /// @return 0 on success.
    FS_API int fs_factory_reset(fs_device_info_t *device_handle);

#ifdef __cplusplus
}
#endif

#endif
