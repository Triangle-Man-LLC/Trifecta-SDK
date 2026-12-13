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
 * Owns one Trifecta device and closes it deterministically.
 *
 * <p>A wrapper around the raw handle that {@link TrifectaAPI} passes across the boundary. Its
 * reason to exist is lifetime: {@code fs_device_info_t} is owned by the driver's background task
 * while the device is running, so freeing the handle out of order, or freeing it twice, is
 * undefined behaviour that usually takes the process with it. This class makes the handle
 * unobservable after {@link #close()} and makes {@code close()} idempotent.
 *
 * <p>Telemetry getters return {@code null} when the driver has no value for the caller - an
 * IMU-only device has no position, and a device without a GNSS fix has no position either. That
 * is distinct from an error, so check {@link TrifectaAPI#describeStatus(int)} on the raw calls
 * if you need to tell them apart.
 *
 * <p>Not thread-safe. Serialise access from the calling side; the driver serialises its own
 * internals.
 *
 * <pre>
 * try (TrifectaDevice device = new TrifectaDevice())
 * {
 *     if (device.connectNetwork("192.168.4.1") != 0) throw new IllegalStateException("connect");
 *     device.startStreaming();
 *     FSVector3D position = device.readPosition();
 * }
 * </pre>
 */
public final class TrifectaDevice implements AutoCloseable
{
    private long devicePtr;
    private boolean closed;

    /** Scratch buffers reused by the read methods, so a polling loop allocates nothing. */
    private final FSVector3D positionScratch = new FSVector3D();
    private final FSVector3 velocityScratch = new FSVector3();
    private final FSVector3 accelerationScratch = new FSVector3();
    private final FSVector3 angularVelocityScratch = new FSVector3();
    private final FSVector3 magneticFieldScratch = new FSVector3();
    private final FSVector3 attitudeScratch = new FSVector3();
    private final FSQuaternion quaternionScratch = new FSQuaternion();
    private final FSDeviceParams paramsScratch = new FSDeviceParams();
    private final FSDeviceDescriptor descriptorScratch = new FSDeviceDescriptor();
    private final FSPacketUnion packetScratch = new FSPacketUnion();
    private final int[] intScratch = new int[1];

    /** Allocates a device handle. */
    public TrifectaDevice()
    {
        this.devicePtr = TrifectaAPI.fs_export_allocate_device();
        if (this.devicePtr == 0)
            throw new IllegalStateException("fs_export_allocate_device returned no device");
    }

    /**
     * The underlying {@code fs_device_info_t *}, for the calls in {@link TrifectaAPI} that this
     * class does not wrap.
     *
     * @throws IllegalStateException if the device has been closed.
     */
    public long handle()
    {
        if (closed)
            throw new IllegalStateException("device is closed");
        return devicePtr;
    }

    /** False once {@link #close()} has run. */
    public boolean isOpen()
    {
        return !closed;
    }

    // ========================================================================
    // Setup
    // ========================================================================

    /**
     * Applies the platform's default driver configuration.
     *
     * @return 0 on success.
     */
    public int useDefaultDriverConfig()
    {
        return TrifectaAPI.fs_set_driver_parameters(handle(), TrifectaAPI.fs_get_driver_config_default());
    }

    /**
     * @see TrifectaAPI#fs_set_driver_parameters
     * @return 0 on success.
     */
    public int setDriverConfig(FSDriverConfig config)
    {
        return TrifectaAPI.fs_set_driver_parameters(handle(), config);
    }

    /**
     * Brings the device up over the network.
     *
     * @return 0 on success.
     */
    public int connectNetwork(String ipAddress)
    {
        return TrifectaAPI.fs_initialize_networked(handle(), ipAddress);
    }

    /**
     * Brings the device up over USB-CDC.
     *
     * <p>Requires a {@link SerialBridge} to have been attached to this device first; without one
     * the driver has no way to write to the device.
     *
     * @return 0 on success.
     */
    public int connectUsb()
    {
        return TrifectaAPI.fs_initialize_serial(handle(), 0, FSCommunicationMode.FS_COMMUNICATION_MODE_USB_CDC.value);
    }

    /**
     * Brings the device up over a serial transport.
     *
     * @param mode one of the {@link FSCommunicationMode} values.
     * @return 0 on success.
     */
    public int connectSerial(int mode)
    {
        return TrifectaAPI.fs_initialize_serial(handle(), 0, mode);
    }

    /** @return 0 on success. */
    public int startStreaming()
    {
        return TrifectaAPI.fs_start_stream(handle());
    }

    /** @return 0 on success. */
    public int stopStreaming()
    {
        return TrifectaAPI.fs_stop_stream(handle());
    }

    /** @return 0 on success. */
    public int readOneShot()
    {
        return TrifectaAPI.fs_read_one_shot(handle());
    }

    // ========================================================================
    // Identity and link state
    // ========================================================================

    /**
     * Device identity: model, serial number, firmware.
     *
     * <p>The returned object is reused between calls; copy it if you need to keep it.
     */
    public FSDeviceDescriptor descriptor()
    {
        if (TrifectaAPI.fs_get_device_descriptors(handle(), descriptorScratch) != 0)
            return null;
        return descriptorScratch;
    }

    /**
     * The driver's view of the link: mode, status, address, baud rate, time since last packet.
     *
     * <p>The returned object is reused between calls; copy it if you need to keep it.
     */
    public FSDeviceParams params()
    {
        if (TrifectaAPI.fs_get_device_operating_state(handle(), paramsScratch) != 0)
            return null;
        return paramsScratch;
    }

    /**
     * Diagnostic byte, to be decoded with {@link FSDeviceDiagnosticFlags}.
     *
     * @return the flags, or -1 if unavailable.
     */
    public int diagnosticFlags()
    {
        if (TrifectaAPI.fs_get_device_diagnostics(handle(), intScratch) != 0)
            return -1;
        return intScratch[0] & 0xFF;
    }

    // ========================================================================
    // Telemetry
    // ========================================================================

    /**
     * Latitude, longitude and height.
     *
     * <p>The returned object is reused between calls; copy it if you need to keep it.
     *
     * @return null when the device has no position solution.
     */
    public FSVector3D readPosition()
    {
        if (TrifectaAPI.fs_get_position(handle(), positionScratch) != 0)
            return null;
        return positionScratch;
    }

    /**
     * Velocity in the ENU frame, m/s.
     *
     * @return null when the device has no velocity solution.
     */
    public FSVector3 readVelocity()
    {
        if (TrifectaAPI.fs_get_velocity(handle(), velocityScratch) != 0)
            return null;
        return velocityScratch;
    }

    /**
     * Compensated acceleration, m/s^2.
     *
     * @return null on failure.
     */
    public FSVector3 readAcceleration()
    {
        if (TrifectaAPI.fs_get_acceleration(handle(), accelerationScratch) != 0)
            return null;
        return accelerationScratch;
    }

    /**
     * Compensated angular velocity, deg/s.
     *
     * @return null on failure.
     */
    public FSVector3 readAngularVelocity()
    {
        if (TrifectaAPI.fs_get_angular_velocity(handle(), angularVelocityScratch) != 0)
            return null;
        return angularVelocityScratch;
    }

    /**
     * Magnetic field.
     *
     * @return null on failure.
     */
    public FSVector3 readMagneticField()
    {
        if (TrifectaAPI.fs_get_magnetic_field(handle(), magneticFieldScratch) != 0)
            return null;
        return magneticFieldScratch;
    }

    /**
     * Roll, pitch and yaw in degrees.
     *
     * @return null on failure.
     */
    public FSVector3 readAttitudeDegrees()
    {
        if (TrifectaAPI.fs_get_orientation_euler(handle(), attitudeScratch, true) != 0)
            return null;
        return attitudeScratch;
    }

    /**
     * Orientation as a quaternion.
     *
     * @return null on failure.
     */
    public FSQuaternion readQuaternion()
    {
        if (TrifectaAPI.fs_get_orientation(handle(), quaternionScratch) != 0)
            return null;
        return quaternionScratch;
    }

    /**
     * The most recent packet, decoded.
     *
     * <p>Call {@link FSPacketUnion#getLiveMember()} to find out which layout the device sent.
     * The returned object is reused between calls.
     *
     * @return null on failure.
     */
    public FSPacketUnion readPacket()
    {
        if (TrifectaAPI.fs_get_raw_packet(handle(), packetScratch) != 0)
            return null;
        return packetScratch;
    }

    /** Packets buffered and not yet consumed. */
    public int queuedPacketCount()
    {
        return TrifectaAPI.fs_get_raw_packet_queue_size(handle());
    }

    /**
     * Pops the oldest queued packet.
     *
     * @return null when the queue is empty or the read failed.
     */
    public FSPacketUnion popPacket()
    {
        if (TrifectaAPI.fs_pop_raw_packet_from_queue(handle(), packetScratch) != 0)
            return null;
        return packetScratch;
    }

    // ========================================================================
    // Teardown
    // ========================================================================

    /**
     * Stops the background task and releases the handle.
     *
     * <p>Idempotent. Safe to call after a failed connect.
     */
    @Override
    public void close()
    {
        if (closed)
            return;

        closed = true;

        if (devicePtr != 0)
        {
            TrifectaAPI.fs_closedown(devicePtr);
            TrifectaAPI.fs_export_free_device(devicePtr);
            devicePtr = 0;
        }
    }
}