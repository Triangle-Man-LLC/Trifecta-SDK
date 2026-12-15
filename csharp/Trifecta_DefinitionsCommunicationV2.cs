using System.Runtime.InteropServices;

public static class FsConstants
{
    public const int FS_TRIFECTA_PORT = 8888;
    public const int FS_TRIFECTA_DEVICE_IDENTIFY_PORT = 6868;
    public const int FS_TRIFECTA_SERIAL_BAUDRATE = 2000000;
    public const int FS_MAX_DATA_LENGTH = 512;

    public const int FS_MAX_CMD_QUEUE_LENGTH = 16;
    public const int FS_MAX_CMD_LENGTH = 256;

    public const int FS_MAX_NUMBER_DEVICES = 16;
    public const int FS_MAX_DEVICE_PATH_LENGTH = 256;
    public const int FS_MAX_IP_ADDRESS_LENGTH = 64;

    public const int FS_MAX_PACKET_QUEUE_LENGTH = 16;
    public const int FS_MAX_PACKET_LENGTH = 256;

    public const int FS_REPLAY_DEFAULT_STEP = 200;

    public const char FS_SERIAL_PACKET_HEADER_B64 = ':';   // PACKET_HEADER
    public const char FS_SERIAL_PACKET_HEADER_BIN = '@';   // PACKET_HEADER_V2
    public const char FS_SERIAL_PACKET_FOOTER = '!';       // PACKET_FOOTER
    public const char FS_SERIAL_COMMAND_TERMINATOR = ';';  // CMD_TERMINATOR
}

/// @brief Mirrors fs_command_t in FS_Trifecta_Defs_Communication.h
public enum FsCommand : byte
{
    CMD_RESTART = (byte)'R',          // Restart the device "R0;"
    CMD_CLEAR_CONFIG = (byte)'C',     // Clear all saved settings "C0;"
    CMD_SET_SSID = (byte)'S',         // Set SSID for WiFi connection (UART only) "S<STA_SSID>;"
    CMD_SET_PASSWORD = (byte)'P',     // Set password for WiFi connection (UART only) "P<STA_PASSWORD>;"
    CMD_SET_SSID_AP = (byte)'q',      // Set SSID for access point WiFi connection (UART only) "q<AP_SSID>;"
    CMD_SET_PASSWORD_AP = (byte)'w',  // Set password for access point WiFi connection (UART only) "w<AP_PASSWORD>;"
    CMD_SET_DEV_NAME = (byte)'N',     // Set device name "N<DEVICE_NAME>;"
    CMD_SETUP_FINISH = (byte)'F',     // Restart the device following setup "F0;"

    CMD_IDENTIFY = (byte)'I',                       // Request identification (device name) "I0;"
    CMD_IDENTIFY_PARAM_DEV_SN = (byte)'p',          // Respond with device serial number "p0;"
    CMD_IDENTIFY_PARAM_DEVMODEL = (byte)'m',        // Respond with device model name "m0;"
    CMD_IDENTIFY_PARAM_DEVFWVERSION = (byte)'f',    // Respond with firmware version "f0;"
    CMD_IDENTIFY_PARAM_DEVDESC = (byte)'d',         // Respond with device description "d0;"
    CMD_IDENTIFY_PARAM_UART_BAUD_RATE = (byte)'b',  // Respond with UART baud rate "b0;"
    CMD_IDENTIFY_PARAM_SSID = (byte)'s',            // Respond with current SSID (STA) "s0;"
    CMD_IDENTIFY_PARAM_SSID_AP = (byte)'1',         // Respond with current SSID (AP) "10;"
    CMD_IDENTIFY_PARAM_PASSWORD_AP = (byte)'3',     // Respond with AP password "30;"
    CMD_IDENTIFY_PARAM_TRANSMIT = (byte)'t',        // Respond with transmit mode "t-1;"

    CMD_SET_GNSS_BASELINE = (byte)'B',  // Set baseline between GNSS antennas "B<X>,<Y>,<Z>;"
    CMD_SET_GNSS_LEVER_ARM = (byte)'L', // Set lever arm between GNSS_0 and IMU origin "L<X>,<Y>,<Z>;"

    CMD_SET_POSITION = (byte)'0',           // Reset INS position: "0<type>,<X>,<Y>,<Z>;" (fs_gnss_position_format_t)
    CMD_SET_ORIENTATION_OFFSET = (byte)'Q', // Set orientation offset: "Q0;" clear, "Q1;" use current, else "Q<W>,<X>,<Y>,<Z>;"
    CMD_SET_YAW_DEG = (byte)'y',            // Set yaw angle (degrees) "y<DEG>;"

    CMD_SET_DATE_TIME = (byte)'T', // Set date/time "T<DAY>,<MONTH>,<YEAR>,<HR>:<MIN>:<SEC>.<MSEC>,<TZ>;"

    CMD_STREAM = (byte)'A',             // Start/stop streaming "A<0 == STOP, 1 == STREAM, 2 == ONE SHOT>;"
    CMD_SET_LISTENING_PORT = (byte)'l', // Set target UDP listener port on host "l<PORT 1024-65535>;"

    CMD_CALIBRATE_SENSOR_INTERNAL = (byte)'z', // Calibrate internal sensor
    CMD_CALIBRATE_SENSOR_EXTERNAL = (byte)'j', // Calibrate external sensor

    CMD_OTA = (byte)'@',                // Begin/end OTA update "@1;" / "@0;"

    CMD_DISPLAYMODE = (byte)'D',        // Set display mode "D<MODE 0-9>;"

    CMD_SET_FRAMING_MODE = (byte)'G',   // Select outbound framing "G0;" base64, "G1;" binary
}

/// <summary>
/// Outbound framing applied to streamed packets on the serial links.
/// </summary>
public enum FsFramingMode : int
{
    /// <summary>':' + base64(payload) + '!'</summary>
    FS_FRAMING_BASE64 = 0,

    /// <summary>'@' + raw payload + '!' - avoids base64's 33% overhead.</summary>
    FS_FRAMING_BINARY = 1,
}

public enum FsCommunicationMode : int
{
    Uninitialized = -1,
    UsbCdc = 0,
    Uart = 1,
    TcpUdp = 2,
    TcpUdpAp = 4,
    Can = 8,
    I2c = 16,
    EspNow = 32,
    Spi = 64,
    Ble = 128
}

/// @brief Mirrors fs_command_info_t: primarily for defining inbound commands
[StructLayout(LayoutKind.Sequential, Pack = 1)]
public struct FsCommandInfo
{
    public FsCommunicationMode Source;

    [MarshalAs(UnmanagedType.ByValArray, SizeConst = FsConstants.FS_MAX_CMD_LENGTH)]
    public byte[] Payload;
}

/// @brief Mirrors fs_device_broadcast_information_packet:
/// broadcast packets used for device discovery on the network.
[StructLayout(LayoutKind.Sequential, Pack = 1, CharSet = CharSet.Ansi)]
public struct FsDeviceBroadcastInformationPacket
{
    public uint MagicNumber; // == 0x88886868

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
    public string DeviceName;

    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 39)]
    public string DeviceIp;
}
