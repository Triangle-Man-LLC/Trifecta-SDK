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

/** Compile-time constants mirrored from the C driver headers. */
public final class TrifectaDefs
{
    private TrifectaDefs() {}

    public static final float PI = 3.14159265358979323846f;
    public static final float DEGREES_TO_RADIANS = (float) (Math.PI / 180.0);
    public static final float RADIANS_TO_DEGREES = (float) (180.0 / Math.PI);

    /** Maximum number of devices tracked by a single discovery scan. */
    public static final int FS_MAX_NUMBER_DEVICES = 16;
    /** Maximum queued packets per device. */
    public static final int FS_MAX_PACKET_QUEUE_LENGTH = 16;
    /** Largest packet the driver will accept, in bytes. */
    public static final int FS_MAX_PACKET_LENGTH = 256;
    /** Length of the incoming byte buffer. */
    public static final int FS_MAX_DATA_LENGTH = 512;
    /**
     * Size of {@code fs_packet_union_t} in bytes, matching the driver's
     * {@code FS_STATIC_ASSERT(sizeof(fs_packet_union_t) == 185)}.
     */
    public static final int FS_PACKET_UNION_LENGTH = 185;
    /** Largest command payload. */
    public static final int FS_MAX_CMD_LENGTH = 256;
    public static final int FS_MAX_CMD_QUEUE_LENGTH = 16;
    /** Storage for a serial device path, including the terminating NUL. */
    public static final int FS_MAX_DEVICE_PATH_LENGTH = 256;
    /** Storage for an IP address string, including the terminating NUL. */
    public static final int FS_MAX_IP_ADDRESS_LENGTH = 64;

    /** Default Trifecta UDP port. */
    public static final int FS_TRIFECTA_PORT = 8888;
    /** UDP port used by the device identification broadcast. */
    public static final int FS_TRIFECTA_DEVICE_IDENTIFY_PORT = 6868;
    /** Default UART baud rate. */
    public static final int FS_TRIFECTA_SERIAL_BAUDRATE = 2000000;
}