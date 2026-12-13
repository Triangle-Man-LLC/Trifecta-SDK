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
 * Mirrors {@code fs_device_params_t}, the driver's view of how it is talking to a device.
 *
 * <p>Filled in by {@link TrifectaAPI#fs_get_device_operating_state}. The string fields are
 * truncated at the C field width (32/39/64/128 characters) because the backing storage is
 * a fixed-size char array.
 */
public final class FSDeviceParams
{
    public FSCommunicationMode communicationMode = FSCommunicationMode.FS_COMMUNICATION_MODE_UNINITIALIZED;
    public FSRunStatus status = FSRunStatus.FS_RUN_STATUS_ERROR;

    public int allEnabledInterfaces;

    public String ipAddr = "";
    public String ssid = "";
    public String ssidAp = "";
    public String pwAp = "";

    public int tcpPort;
    public int udpPort;

    /** {@code fs_sock_t}, an {@code intptr_t}. Opaque outside the driver. */
    public long tcpSock;
    /** {@code fs_sock_t}, an {@code intptr_t}. Opaque outside the driver. */
    public long udpSock;

    /** Serial device path, e.g. {@code /dev/ttyACM0}. Unused on most embedded targets. */
    public String serialPath = "";
    /** {@code fs_serial_handle_t}, an {@code intptr_t}. Opaque outside the driver. */
    public long serialPort;

    public int baudrate;
    /** Milliseconds since the last communication from the device. */
    public int ping;
    /** Accurate timestamp of the most recent packet (serial interrupt mode only). */
    public long hpTimestamp;

    @Override
    public String toString()
    {
        return "FSDeviceParams[status=" + status + ", mode=" + communicationMode +
               ", ip=" + ipAddr + ", serial=" + serialPath + ", baud=" + baudrate +
               ", ping=" + ping + "]";
    }
}