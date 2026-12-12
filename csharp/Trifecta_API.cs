using System;
using System.Runtime.InteropServices;

using FsDeviceInfo = System.IntPtr;
using FsReplay = System.IntPtr;
using FsSaveDevice = System.IntPtr;

/// @brief Complete C# P/Invoke bindings for the Trifecta GNSS/INS/IMU SDK.
/// Mirrors the exported (externally usable) API declared in FS_Trifecta.h.
public static class Trifecta_API
{
// NOTE: DllImport requires a compile-time constant library name, so the native
// library is selected via preprocessor defines rather than runtime OS detection.
// When building for a non-Unity, non-standard target, rely on WINDOWS / UNIX
// (defined automatically by modern .NET SDK TFMs), or pass
// /d:NATIVE_LIB_OVERRIDE_NAME=\"<library name>\" to the compiler.
#if UNITY_STANDALONE_WIN || UNITY_EDITOR_WIN
    private const string NativeLib = "DriverTrifecta.dll";

#elif UNITY_STANDALONE_LINUX || UNITY_EDITOR_LINUX
    private const string NativeLib = "libDriverTrifecta.so";

#elif UNITY_STANDALONE_OSX || UNITY_EDITOR_OSX
    private const string NativeLib = "libDriverTrifecta.dylib";

#elif WINDOWS
    private const string NativeLib = "DriverTrifecta.dll";

#elif UNIX
    private const string NativeLib = "libDriverTrifecta.so";

#elif NATIVE_LIB_OVERRIDE_NAME
    private const string NativeLib = NATIVE_LIB_OVERRIDE_NAME;

#else
    // Fallback: assumes a Posix system. Override via NATIVE_LIB_OVERRIDE_NAME if needed.
    private const string NativeLib = "libDriverTrifecta.so";
#endif

    private const int MarshalStringSize = 4096; // generous upper bound for string arguments

    // ================================================================
    // Device allocation and lifecycle
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern FsDeviceInfo fs_export_allocate_device();

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void fs_export_free_device(FsDeviceInfo device);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_driver_parameters(FsDeviceInfo device, ref FsDriverConfig config);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_initialize_networked(FsDeviceInfo device, [MarshalAs(UnmanagedType.LPStr)] string ipAddress);

    /// @brief On Linux/Windows, "port" is a device path (e.g. "/dev/ttyACM0" or "COM3")
    /// that the native layer casts to an fs_serial_handle_t.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int fs_initialize_serial(FsDeviceInfo device, [MarshalAs(UnmanagedType.LPStr)] string port, FsCommunicationMode mode);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_closedown(FsDeviceInfo device);

    // ================================================================
    // Device enumeration / discovery
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    private static extern long fs_obtain_network_devices_list(byte[] ip_addr_list, int timeout_micros);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    private static extern long fs_obtain_serial_devices_list(byte[] device_path_list, int timeout_micros);

    /// @brief Listens for UDP broadcasts and returns the IP addresses of discovered devices.
    /// @param timeout_micros Amount of time to listen for UDP broadcasts (microseconds).
    /// @return The number of devices discovered, or a negative error code.
    /// NOTE: Only one thread should call this function at a time.
    public static int ObtainNetworkDevicesList(int timeoutMicros, out string[] deviceIpAddresses)
    {
        deviceIpAddresses = new string[FsConstants.FS_MAX_NUMBER_DEVICES];
        byte[] buffer = new byte[FsConstants.FS_MAX_NUMBER_DEVICES * FsConstants.FS_MAX_IP_ADDRESS_LENGTH];
        long count = fs_obtain_network_devices_list(buffer, timeoutMicros);
        deviceIpAddresses = FsBindingsUtils.SplitFixedStringTable(buffer, deviceIpAddresses.Length);
        return (int)count;
    }

    /// @brief Scans the system for available serial devices (e.g. "/dev/ttyACM*" on Linux, "COM*" on Windows).
    /// @param timeout_micros Amount of time to scan (microseconds). Scanning can be slow; consider >= 1000000.
    /// @return The number of serial devices discovered, or a negative error code.
    public static int ObtainSerialDevicesList(int timeoutMicros, out string[] devicePaths)
    {
        devicePaths = new string[FsConstants.FS_MAX_NUMBER_DEVICES];
        byte[] buffer = new byte[FsConstants.FS_MAX_NUMBER_DEVICES * FsConstants.FS_MAX_DEVICE_PATH_LENGTH];
        long count = fs_obtain_serial_devices_list(buffer, timeoutMicros);
        devicePaths = FsBindingsUtils.SplitFixedStringTable(buffer, devicePaths.Length);
        return (int)count;
    }

    // ================================================================
    // Stream control
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_start_stream(FsDeviceInfo device);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_stop_stream(FsDeviceInfo device);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_read_one_shot(FsDeviceInfo device);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_reboot_device(FsDeviceInfo device);

    // ================================================================
    // Data export/viewing
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_last_timestamp(FsDeviceInfo device, out uint time);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_raw_packet(FsDeviceInfo device, ref FsPacketUnion packetBuffer);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_raw_packet_queue_size(FsDeviceInfo device);

    /// @brief Peek at the indicated packet in the queue (earliest first), without removing it.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_raw_packet_from_queue(FsDeviceInfo device, ref FsPacketUnion packetBuffer, int pos);

    /// @brief Pop the oldest packet from the queue, draining updated packets.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_pop_raw_packet_from_queue(FsDeviceInfo device, ref FsPacketUnion packetBuffer);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_orientation(FsDeviceInfo device, out FsQuaternion orientationBuffer);

    /// @param degrees TRUE to output degrees, FALSE to output radians.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_orientation_euler(FsDeviceInfo device, out FsVector3 orientationBuffer, [MarshalAs(UnmanagedType.I1)] bool degrees);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_acceleration(FsDeviceInfo device, out FsVector3 accelerationBuffer);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_angular_velocity(FsDeviceInfo device, out FsVector3 angularVelocityBuffer);

    /// @brief Latest magnetometer values [mG]. NaN if no magnetometer supported.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_magnetic_field(FsDeviceInfo device, out FsVector3 magBuffer);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_velocity(FsDeviceInfo device, out FsVector3 velocityBuffer);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_movement_state(FsDeviceInfo device, out FsRunStatus deviceStateBuffer);

    /// @brief Latest device position. Only long-format (C2/C642) packets carry
    /// GNSS position fields; other packet layouts return -1.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_position(FsDeviceInfo device, out FsVector3D positionBuffer);

    /// @brief Diagnostic status bitflags (FsDeviceDiagnosticFlags) of the last received packet.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_device_diagnostics(FsDeviceInfo device, out byte diagnosticFlags);

    // ================================================================
    // Helper methods for extracting information from packets
    // ================================================================

    /// @brief Euler angles (deg) from a packet's quaternion.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_euler_angles_from_packet(ref FsPacketUnion packet, out FsVector3 eulerAnglesOut);

    /// @brief Latitude/longitude/height from a packet: .x == LATITUDE, .y == LONGITUDE, .z == HEIGHT (m).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_lat_long_from_packet(ref FsPacketUnion packet, out FsVector3D latLongHeight);

    /// @brief Compensated angular velocity (deg/s), body frame.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_angular_velocity_from_packet(ref FsPacketUnion packet, out FsVector3 angularVelocity);

    /// @brief Raw angular velocity (deg/s).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_angular_velocity_raw_from_packet(ref FsPacketUnion packet, out FsVector3 angularVelocity);

    /// @brief Compensated acceleration (m/s^2), body frame.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_acceleration_from_packet(ref FsPacketUnion packet, out FsVector3 acceleration);

    /// @brief Raw acceleration (m/s^2).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_acceleration_raw_from_packet(ref FsPacketUnion packet, out FsVector3 acceleration);

    /// @brief Magnetometer values (mG). All NaN if no magnetometer on board.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_magnetic_field_from_packet(ref FsPacketUnion packet, out FsVector3 magValues);

    /// @brief Barometric pressure (Pa).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_barometric_pressure_from_packet(ref FsPacketUnion packet, out float presValue);

    /// @brief Velocity (m/s). Only applicable to Trifecta-M devices.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_velocity_from_packet(ref FsPacketUnion packet, out FsVector3 velocity);

    /// @brief Heading (yaw angle, deg) from the packet's quaternion.
    /// For GNSS-stabilized heading, verify FsDeviceDiagnosticFlags.FS_DEVICE_DIAG_GNSS_RTK_MB first.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_heading_from_packet(ref FsPacketUnion packet, out float headingDeg);

    /// @brief GNSS/INS diagnostic status bitflags (FsDeviceDiagnosticFlags) from the packet.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_gnss_status_from_packet(ref FsPacketUnion packet, out byte diagnosticFlags);

    // ================================================================
    // Device configuration methods
    // ================================================================

    /// @brief Manually set the AHRS yaw angle to a known value. Non-volatile.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_ahrs_heading(FsDeviceInfo device, float headingDeg);

    /// @brief Manually set the INS position (WGS84): .x == latitude [deg], .y == longitude [deg], .z == height [m].
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_ins_position(FsDeviceInfo device, ref FsVector3D position);

    /// @brief Set the device name. Note that changes are applied on restart.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int fs_set_device_name(FsDeviceInfo device, [MarshalAs(UnmanagedType.LPStr)] string name);

    /// @brief Set all enabled communication modes (OR flag of FsCommunicationMode). Changes applied on restart.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_communication_mode(FsDeviceInfo device, int modes);

    /// @brief Set the network SSID/PW. Changes applied on restart.
    /// @param accessPoint TRUE for AP mode, FALSE for STA mode.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int fs_set_network_parameters(FsDeviceInfo device,
        [MarshalAs(UnmanagedType.LPStr)] string ssid,
        [MarshalAs(UnmanagedType.LPStr)] string pw,
        [MarshalAs(UnmanagedType.I1)] bool accessPoint);

    /// @brief Set the device UDP port (1024-65535). Non-volatile.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_network_udp_port(FsDeviceInfo device, int port);

    /// @brief Set UART baudrate. Allowed range: 921,600 - 3,000,000.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_serial_uart_baudrate(FsDeviceInfo device, int baudrate);

    /// @brief Set the GNSS antenna baseline <x,y,z> [m] (GNSS_1 - GNSS_0). Trifecta-M series only.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_gnss_baseline(FsDeviceInfo device, FsVector3 baseline);

    /// @brief Set the GNSS lever arm <x,y,z> [m] (GNSS_0 antenna to IMU mounting point). Trifecta-M series only.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_gnss_lever_arm(FsDeviceInfo device, FsVector3 leverArm);

    /// @brief Set the device date/time. If a PPS signal was detected in the last second,
    /// the device will backdate the time to the PPS edge.
    /// @param timezoneHours Time zone offset from UTC in hours (-14..+14).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_set_date_time(FsDeviceInfo device,
        int day, int month, int year,
        int hour, int minute, int second, int millisecond, int timezoneHours);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_device_operating_state(FsDeviceInfo device, ref FsDeviceParams deviceParamsInfo);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_get_device_descriptors(FsDeviceInfo device, ref FsDeviceDescriptor desc);

    // ================================================================
    // Utilities
    // ================================================================

    /// @brief Quaternion to euler angle conversion (deg).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_eulers_from_quaternion(out FsVector3 eulerAngles, ref FsQuaternion quaternion);

    // ================================================================
    // Replaying
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern FsReplay fs_export_allocate_replay();

    /// @brief Free a replay handle. Only call AFTER fs_replay_close().
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void fs_export_free_replay(FsReplay replay);

    /// @brief Open the replay file at the given path (a CSV exported by this library).
    /// @param sparseStep Typically FsConstants.FS_REPLAY_DEFAULT_STEP.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int fs_replay_open(FsReplay r, [MarshalAs(UnmanagedType.LPStr)] string path, uint sparseStep);

    /// @brief Size of the loaded replay file. Must already have been loaded by fs_replay_open().
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr fs_replay_get_size(FsReplay r);

    /// @brief Advance to the next timestep in the saved data.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_replay_read_next(FsReplay r, ref FsPacketUnion outPacket);

    /// @brief Advance to the arbitrary line index in the saved data.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_replay_read_line(FsReplay r, uint lineIndex, ref FsPacketUnion outPacket);

    /// @brief Close the replay handle (frees internal dynamic memory).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void fs_replay_close(FsReplay r);

    // ================================================================
    // Saving
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern FsSaveDevice fs_export_allocate_save();

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void fs_export_free_save(FsSaveDevice device);

    /// @brief Initialize a saver context with the given configuration.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_save_init(FsSaveDevice device, ref FsSaveConfig cfg);

    /// @brief Destroy saver context and close all open files.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void fs_save_destroy(FsSaveDevice device);

    /// @brief Begin saving data for a specific device (derives filename/metadata from the device).
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_save_begin_device(FsSaveDevice device, FsDeviceInfo dev);

    /// @brief Stop saving for a specific device and close its file. Safe to call multiple times.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_save_end_device(FsSaveDevice device, FsDeviceInfo dev);

    // ================================================================
    // Debug utilities - typically not used in production
    // ================================================================

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_enable_logging([MarshalAs(UnmanagedType.I1)] bool doEnable);

    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int fs_enable_logging_at_path([MarshalAs(UnmanagedType.LPStr)] string path, [MarshalAs(UnmanagedType.I1)] bool doEnable);

    /// @brief Danger! Factory reset clears all user configurations. Use only when needed.
    [DllImport(NativeLib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int fs_factory_reset(FsDeviceInfo device);
}

/// @brief Internal helpers for the C# bindings (not part of the native API).
internal static class FsBindingsUtils
{
    /// @brief Split a flat byte buffer of null-terminated fixed-size C strings
    /// into a managed string array, dropping empty entries.
    public static string[] SplitFixedStringTable(byte[] buffer, int capacity)
    {
        if (buffer == null || buffer.Length == 0)
            return new string[0];

        var results = new System.Collections.Generic.List<string>(capacity);
        int entrySize = buffer.Length / Math.Max(1, capacity);
        if (entrySize <= 0)
            return new string[0];

        for (int i = 0; i < capacity; i++)
        {
            int offset = i * entrySize;
            int end = offset;
            while (end < offset + entrySize && buffer[end] != 0)
                ++end;
            if (end > offset)
                results.Add(System.Text.Encoding.ASCII.GetString(buffer, offset, end - offset));
        }
        return results.ToArray();
    }
}
