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

/** Mirrors {@code fs_run_status_t}. */
public enum FSRunStatus
{
    FS_RUN_STATUS_ERROR(-1),
    FS_RUN_STATUS_IDLE(0),
    FS_RUN_STATUS_RUNNING(1);

    public final int value;

    FSRunStatus(int value)
    {
        this.value = value;
    }

    public static FSRunStatus fromInt(int v)
    {
        for (FSRunStatus s : values())
        {
            if (s.value == v)
                return s;
        }
        return FS_RUN_STATUS_ERROR;
    }
}