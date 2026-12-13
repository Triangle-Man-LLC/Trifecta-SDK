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
 * Mirrors {@code fs_driver_config_t}.
 *
 * <p>Always start from {@link TrifectaAPI#fs_get_driver_config_default()}: the defaults are
 * chosen per platform by the C {@code FS_DRIVER_CONFIG_DEFAULT} macro, so they cannot be
 * reproduced reliably here. A zeroed instance means "no read timeout, priority 0, pinned to
 * core 0", which is not what the driver intends.
 */
public final class FSDriverConfig
{
    public boolean useSerialInterruptMode;
    public int serialDataReadyGpio;
    public int backgroundTaskPriority;
    public int backgroundTaskCoreAffinity;
    public int readTimeoutMicros;
    public int taskWaitMs;
    public int taskStackSizeBytes;

    public FSDriverConfig() {}

    @Override
    public String toString()
    {
        return "FSDriverConfig[interrupt=" + useSerialInterruptMode + ", gpio=" + serialDataReadyGpio +
               ", prio=" + backgroundTaskPriority + ", core=" + backgroundTaskCoreAffinity +
               ", timeoutUs=" + readTimeoutMicros + ", waitMs=" + taskWaitMs +
               ", stack=" + taskStackSizeBytes + "]";
    }
}