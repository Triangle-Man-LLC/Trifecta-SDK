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
 * Mirrors {@code fs_packet_type_t}.
 *
 * <p>The type byte selects both the packet family and the timestamp width: values from
 * {@link #C64_PACKET_TYPE_IMU} upwards are the 64-bit UTC timestamp variants of the
 * families below them.
 */
public enum FSPacketType
{
    // Standard packet format (Trifecta-K0, K1, K2).
    C_PACKET_TYPE_IMU(0),
    C_PACKET_TYPE_AHRS(1),
    C_PACKET_TYPE_INS(2),
    C_PACKET_TYPE_RESERVED(3),

    // Simplified packet format, currently reserved.
    S_PACKET_TYPE_IMU(4),
    S_PACKET_TYPE_AHRS(5),
    S_PACKET_TYPE_INS(6),
    S_PACKET_TYPE_RESERVED(7),

    // Long packet format (Trifecta-M).
    C2_PACKET_TYPE_IMU(8),
    C2_PACKET_TYPE_AHRS(9),
    C2_PACKET_TYPE_INS(10),
    C2_PACKET_TYPE_RESERVED(11),

    // High-rate raw packets, suitable for high-rate control loops.
    HR_PACKET_TYPE_IMU(21),
    HR_PACKET_TYPE_RESERVED_1(22),
    HR_PACKET_TYPE_RESERVED_2(23),
    HR_PACKET_TYPE_RESERVED_3(24),

    // 32-bit timestamp variants with a 64-bit UTC timestamp.
    C64_PACKET_TYPE_IMU(100),
    C64_PACKET_TYPE_AHRS(101),
    C64_PACKET_TYPE_INS(102),
    C64_PACKET_TYPE_RESERVED(103),

    S64_PACKET_TYPE_IMU(104),
    S64_PACKET_TYPE_AHRS(105),
    S64_PACKET_TYPE_INS(106),
    S64_PACKET_TYPE_RESERVED(107),

    C642_PACKET_TYPE_IMU(108),
    C642_PACKET_TYPE_AHRS(109),
    C642_PACKET_TYPE_INS(110),
    C642_PACKET_TYPE_RESERVED(111),

    HR64_PACKET_TYPE_IMU(121),
    HR64_PACKET_TYPE_RESERVED_1(122),
    HR64_PACKET_TYPE_RESERVED_2(123),
    HR64_PACKET_TYPE_RESERVED_3(124);

    public final int value;

    FSPacketType(int value)
    {
        this.value = value;
    }

    public static FSPacketType fromInt(int v)
    {
        for (FSPacketType t : values())
        {
            if (t.value == v)
                return t;
        }
        return null;
    }

    /** True when this packet carries a 64-bit UTC timestamp rather than RTOS ticks. */
    public boolean isUtcTimestamped()
    {
        return value >= C64_PACKET_TYPE_IMU.value;
    }

    /** True when this packet carries a GNSS/INS solution (position and velocity). */
    public boolean isIns()
    {
        int base = isUtcTimestamped() ? value - 98 : value;
        return base == C_PACKET_TYPE_INS.value;
    }

    /** True when the packet carries orientation in addition to IMU data. */
    public boolean isAhrs()
    {
        int base = isUtcTimestamped() ? value - 98 : value;
        return base == C_PACKET_TYPE_AHRS.value;
    }
}