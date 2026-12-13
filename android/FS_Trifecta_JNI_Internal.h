/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/*
 * Internal interface between the two JNI translation units.
 *
 * FS_Trifecta_JNI_Packet_Unpack.c owns packet marshalling; FS_Trifecta_JNI_Bindings.c owns
 * everything else and borrows the packet fill for the calls that hand a whole union back to
 * Java. Nothing here is part of the driver's public API.
 */

#ifndef TRIFECTA_JNI_INTERNAL_H
#define TRIFECTA_JNI_INTERNAL_H

#include <jni.h>
#include "FS_Trifecta_Defs.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /// Fills every member of a Java com.trifecta.FSPacketUnion from a C union.
    ///
    /// The Java side decides which member is live via FSPacketUnion.getLiveMember(), which
    /// decodes the type byte shared by all six layouts.
    void fs_jni_fill_packet_union(JNIEnv *env, jobject unionObj, const fs_packet_union_t *src);

    /// Rebuilds a C union from a Java com.trifecta.FSPacketUnion using its raw byte buffer.
    ///
    /// @return JNI_TRUE on success. Fails when the mirror carries no usable buffer, which
    ///         means it was assembled by hand rather than received from the driver.
    jboolean fs_jni_reconstruct_union(JNIEnv *env, jobject unionObj, fs_packet_union_t *out);

#ifdef __cplusplus
}
#endif

#endif /* TRIFECTA_JNI_INTERNAL_H */