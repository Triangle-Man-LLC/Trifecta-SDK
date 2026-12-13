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

/** Mirrors {@code fs_device_id_t}. */
public enum FSDeviceId
{
    FS_DEVICE_ID_UNKNOWN(0),
    FS_DEVICE_ID_TK(1),  // Trifecta-K  (IMU, unspecified)
    FS_DEVICE_ID_TM(2),  // Trifecta-M  (GNSS/INS, unspecified)
    FS_DEVICE_ID_STV(3), // Super Trifecta (unspecified)
    FS_DEVICE_ID_TK0(10),
    FS_DEVICE_ID_TK1(11),
    FS_DEVICE_ID_TK2(12),
    FS_DEVICE_ID_TM0(20), // RTK GNSS/INS, single antenna
    FS_DEVICE_ID_TM1(21), // RTK GNSS/INS, dual antenna
    FS_DEVICE_ID_TM2(22), // RTK GNSS/INS, dual antenna
    FS_DEVICE_ID_STV1(31),
    FS_DEVICE_ID_STV2(32);

    public final int value;

    FSDeviceId(int value)
    {
        this.value = value;
    }

    public static FSDeviceId fromInt(int v)
    {
        for (FSDeviceId id : values())
        {
            if (id.value == v)
                return id;
        }
        return FS_DEVICE_ID_UNKNOWN;
    }

    /** True for the GNSS/INS family, which is the only one that carries position. */
    public boolean isGnssIns()
    {
        return this == FS_DEVICE_ID_TM || this == FS_DEVICE_ID_TM0 || this == FS_DEVICE_ID_TM1 ||
               this == FS_DEVICE_ID_TM2 || this == FS_DEVICE_ID_STV || this == FS_DEVICE_ID_STV1 ||
               this == FS_DEVICE_ID_STV2;
    }
}