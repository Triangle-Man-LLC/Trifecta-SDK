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
 * Bridge between the driver's Android USB-CDC backend and an application's USB serial code.
 *
 * <p>The driver cannot open a USB device by itself: on Android that needs the host application's
 * {@code UsbDeviceConnection}. This class is the seam. Subclass it, implement
 * {@link #writeBytes(byte[])}, and hand the instance to {@link #attach(long)} before bringing the
 * device up with {@link TrifectaAPI#fs_initialize_serial}. Inbound bytes go the other way, via
 * {@link #deliverReceivedBytes(byte[])}, from whatever thread is reading the USB endpoint.
 *
 * <p>The class name is not arbitrary. The native side exports
 * {@code Java_com_trifecta_SerialBridge_nativeRegister} and
 * {@code Java_com_trifecta_SerialBridge_nativeOnBytesReceived}, so JNI only binds them if this
 * class keeps this name and package.
 *
 * <p>Ordering matters:
 * <ol>
 *   <li>{@link #attach(long)} - reserves a slot and registers this object with the driver.</li>
 *   <li>{@link TrifectaAPI#fs_initialize_serial} - the backend assigns the slot index this
 *       bridge will be addressed by.</li>
 *   <li>{@link #deliverReceivedBytes(byte[])} - only once initialisation has succeeded. Bytes
 *       delivered before that have no slot to be queued against.</li>
 * </ol>
 *
 * <p>{@link #writeBytes(byte[])} is called from the driver's background thread, not the calling
 * thread, and must not block for long or call back into the driver.
 *
 * <p>A bridge is only usable while its device is initialised. Close the device with
 * {@link TrifectaAPI#fs_closedown} before discarding it; that is what releases the slot.
 */
public abstract class SerialBridge
{
    private long devicePtr;
    private boolean attached;

    /**
     * Reserves a driver slot for {@code devicePtr} and registers this object as its writer.
     *
     * <p>Called before initialisation; the driver re-reads the assignment during
     * {@link TrifectaAPI#fs_initialize_serial} and reuses the same slot.
     */
    public final void attach(long devicePtr)
    {
        this.devicePtr = devicePtr;
        nativeRegister(devicePtr, this);
        this.attached = true;
    }

    /**
     * True once {@link #attach(long)} has succeeded.
     *
     * <p>The driver slot this bridge holds is released when the device is closed down with
     * {@link TrifectaAPI#fs_closedown}, which tears down the serial backend. There is no
     * separate detach: tearing one down while the device is still running would leave the
     * driver writing to a null reference.
     */
    public final boolean isAttached()
    {
        return attached;
    }

    /**
     * Queues inbound bytes for the driver.
     *
     * <p>Safe to call from the USB read thread. The driver copies into its own ring buffer, so
     * the array may be reused immediately afterwards.
     *
     * @return true if the bytes were queued.
     */
    public final boolean deliverReceivedBytes(byte[] data)
    {
        if (!attached || data == null || data.length == 0)
            return false;
        nativeOnBytesReceived(devicePtr, data);
        return true;
    }

    /**
     * Sends bytes to the device. Implemented by the application.
     *
     * <p>Invoked on the driver's background thread.
     *
     * @return the number of bytes written, or a negative value on failure.
     */
    public abstract int writeBytes(byte[] data);

    private static native void nativeRegister(long devicePtr, Object bridge);

    private static native void nativeOnBytesReceived(long devicePtr, byte[] data);
}