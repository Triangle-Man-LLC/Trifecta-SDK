using System;
using System.Runtime.InteropServices;

/// @brief Mirrors fs_device_id_t in FS_Trifecta_Defs.h
public enum FsDeviceId : int
{
    Unknown = 0,
    TK = 1,   // Trifecta-K (IMU - Unspecified)
    TK0 = 10, // Trifecta-K0 (IMU - Compact version)
    TK1 = 11, // Trifecta-K1 (IMU - Standard performance)
    TK2 = 12, // Trifecta-K2 (IMU - High performance)
    TM = 2,   // Trifecta-M (GNSS/INS - Unspecified)
    TM0 = 20, // Trifecta-M0 (RTK GNSS/INS - Single Antenna)
    TM1 = 21, // Trifecta-M1 (RTK GNSS/INS - Dual antenna)
    TM2 = 22, // Trifecta-M2 (RTK GNSS/INS - Dual antenna)
    STV = 3,  // Super Trifecta (Unspecified)
    STV1 = 31, // Super Trifecta 1
    STV2 = 32, // Super Trifecta 2
}

/// @brief Mirrors fs_run_status_t in FS_Trifecta_Defs.h
public enum FsRunStatus : int
{
    Error = -1,
    Idle = 0,
    Running = 1
}

/// @brief Mirrors fs_driver_config_t in FS_Trifecta_Defs.h
/// NOTE: the C struct is NOT packed; the default layout matches (bool + 3 bytes padding + ints).
[StructLayout(LayoutKind.Sequential)]
public struct FsDriverConfig
{
    [MarshalAs(UnmanagedType.I1)] // C99 bool (1 byte)
    public bool UseSerialInterruptMode;

    public int SerialDataReadyGpio;

    public int BackgroundTaskPriority;
    public int BackgroundTaskCoreAffinity;
    public int ReadTimeoutMicros;
    public int TaskWaitMs;
    public int TaskStackSizeBytes;

    /// @brief Returns the FS_DRIVER_CONFIG_DEFAULT values for the host platform
    /// (Linux/Windows: no interrupt mode, no preferred priority/core, 1000us read timeout, 3ms task wait).
    public static FsDriverConfig Default()
    {
#if UNITY_STANDALONE_WIN || UNITY_EDITOR_WIN || UNITY_STANDALONE_LINUX || UNITY_EDITOR_LINUX || UNITY_STANDALONE_OSX || UNITY_EDITOR_OSX
        return new FsDriverConfig
        {
            UseSerialInterruptMode = false,
            BackgroundTaskPriority = -1,
            BackgroundTaskCoreAffinity = -1,
            ReadTimeoutMicros = 1000,
            TaskWaitMs = 3,
            TaskStackSizeBytes = 0,
        };
#else
        return new FsDriverConfig
        {
            UseSerialInterruptMode = false,
            BackgroundTaskPriority = 6,
            BackgroundTaskCoreAffinity = 1,
            ReadTimeoutMicros = 1000,
            TaskWaitMs = 3,
            TaskStackSizeBytes = 4096,
        };
#endif
    }
}

/// @brief Mirrors fs_device_descriptor_t in FS_Trifecta_Defs.h
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct FsDeviceDescriptor
{
    public FsDeviceId DeviceId; // fs_device_id_t

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string DeviceName;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string DeviceFw;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
    public string DeviceDesc;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string DeviceSn;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string DeviceModel;
}

/// @brief Mirrors fs_device_params_t in FS_Trifecta_Defs.h
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct FsDeviceParams
{
    public FsCommunicationMode CommunicationMode; // fs_communication_mode_t
    public FsRunStatus Status;                    // Idle = stopped, Running = active, Error = error

    public int AllEnabledInterfaces;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 39)]
    public string IpAddr;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string Ssid;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string SsidAp;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 64)]
    public string PwAp;

    public int TcpPort;
    public int UdpPort;

    public IntPtr TcpSock; // fs_sock_t (intptr_t)
    public IntPtr UdpSock; // fs_sock_t (intptr_t)

    /// E.g. "COM<X>" on Windows and "/dev/ttyACM*" on Linux. Not used on most embedded platforms.
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)]
    public string SerialPath;

    public IntPtr SerialPort; // fs_serial_handle_t (intptr_t)

    public int Baudrate;
    public int Ping; // Time since last received communication from device
    public ulong HpTimestamp; // Accurate timestamp of most recent packet (serial interrupt mode only)
}

/// @brief Mirrors fs_save_config_t in FS_Trifecta_Saver.h
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct FsSaveConfig
{
    /// Directory where CSV files will be written (must exist or be creatable)
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)]
    public string OutputDirectory;

    /// Optional filename prefix (e.g. "Trifecta_")
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)]
    public string FilenamePrefix;

    /// If non-zero, include timestamp (yyyyMMddHHmmss) in filename
    public int IncludeTimestampInFilename;

    /// If non-zero, write CSV header line at file creation
    public int WriteHeader;
}
