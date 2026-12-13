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

/** Mirrors {@code fs_communication_mode_t}. */
public enum FSCommunicationMode
{
    /** Not initialised. Note the C value is -1, not 0. */
    FS_COMMUNICATION_MODE_UNINITIALIZED(-1),
    /** USB-CDC, always available on Android. */
    FS_COMMUNICATION_MODE_USB_CDC(0),
    FS_COMMUNICATION_MODE_UART(1),
    /** UDP streaming, station mode. */
    FS_COMMUNICATION_MODE_TCP_UDP(2),
    /** UDP streaming, access point mode. */
    FS_COMMUNICATION_MODE_TCP_UDP_AP(4),
    FS_COMMUNICATION_MODE_CAN(8),
    FS_COMMUNICATION_MODE_I2C(16),
    FS_COMMUNICATION_MODE_ESPN(32),
    FS_COMMUNICATION_MODE_SPI(64),
    FS_COMMUNICATION_MODE_BLE(128);

    public final int value;

    FSCommunicationMode(int value)
    {
        this.value = value;
    }

    public static FSCommunicationMode fromInt(int v)
    {
        for (FSCommunicationMode m : values())
        {
            if (m.value == v)
                return m;
        }
        return FS_COMMUNICATION_MODE_UNINITIALIZED;
    }
}