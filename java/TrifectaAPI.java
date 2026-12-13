/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

package com.trifecta;

/**
 * JNI binding for the Trifecta driver.
 *
 * <p>Every method here is a thin, one-to-one mapping of the C function of the same name.
 * Return values are the driver's own status codes and are passed through untranslated; see
 * {@link #describeStatus(int)} for a readable rendering of the ones the driver documents.
 *
 * <p>Device handles are {@code fs_device_info_t *} passed as a {@code long}, matching how the
 * C# binding passes {@code IntPtr}. A handle is only valid between a successful
 * {@link #fs_export_allocate_device} and the matching {@link #fs_export_free_device}; closing
 * a handle twice, or using one after {@link #fs_export_free_device}, is undefined behaviour in
 * the driver and will usually crash the process.
 *
 * <h2>Loading the native library</h2>
 * The static initializer attempts {@code System.loadLibrary("TrifectaDriverAndroid")} and
 * tolerates failure. Embedders that already have the driver inside a larger library - an
 * application that bundles the driver, or an ATAK plugin whose native code is loaded from an
 * absolute path by the host - should load their own library first and call
 * {@link #setNativeLibraryLoaded()} so this class does not attempt a second load. Native
 * methods resolve against whichever library exported them, so a single shared object
 * containing both the driver and this binding works without any change here.
 */
public final class TrifectaAPI
{
    /** Name passed to {@link System#loadLibrary} when no override has been supplied. */
    public static final String DEFAULT_LIBRARY_NAME = "TrifectaDriverAndroid";

    private static volatile boolean sNativeLibraryLoaded = false;

    static
    {
        try
        {
            System.loadLibrary(DEFAULT_LIBRARY_NAME);
            sNativeLibraryLoaded = true;
        }
        catch (UnsatisfiedLinkError e)
        {
            // Not fatal: the embedder may have loaded the driver as part of its own library.
            // Any native call will raise UnsatisfiedLinkError if that never happens.
        }
    }

    private TrifectaAPI() {}

    /**
     * Records that the native library has already been loaded by the caller.
     *
     * <p>Only needed when the driver is not published under {@link #DEFAULT_LIBRARY_NAME} on
     * the normal library search path. Callers that load the driver themselves - typically via
     * an absolute path, since some hosts do not honour {@code System.loadLibrary} - should call
     * this before touching any other method here.
     */
    public static void setNativeLibraryLoaded()
    {
        sNativeLibraryLoaded = true;
    }

    /** True once {@link System#loadLibrary} has succeeded or {@link #setNativeLibraryLoaded} was called. */
    public static boolean isNativeLibraryLoaded()
    {
        return sNativeLibraryLoaded;
    }

    // ========================================================================
    // Device allocation and lifecycle
    // ========================================================================

    /**
     * Allocates a device handle.
     *
     * <p>The C structure is large and the driver's own documentation advises against putting it
     * on the stack; the native side heap-allocates and zero-initialises it.
     *
     * @return the handle, or 0 if allocation failed.
     */
    public static native long fs_export_allocate_device();

    /** Releases a handle from {@link #fs_export_allocate_device}. Must not be called twice. */
    public static native void fs_export_free_device(long devicePtr);

    /**
     * Applies driver configuration. Start from
     * {@link #fs_get_driver_config_default()} rather than a zeroed instance.
     *
     * @return 0 on success.
     */
    public static native int fs_set_driver_parameters(long devicePtr, FSDriverConfig config);

    /** Returns the platform-appropriate {@code FS_DRIVER_CONFIG_DEFAULT}. */
    public static native FSDriverConfig fs_get_driver_config_default();

    /**
     * Brings the device up over the network.
     *
     * @param ipAddress dotted-quad address of the device.
     * @return 0 on success.
     */
    public static native int fs_initialize_networked(long devicePtr, String ipAddress);

    /**
     * Brings the device up over serial.
     *
     * @param serialContext {@code fs_serial_handle_t}, stored verbatim in
     *                      {@code device_params.serial_port}. On desktop this is the OS serial
     *                      handle. On Android the USB-CDC backend overwrites it with a slot
     *                      index of its own during initialisation, so the value passed here is
     *                      not used - pass 0.
     * @param mode          one of the {@link FSCommunicationMode} values.
     * @return 0 on success, -11 if the driver is already running, -12 if configuration failed.
     */
    public static native int fs_initialize_serial(long devicePtr, long serialContext, int mode);

    /** Stops the background task and releases transport resources. */
    public static native int fs_closedown(long devicePtr);

    /** Requests a device reboot. */
    public static native int fs_reboot_device(long devicePtr);

    // ========================================================================
    // Discovery
    // ========================================================================

    /**
     * Listens for device broadcasts on the network.
     *
     * <p>Backed by a process-wide UDP socket, so it must be called from a single thread and not
     * concurrently with itself.
     *
     * @param timeoutMicros how long to listen.
     * @return the number of devices found, or a negative status code.
     */
    public static native int fs_obtain_network_devices_list(byte[] ipAddrList, int timeoutMicros);

    /**
     * Enumerates attached serial devices.
     *
     * @param timeoutMicros how long to scan for.
     * @return the number of devices found, or a negative status code.
     */
    public static native int fs_obtain_serial_devices_list(byte[] devicePathList, int timeoutMicros);

    /**
     * Convenience wrapper around {@link #fs_obtain_network_devices_list}.
     *
     * @return the addresses heard, or an empty array if nothing was found or the scan failed.
     */
    public static String[] obtainNetworkDevicesList(int timeoutMicros)
    {
        byte[] buf = new byte[TrifectaDefs.FS_MAX_NUMBER_DEVICES * TrifectaDefs.FS_MAX_IP_ADDRESS_LENGTH];
        if (fs_obtain_network_devices_list(buf, timeoutMicros) <= 0)
            return new String[0];
        return decodeFixedRows(buf, TrifectaDefs.FS_MAX_IP_ADDRESS_LENGTH);
    }

    /**
     * Convenience wrapper around {@link #fs_obtain_serial_devices_list}.
     *
     * @return the device paths found, or an empty array if nothing was found or the scan failed.
     */
    public static String[] obtainSerialDevicesList(int timeoutMicros)
    {
        byte[] buf = new byte[TrifectaDefs.FS_MAX_NUMBER_DEVICES * TrifectaDefs.FS_MAX_DEVICE_PATH_LENGTH];
        if (fs_obtain_serial_devices_list(buf, timeoutMicros) <= 0)
            return new String[0];
        return decodeFixedRows(buf, TrifectaDefs.FS_MAX_DEVICE_PATH_LENGTH);
    }

    /**
     * Splits a flat buffer of fixed-width, NUL-terminated C strings.
     *
     * <p>The C API hands back {@code char rows[N][W]}; JNI cannot express that as anything other
     * than one flat array, so the driver fills it row by row and this undoes the packing.
     */
    private static String[] decodeFixedRows(byte[] buf, int rowWidth)
    {
        java.util.ArrayList<String> out = new java.util.ArrayList<String>();
        for (int row = 0; row * rowWidth < buf.length; row++)
        {
            int start = row * rowWidth;
            int end = start;
            while (end < buf.length && buf[end] != 0)
                end++;
            if (end > start)
                out.add(new String(buf, start, end - start, java.nio.charset.Charset.forName("US-ASCII")));
        }
        return out.toArray(new String[0]);
    }

    // ========================================================================
    // Stream control
    // ========================================================================

    /** Starts continuous streaming. @return 0 on success. */
    public static native int fs_start_stream(long devicePtr);

    /** Stops continuous streaming. @return 0 on success. */
    public static native int fs_stop_stream(long devicePtr);

    /** Requests a single packet. @return 0 on success. */
    public static native int fs_read_one_shot(long devicePtr);

    // ========================================================================
    // Data export
    // ========================================================================

    /**
     * Time of the most recent packet.
     *
     * @param timeOut single-element array receiving the 32-bit timestamp. RTOS ticks for the
     *                32-bit packet families; use {@link FSPacketUnion#getTime()} for the 64-bit
     *                UTC ones.
     */
    public static native int fs_get_last_timestamp(long devicePtr, int[] timeOut);

    /**
     * Copies the most recent packet.
     *
     * <p>Fills every member of the union mirror; call {@link FSPacketUnion#getLiveMember()} to
     * find out which one the device actually sent.
     *
     * @return 0 on success.
     */
    public static native int fs_get_raw_packet(long devicePtr, FSPacketUnion packetBuffer);

    /** Number of packets currently queued for this device. */
    public static native int fs_get_raw_packet_queue_size(long devicePtr);

    /**
     * Copies a queued packet without removing it.
     *
     * @param pos queue index in {@code [0, fs_get_raw_packet_queue_size())}.
     * @return 0 on success.
     */
    public static native int fs_get_raw_packet_from_queue(long devicePtr, FSPacketUnion packetBuffer, int pos);

    /**
     * Copies the oldest queued packet and removes it from the queue.
     *
     * @return 0 on success.
     */
    public static native int fs_pop_raw_packet_from_queue(long devicePtr, FSPacketUnion packetBuffer);

    /**
     * Orientation as a quaternion.
     *
     * @return 0 on success.
     */
    public static native int fs_get_orientation(long devicePtr, FSQuaternion orientationBuffer);

    /**
     * Orientation as Euler angles.
     *
     * @param degrees report the result in degrees rather than radians.
     * @return 0 on success.
     */
    public static native int fs_get_orientation_euler(long devicePtr, FSVector3 orientationBuffer, boolean degrees);

    /** Compensated acceleration in m/s^2. @return 0 on success. */
    public static native int fs_get_acceleration(long devicePtr, FSVector3 accelerationBuffer);

    /** Compensated angular velocity in deg/s. @return 0 on success. */
    public static native int fs_get_angular_velocity(long devicePtr, FSVector3 angularVelocityBuffer);

    /** Magnetic field. @return 0 on success. */
    public static native int fs_get_magnetic_field(long devicePtr, FSVector3 magBuffer);

    /** Velocity in the ENU frame, m/s. @return 0 on success. */
    public static native int fs_get_velocity(long devicePtr, FSVector3 velocityBuffer);

    /**
     * Movement state.
     *
     * @param stateOut single-element array receiving a {@link FSRunStatus} value.
     */
    public static native int fs_get_movement_state(long devicePtr, int[] stateOut);

    /**
     * Geodetic position: latitude deg, longitude deg, height m.
     *
     * <p>Note the double precision. Position quantised to float loses about a metre per 1e-5
     * degrees, which is why this returns {@link FSVector3D} and not {@link FSVector3}.
     *
     * @return 0 on success, or a negative code when the device has no position solution.
     */
    public static native int fs_get_position(long devicePtr, FSVector3D positionBuffer);

    /**
     * Device diagnostic byte, decoded with {@link FSDeviceDiagnosticFlags}.
     *
     * @param flagsOut single-element array receiving the raw flag byte.
     */
    public static native int fs_get_device_diagnostics(long devicePtr, int[] flagsOut);

    // ========================================================================
    // Packet helpers
    //
    // These operate on a packet already in hand rather than on live device state, so they work
    // for replayed or queued packets too.
    // ========================================================================

    /** Euler angles from a packet. @return 0 on success. */
    public static native int fs_euler_angles_from_packet(FSPacketUnion packet, FSVector3 eulerAnglesOut);

    /** Latitude, longitude and height from a packet. @return 0 on success, negative if the layout carries no position. */
    public static native int fs_lat_long_from_packet(FSPacketUnion packet, FSVector3D latLongHeight);

    /** Compensated angular velocity from a packet. @return 0 on success. */
    public static native int fs_angular_velocity_from_packet(FSPacketUnion packet, FSVector3 angularVelocity);

    /** Raw (uncalibrated) angular velocity from a packet. @return 0 on success. */
    public static native int fs_angular_velocity_raw_from_packet(FSPacketUnion packet, FSVector3 angularVelocity);

    /** Compensated acceleration from a packet. @return 0 on success. */
    public static native int fs_acceleration_from_packet(FSPacketUnion packet, FSVector3 acceleration);

    /** Raw (uncalibrated) acceleration from a packet. @return 0 on success. */
    public static native int fs_acceleration_raw_from_packet(FSPacketUnion packet, FSVector3 acceleration);

    /** Magnetic field from a packet. @return 0 on success. */
    public static native int fs_magnetic_field_from_packet(FSPacketUnion packet, FSVector3 magValues);

    /** Barometric pressure in mbar from a packet. @return 0 on success. */
    public static native int fs_barometric_pressure_from_packet(FSPacketUnion packet, float[] pressureOut);

    /** Velocity in the ENU frame from a packet. @return 0 on success, negative if the layout carries no velocity. */
    public static native int fs_velocity_from_packet(FSPacketUnion packet, FSVector3 velocity);

    /** Heading in degrees from a packet. @return 0 on success. */
    public static native int fs_heading_from_packet(FSPacketUnion packet, float[] headingDegOut);

    /** Diagnostic byte from a packet. @return 0 on success. */
    public static native int fs_gnss_status_from_packet(FSPacketUnion packet, int[] diagnosticFlagsOut);

    /** Euler angles from a quaternion. @return 0 on success. */
    public static native int fs_eulers_from_quaternion(FSVector3 eulerAngles, FSQuaternion quaternion);

    // ========================================================================
    // Device configuration
    // ========================================================================

    /** Sets the user-visible device name, truncated to 31 characters. @return 0 on success. */
    public static native int fs_set_device_name(long devicePtr, String name);

    /**
     * Selects which interfaces the device may use.
     *
     * @param modes bitmask of {@link FSCommunicationMode} values.
     * @return 0 on success.
     */
    public static native int fs_set_communication_mode(long devicePtr, int modes);

    /**
     * Sets Wi-Fi credentials.
     *
     * @param accessPoint true to configure access-point mode, false for station mode.
     * @return 0 on success.
     */
    public static native int fs_set_network_parameters(long devicePtr, String ssid, String pw, boolean accessPoint);

    /** Sets the UDP port the device streams to. @return 0 on success. */
    public static native int fs_set_network_udp_port(long devicePtr, int port);

    /** Sets the UART baud rate. @return 0 on success. */
    public static native int fs_set_serial_uart_baudrate(long devicePtr, int baudrate);

    /**
     * Sets the baseline between the two GNSS antennas, in the IMU coordinate frame.
     *
     * @return 0 on success.
     */
    public static native int fs_set_gnss_baseline(long devicePtr, FSVector3 baseline);

    /**
     * Sets the lever arm from the GNSS reference point to the IMU origin, in metres.
     *
     * @return 0 on success.
     */
    public static native int fs_set_gnss_lever_arm(long devicePtr, FSVector3 leverArm);

    /** Sets the AHRS yaw reference. @param headingDeg heading in degrees. @return 0 on success. */
    public static native int fs_set_ahrs_heading(long devicePtr, float headingDeg);

    /**
     * Seeds the INS position filter.
     *
     * <p>Takes doubles, like {@link #fs_get_position}: a float would discard roughly a metre of
     * the accuracy the filter is trying to converge on.
     *
     * @return 0 on success.
     */
    public static native int fs_set_ins_position(long devicePtr, FSVector3D position);

    /**
     * Sets the device real-time clock.
     *
     * @param timezoneHours offset from UTC in hours, -14..+14.
     * @return 0 on success.
     */
    public static native int fs_set_date_time(long devicePtr, int day, int month, int year, int hour,
                                              int minute, int second, int millisecond, int timezoneHours);

    /**
     * Fills in the driver's view of the link.
     *
     * @return 0 on success.
     */
    public static native int fs_get_device_operating_state(long devicePtr, FSDeviceParams deviceParamsInfo);

    /**
     * Fills in the device identity (model, serial, firmware).
     *
     * @return 0 on success.
     */
    public static native int fs_get_device_descriptors(long devicePtr, FSDeviceDescriptor desc);

    // ========================================================================
    // Packet unpacking
    //
    // Cheaper than fs_get_raw_packet when the packet family is already known, because only one
    // member of the union mirror is filled instead of all six.
    // ========================================================================

    /** Unpacks the last packet as {@link FSPacketUnion.Regular}. @return 0 on success. */
    public static native int unpack_regular_packet(long devicePtr, FSPacketUnion.Regular out);

    /** Unpacks the last packet as {@link FSPacketUnion.Composite}. @return 0 on success. */
    public static native int unpack_composite_packet(long devicePtr, FSPacketUnion.Composite out);

    /** Unpacks the last packet as {@link FSPacketUnion.Composite2}. @return 0 on success. */
    public static native int unpack_composite2_packet(long devicePtr, FSPacketUnion.Composite2 out);

    /** Unpacks the last packet as {@link FSPacketUnion.Composite64}. @return 0 on success. */
    public static native int unpack_composite64_packet(long devicePtr, FSPacketUnion.Composite64 out);

    /** Unpacks the last packet as {@link FSPacketUnion.Regular64}. @return 0 on success. */
    public static native int unpack_regular64_packet(long devicePtr, FSPacketUnion.Regular64 out);

    /** Unpacks the last packet as {@link FSPacketUnion.Composite64_2}. @return 0 on success. */
    public static native int unpack_composite64_2_packet(long devicePtr, FSPacketUnion.Composite64_2 out);

    // ========================================================================
    // Debug utilities
    // ========================================================================

    /** Enables driver logging to the platform log. @return 0 on success. */
    public static native int fs_enable_logging(boolean doEnable);

    /** Enables driver logging to a file. @return 0 on success. */
    public static native int fs_enable_logging_at_path(String path, boolean doEnable);

    /** Restores factory configuration on the device. @return 0 on success. */
    public static native int fs_factory_reset(long devicePtr);

    // ========================================================================
    // Status codes
    // ========================================================================

    /**
     * Renders a driver status code.
     *
     * <p>The driver has no published error enum, so this only names the codes it actually
     * documents; everything else is reported as a bare number rather than guessed at.
     */
    public static String describeStatus(int status)
    {
        switch (status)
        {
            case 0:
                return "OK";
            case -1:
                return "Failure (invalid argument, unsupported request, or no data)";
            case -11:
                return "Driver already running with an active device";
            case -12:
                return "Failed to apply driver configuration";
            default:
                return "Driver error " + status;
        }
    }
}