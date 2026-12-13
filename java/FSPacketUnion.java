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
 * Java mirror of {@code fs_packet_union_t}, the packet the driver receives from a device.
 *
 * <p>The C side is a union: exactly one of the six members is live at a time, selected by the
 * {@code type} field. Java has no union, so {@link FSPacketUnion} carries all six members and
 * {@link #getType()} reports which one the driver actually filled. The members that do not
 * belong to the live family are left at their defaults.
 *
 * <p>Field names deliberately match the C struct fields ({@code ax0}, {@code mag_x},
 * {@code rx}...) rather than Java conventions. This class is a wire-format mirror, not a
 * domain object; keeping the names identical to the C header is what makes the JNI
 * marshalling checkable by inspection.
 *
 * <p>Note on integer types: {@code uint8_t} maps to Java {@code byte} (signed), so widen with
 * {@code & 0xFF} when a value is an unsigned quantity such as {@code diagnostic_flag}.
 * {@code uint64_t} maps to {@code long}; microsecond UTC timestamps stay well inside the
 * positive range until the year 294247.
 */
public final class FSPacketUnion
{
    /** {@code fs_imu_composite_packet_t} - 145 bytes. Standard IMU + orientation (Trifecta-K). */
    public static final class Composite
    {
        public byte type;
        public int time; // RTOS ticks
        public float ax0, ay0, az0;
        public float gx0, gy0, gz0;
        public float ax1, ay1, az1;
        public float gx1, gy1, gz1;
        public float ax2, ay2, az2;
        public float gx2, gy2, gz2;
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z; // [mG]
        public float acc_x, acc_y, acc_z; // compensated, [m/s^2]
        public float omega_x0, omega_y0, omega_z0; // compensated, [deg/s]
        public short[] temperature = new short[3]; // scaled, see RESCALE_TEMP_C_TO_INT16
        public byte device_motion_status; // 1 = stationary, 2 = in motion, 0 = unknown
        public byte diagnostic_flag;      // fs_device_diagnostic_flags_t
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure; // [mbar]
    }

    /** {@code fs_imu_regular_packet_t} - 85 bytes. Orientation only, no raw IMU. */
    public static final class Regular
    {
        public byte type;
        public int time; // RTOS ticks (milliseconds)
        public float omega_x0, omega_y0, omega_z0; // [deg/s]
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z; // [mG]
        public float acc_x, acc_y, acc_z; // [m/s^2]
        public float reserved_0_1, reserved_0_2, reserved_0_3;
        public short[] temperature = new short[3];
        public byte device_motion_status;
        public byte diagnostic_flag;
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure; // [mbar]
    }

    /** {@code fs_imu_composite_packet_2_t} - 181 bytes. Adds ENU velocity and WGS84 position (Trifecta-M). */
    public static final class Composite2
    {
        public byte type;
        public int time; // RTOS ticks
        public float ax0, ay0, az0;
        public float gx0, gy0, gz0;
        public float ax1, ay1, az1;
        public float gx1, gy1, gz1;
        public float ax2, ay2, az2;
        public float gx2, gy2, gz2;
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z; // [mG]
        public float omega_x0, omega_y0, omega_z0; // [deg/s]
        public float acc_x, acc_y, acc_z; // [m/s^2]
        public float vx, vy, vz; // velocity, ENU frame [m/s]
        public double rx; // latitude [deg]
        public double ry; // longitude [deg]
        public double rz; // height [m]
        public short[] temperature = new short[3];
        public byte device_motion_status;
        public byte diagnostic_flag;
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure; // [mbar]
    }

    /** {@code fs_imu_composite_packet_64_t} - 149 bytes. Composite with 64-bit UTC time. */
    public static final class Composite64
    {
        public byte type;
        public long time; // 64-bit UTC
        public float ax0, ay0, az0;
        public float gx0, gy0, gz0;
        public float ax1, ay1, az1;
        public float gx1, gy1, gz1;
        public float ax2, ay2, az2;
        public float gx2, gy2, gz2;
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z;
        public float acc_x, acc_y, acc_z;
        public float omega_x0, omega_y0, omega_z0;
        public short[] temperature = new short[3];
        public byte device_motion_status;
        public byte diagnostic_flag;
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure;
    }

    /** {@code fs_imu_regular_packet_64_t} - 89 bytes. Regular with 64-bit UTC time. */
    public static final class Regular64
    {
        public byte type;
        public long time; // 64-bit UTC
        public float omega_x0, omega_y0, omega_z0;
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z;
        public float acc_x, acc_y, acc_z;
        public float reserved_0_1, reserved_0_2, reserved_0_3;
        public short[] temperature = new short[3];
        public byte device_motion_status;
        public byte diagnostic_flag;
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure;
    }

    /** {@code fs_imu_composite_packet_64_2_t} - 185 bytes. Trifecta-M with 64-bit UTC time. */
    public static final class Composite64_2
    {
        public byte type;
        public long time; // 64-bit UTC
        public float ax0, ay0, az0;
        public float gx0, gy0, gz0;
        public float ax1, ay1, az1;
        public float gx1, gy1, gz1;
        public float ax2, ay2, az2;
        public float gx2, gy2, gz2;
        public float q0, q1, q2, q3;
        public float mag_x, mag_y, mag_z;
        public float omega_x0, omega_y0, omega_z0;
        public float acc_x, acc_y, acc_z;
        public float vx, vy, vz; // velocity, ENU frame [m/s]
        public double rx; // latitude [deg]
        public double ry; // longitude [deg]
        public double rz; // height [m]
        public short[] temperature = new short[3];
        public byte device_motion_status;
        public byte diagnostic_flag;
        public byte[] reserved = new byte[3];
        public byte c;
        public float barometric_pressure;
    }

    /** The live member, decoded from {@code type}. */
    public enum LiveMember
    {
        NONE,
        COMPOSITE,
        REGULAR,
        COMPOSITE2,
        COMPOSITE64,
        REGULAR64,
        COMPOSITE64_2,
        UNKNOWN
    }

    public Composite composite = new Composite();
    public Regular regular = new Regular();
    public Composite2 composite2 = new Composite2();
    public Composite64 composite64 = new Composite64();
    public Regular64 regular64 = new Regular64();
    public Composite64_2 composite64_2 = new Composite64_2();

    /**
     * The 185 bytes of the C union exactly as the driver wrote them.
     *
     * <p>The six structured members above are for reading. This is for writing back: the C
     * helpers such as {@link TrifectaAPI#fs_euler_angles_from_packet} need a real
     * {@code fs_packet_union_t}, and the packed layouts cannot be rebuilt reliably from Java
     * field by field. Anything obtained from the driver carries a faithful copy here, so
     * passing it back is exact.
     *
     * <p>A mirror assembled by hand will have a zeroed buffer and will behave as if the device
     * had sent a zero-filled packet.
     */
    public final byte[] raw = new byte[TrifectaDefs.FS_PACKET_UNION_LENGTH];

    /** The raw {@code type} byte as received, widened to unsigned. */
    public int getRawType()
    {
        // Every family stores the same discriminant in the first byte of its layout, so any
        // member reports the same value. composite64_2 is the widest and always present.
        return composite64_2.type & 0xFF;
    }

    /**
     * Which member of the union the driver filled for the most recent packet.
     *
     * <p>The mapping mirrors the driver's own dispatch in {@code FS_Trifecta_Packet_Utils.c}:
     * C(0-3) to composite, S(4-7) to regular, C2(8-11) to composite2, and the 64-bit UTC
     * variants likewise. The high-rate families (21-24 and 121-124) are deliberately absent:
     * the driver does not decode them, so no member holds anything meaningful for those.
     */
    public LiveMember getLiveMember()
    {
        int t = getRawType();
        switch (t)
        {
            case 0: case 1: case 2: case 3:
                return LiveMember.COMPOSITE;
            case 4: case 5: case 6: case 7:
                return LiveMember.REGULAR;
            case 8: case 9: case 10: case 11:
                return LiveMember.COMPOSITE2;
            case 100: case 101: case 102: case 103:
                return LiveMember.COMPOSITE64;
            case 104: case 105: case 106: case 107:
                return LiveMember.REGULAR64;
            case 108: case 109: case 110: case 111:
                return LiveMember.COMPOSITE64_2;
            default:
                return LiveMember.UNKNOWN;
        }
    }

    /** Diagnostic byte of the live member, widened to unsigned. */
    public int getDiagnosticFlags()
    {
        switch (getLiveMember())
        {
            case COMPOSITE:
                return composite.diagnostic_flag & 0xFF;
            case REGULAR:
                return regular.diagnostic_flag & 0xFF;
            case COMPOSITE2:
                return composite2.diagnostic_flag & 0xFF;
            case COMPOSITE64:
                return composite64.diagnostic_flag & 0xFF;
            case REGULAR64:
                return regular64.diagnostic_flag & 0xFF;
            case COMPOSITE64_2:
                return composite64_2.diagnostic_flag & 0xFF;
            default:
                return 0;
        }
    }

    /** Packet time. RTOS ticks for the 32-bit families, UTC for the 64-bit ones. */
    public long getTime()
    {
        switch (getLiveMember())
        {
            case COMPOSITE:
                return composite.time & 0xFFFFFFFFL;
            case REGULAR:
                return regular.time & 0xFFFFFFFFL;
            case COMPOSITE2:
                return composite2.time & 0xFFFFFFFFL;
            case COMPOSITE64:
                return composite64.time;
            case REGULAR64:
                return regular64.time;
            case COMPOSITE64_2:
                return composite64_2.time;
            default:
                return 0;
        }
    }

    /** True when the live member carries a 64-bit UTC timestamp. */
    public boolean isUtcTimestamped()
    {
        FSPacketType t = FSPacketType.fromInt(getRawType());
        return t != null && t.isUtcTimestamped();
    }

    @Override
    public String toString()
    {
        return "FSPacketUnion[type=" + getRawType() + ", live=" + getLiveMember() +
               ", diag=0x" + Integer.toHexString(getDiagnosticFlags()) + "]";
    }
}