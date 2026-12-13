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
 * Bit values of {@code fs_device_diagnostic_flags_t}.
 *
 * <p>Kept as int constants rather than an enum because the C type is a bitfield byte:
 * several of these are set simultaneously. Java {@code byte} is signed, so always widen
 * with {@code flags & 0xFF} before testing the top bit.
 */
public final class FSDeviceDiagnosticFlags
{
    /** Clock is synchronised with UTC by means of GNSS. */
    public static final int UTC_SYNCED = 0x01;
    /** GNSS solution available (at least single-point positioning). */
    public static final int GNSS_AVAILABLE = 0x02;
    /** IMU status OK. */
    public static final int IMU_AVAILABLE = 0x04;
    /** GNSS solution corrected by DGPS or SBAS. */
    public static final int GNSS_DGPS = 0x08;
    /** GNSS solution is RTK FLOAT. */
    public static final int GNSS_RTK_FLOAT = 0x10;
    /** GNSS solution is RTK FIX. */
    public static final int GNSS_RTK_FIX = 0x20;
    /** GNSS RTK moving-baseline solution acquired. */
    public static final int GNSS_RTK_MB = 0x40;
    /** GNSS RTK is fixed on an external base station (e.g. valid RTCM input received). */
    public static final int GNSS_RTK_EXT = 0x80;

    private FSDeviceDiagnosticFlags() {}

    public static boolean has(int flags, int mask)
    {
        return (flags & mask) != 0;
    }

    /**
     * Reports the GNSS solution quality carried by a diagnostic byte.
     *
     * @return one of {@link #GNSS_QUALITY_NONE}, {@link #GNSS_QUALITY_DGPS},
     *         {@link #GNSS_QUALITY_FLOAT}, {@link #GNSS_QUALITY_FIX},
     *         {@link #GNSS_QUALITY_MOVING_BASELINE}, {@link #GNSS_QUALITY_EXTERNAL_BASE}
     */
    public static int gnssQuality(int flags)
    {
        if ((flags & GNSS_RTK_EXT) != 0)
            return GNSS_QUALITY_EXTERNAL_BASE;
        if ((flags & GNSS_RTK_MB) != 0)
            return GNSS_QUALITY_MOVING_BASELINE;
        if ((flags & GNSS_RTK_FIX) != 0)
            return GNSS_QUALITY_FIX;
        if ((flags & GNSS_RTK_FLOAT) != 0)
            return GNSS_QUALITY_FLOAT;
        if ((flags & GNSS_DGPS) != 0)
            return GNSS_QUALITY_DGPS;
        if ((flags & GNSS_AVAILABLE) != 0)
            return GNSS_QUALITY_SPP;
        return GNSS_QUALITY_NONE;
    }

    public static final int GNSS_QUALITY_NONE = 0;
    public static final int GNSS_QUALITY_SPP = 1; // Standalone positioning, no augmentation
    public static final int GNSS_QUALITY_DGPS = 2;
    public static final int GNSS_QUALITY_FLOAT = 3;
    public static final int GNSS_QUALITY_FIX = 4;
    public static final int GNSS_QUALITY_MOVING_BASELINE = 5;
    public static final int GNSS_QUALITY_EXTERNAL_BASE = 6;

    public static String gnssQualityName(int quality)
    {
        switch (quality)
        {
            case GNSS_QUALITY_SPP:
                return "SPP";
            case GNSS_QUALITY_DGPS:
                return "DGPS/SBAS";
            case GNSS_QUALITY_FLOAT:
                return "RTK float";
            case GNSS_QUALITY_FIX:
                return "RTK fix";
            case GNSS_QUALITY_MOVING_BASELINE:
                return "RTK moving baseline";
            case GNSS_QUALITY_EXTERNAL_BASE:
                return "RTK external base";
            default:
                return "no GNSS";
        }
    }
}