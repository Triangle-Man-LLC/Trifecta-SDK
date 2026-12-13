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

/** Mirrors {@code fs_device_descriptor_t}. */
public final class FSDeviceDescriptor
{
    public FSDeviceId deviceId = FSDeviceId.FS_DEVICE_ID_UNKNOWN;

    public String deviceName = "";
    public String deviceFw = "";
    public String deviceDesc = "";
    public String deviceSn = "";
    public String deviceModel = "";

    @Override
    public String toString()
    {
        return deviceModel + " (" + deviceId + ") sn=" + deviceSn + " fw=" + deviceFw;
    }
}