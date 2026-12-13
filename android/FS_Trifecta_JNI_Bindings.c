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
 * JNI binding for the Trifecta driver.
 *
 * Implements the native methods declared by com.trifecta.TrifectaAPI. Packet marshalling lives
 * in FS_Trifecta_JNI_Packet_Unpack.c; this file covers everything else.
 *
 * Conventions used throughout:
 *
 *   - A device handle crosses the boundary as a jlong carrying an fs_device_info_t*. It is
 *     never dereferenced before the NULL check, and never cached in Java-visible state.
 *   - Return codes are the driver's own and are passed through untranslated. The driver has no
 *     published error enum, so inventing a mapping here would be guesswork.
 *   - Out-parameters use single-element Java arrays, because JNI has no by-reference scalars.
 *   - Field IDs are cached per class on first use. The cached class is the one of the first
 *     object seen, which is safe because these are all final leaf classes.
 */

#include <jni.h>
#include <stdint.h>
#include <string.h>

#include "FS_Trifecta.h"
#include "FS_Trifecta_JNI_Internal.h"

/* ---------- helpers ---------- */

#define DEV(jDev) ((fs_device_info_t *)(intptr_t)(jDev))

#define CHECK_DEV(jDev)                    \
    fs_device_info_t *dev = DEV(jDev);     \
    if (!dev) return -1;

/* Cached field IDs for the small value types. */
static jboolean g_vec3_inited = JNI_FALSE;
static jfieldID g_vec3_x, g_vec3_y, g_vec3_z;

static jboolean g_vec3d_inited = JNI_FALSE;
static jfieldID g_vec3d_x, g_vec3d_y, g_vec3d_z;

static jboolean g_quat_inited = JNI_FALSE;
static jfieldID g_quat_w, g_quat_x, g_quat_y, g_quat_z;

static jboolean init_vec3_fields(JNIEnv *env, jclass cls)
{
    if (g_vec3_inited) return JNI_TRUE;
    g_vec3_x = (*env)->GetFieldID(env, cls, "x", "F");
    g_vec3_y = (*env)->GetFieldID(env, cls, "y", "F");
    g_vec3_z = (*env)->GetFieldID(env, cls, "z", "F");
    if (!g_vec3_x || !g_vec3_y || !g_vec3_z) return JNI_FALSE;
    g_vec3_inited = JNI_TRUE;
    return JNI_TRUE;
}

static jboolean init_vec3d_fields(JNIEnv *env, jclass cls)
{
    if (g_vec3d_inited) return JNI_TRUE;
    g_vec3d_x = (*env)->GetFieldID(env, cls, "x", "D");
    g_vec3d_y = (*env)->GetFieldID(env, cls, "y", "D");
    g_vec3d_z = (*env)->GetFieldID(env, cls, "z", "D");
    if (!g_vec3d_x || !g_vec3d_y || !g_vec3d_z) return JNI_FALSE;
    g_vec3d_inited = JNI_TRUE;
    return JNI_TRUE;
}

static jboolean init_quat_fields(JNIEnv *env, jclass cls)
{
    if (g_quat_inited) return JNI_TRUE;
    g_quat_w = (*env)->GetFieldID(env, cls, "w", "F");
    g_quat_x = (*env)->GetFieldID(env, cls, "x", "F");
    g_quat_y = (*env)->GetFieldID(env, cls, "y", "F");
    g_quat_z = (*env)->GetFieldID(env, cls, "z", "F");
    if (!g_quat_w || !g_quat_x || !g_quat_y || !g_quat_z) return JNI_FALSE;
    g_quat_inited = JNI_TRUE;
    return JNI_TRUE;
}

static void set_vector3(JNIEnv *env, jobject obj, const fs_vector3_t *src)
{
    jclass cls = (*env)->GetObjectClass(env, obj);
    if (!cls || !init_vec3_fields(env, cls)) return;
    (*env)->SetFloatField(env, obj, g_vec3_x, src->x);
    (*env)->SetFloatField(env, obj, g_vec3_y, src->y);
    (*env)->SetFloatField(env, obj, g_vec3_z, src->z);
}

static void get_vector3(JNIEnv *env, jobject obj, fs_vector3_t *dst)
{
    jclass cls = (*env)->GetObjectClass(env, obj);
    if (!cls || !init_vec3_fields(env, cls)) return;
    dst->x = (*env)->GetFloatField(env, obj, g_vec3_x);
    dst->y = (*env)->GetFloatField(env, obj, g_vec3_y);
    dst->z = (*env)->GetFloatField(env, obj, g_vec3_z);
}

static void set_vector3d(JNIEnv *env, jobject obj, const fs_vector3_d_t *src)
{
    jclass cls = (*env)->GetObjectClass(env, obj);
    if (!cls || !init_vec3d_fields(env, cls)) return;
    (*env)->SetDoubleField(env, obj, g_vec3d_x, src->x);
    (*env)->SetDoubleField(env, obj, g_vec3d_y, src->y);
    (*env)->SetDoubleField(env, obj, g_vec3d_z, src->z);
}

static void get_vector3d(JNIEnv *env, jobject obj, fs_vector3_d_t *dst)
{
    jclass cls = (*env)->GetObjectClass(env, obj);
    if (!cls || !init_vec3d_fields(env, cls)) return;
    dst->x = (*env)->GetDoubleField(env, obj, g_vec3d_x);
    dst->y = (*env)->GetDoubleField(env, obj, g_vec3d_y);
    dst->z = (*env)->GetDoubleField(env, obj, g_vec3d_z);
}

static void set_quaternion(JNIEnv *env, jobject obj, const fs_quaternion_t *src)
{
    jclass cls = (*env)->GetObjectClass(env, obj);
    if (!cls || !init_quat_fields(env, cls)) return;
    (*env)->SetFloatField(env, obj, g_quat_w, src->w);
    (*env)->SetFloatField(env, obj, g_quat_x, src->x);
    (*env)->SetFloatField(env, obj, g_quat_y, src->y);
    (*env)->SetFloatField(env, obj, g_quat_z, src->z);
}

/* Copies a NUL-terminated C string into a Java field, tolerating a missing terminator. */
static void set_cstring_field(JNIEnv *env, jobject obj, jfieldID fid, const char *src, jsize capacity)
{
    jsize len = 0;
    while (len < capacity && src[len] != '\0')
        len++;
    jstring js = (*env)->NewStringUTF(env, src);
    if (js)
    {
        (*env)->SetObjectField(env, obj, fid, js);
        (*env)->DeleteLocalRef(env, js);
    }
}

/* Resolves an enum constant by name using Enum.valueOf, so the mapping survives reordering. */
static jobject enum_constant(JNIEnv *env, const char *className, const char *constantName)
{
    jclass cls = (*env)->FindClass(env, className);
    if (!cls) return NULL;

    jmethodID valueOf = (*env)->GetStaticMethodID(env, cls, "valueOf",
                                                  "(Ljava/lang/String;)L"
                                                  "java/lang/Enum;");
    if (!valueOf)
    {
        (*env)->DeleteLocalRef(env, cls);
        return NULL;
    }

    jstring name = (*env)->NewStringUTF(env, constantName);
    if (!name)
    {
        (*env)->DeleteLocalRef(env, cls);
        return NULL;
    }

    jobject result = (*env)->CallStaticObjectMethod(env, cls, valueOf, name);
    (*env)->DeleteLocalRef(env, name);
    (*env)->DeleteLocalRef(env, cls);
    return result;
}

/* Writes one element of a Java int/float array. */
static void set_out_int(JNIEnv *env, jintArray arr, jsize index, jint value)
{
    if (!arr) return;
    (*env)->SetIntArrayRegion(env, arr, index, 1, &value);
}

static void set_out_float(JNIEnv *env, jfloatArray arr, jsize index, jfloat value)
{
    if (!arr) return;
    (*env)->SetFloatArrayRegion(env, arr, index, 1, &value);
}

/* ---------- device allocation and lifecycle ---------- */

JNIEXPORT jlong JNICALL
Java_com_trifecta_TrifectaAPI_fs_1export_1allocate_1device(JNIEnv *env, jclass clazz)
{
    /* The driver documents fs_device_info_t as too large for a stack frame, and
     * fs_export_allocate_device() exists precisely so callers can heap-allocate it. The C
     * function does not zero the block, so do it here: a partially initialised device would be
     * read by the background task before any of it is written. */
    fs_device_info_t *device = fs_export_allocate_device();
    if (!device)
        return 0;

    memset(device, 0, sizeof(*device));
    return (jlong)(intptr_t)device;
}

JNIEXPORT void JNICALL
Java_com_trifecta_TrifectaAPI_fs_1export_1free_1device(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    fs_device_info_t *dev = DEV(devicePtr);
    if (!dev) return;
    fs_export_free_device(dev);
}

/* Cached field IDs of com.trifecta.FSDriverConfig. */
static jboolean g_cfg_inited = JNI_FALSE;
static jfieldID g_cfg_interrupt, g_cfg_gpio, g_cfg_prio, g_cfg_core, g_cfg_timeout, g_cfg_wait, g_cfg_stack;

static jboolean init_config_fields(JNIEnv *env, jclass cls)
{
    if (g_cfg_inited) return JNI_TRUE;
    g_cfg_interrupt = (*env)->GetFieldID(env, cls, "useSerialInterruptMode", "Z");
    g_cfg_gpio = (*env)->GetFieldID(env, cls, "serialDataReadyGpio", "I");
    g_cfg_prio = (*env)->GetFieldID(env, cls, "backgroundTaskPriority", "I");
    g_cfg_core = (*env)->GetFieldID(env, cls, "backgroundTaskCoreAffinity", "I");
    g_cfg_timeout = (*env)->GetFieldID(env, cls, "readTimeoutMicros", "I");
    g_cfg_wait = (*env)->GetFieldID(env, cls, "taskWaitMs", "I");
    g_cfg_stack = (*env)->GetFieldID(env, cls, "taskStackSizeBytes", "I");
    if (!g_cfg_interrupt || !g_cfg_gpio || !g_cfg_prio || !g_cfg_core ||
        !g_cfg_timeout || !g_cfg_wait || !g_cfg_stack)
        return JNI_FALSE;
    g_cfg_inited = JNI_TRUE;
    return JNI_TRUE;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1driver_1parameters(JNIEnv *env, jclass clazz,
                                                          jlong devicePtr, jobject config)
{
    CHECK_DEV(devicePtr)

    if (!config) return -1;

    jclass cls = (*env)->GetObjectClass(env, config);
    if (!cls || !init_config_fields(env, cls)) return -1;

    fs_driver_config_t cfg;
    cfg.use_serial_interrupt_mode = (*env)->GetBooleanField(env, config, g_cfg_interrupt) ? true : false;
    cfg.serial_data_ready_gpio = (*env)->GetIntField(env, config, g_cfg_gpio);
    cfg.background_task_priority = (*env)->GetIntField(env, config, g_cfg_prio);
    cfg.background_task_core_affinity = (*env)->GetIntField(env, config, g_cfg_core);
    cfg.read_timeout_micros = (*env)->GetIntField(env, config, g_cfg_timeout);
    cfg.task_wait_ms = (*env)->GetIntField(env, config, g_cfg_wait);
    cfg.task_stack_size_bytes = (*env)->GetIntField(env, config, g_cfg_stack);

    return fs_set_driver_parameters(dev, &cfg);
}

JNIEXPORT jobject JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1driver_1config_1default(JNIEnv *env, jclass clazz)
{
    /* Hand the platform's own defaults back rather than reproducing FS_DRIVER_CONFIG_DEFAULT
     * in Java: the macro differs per platform, and a Java-side copy would silently drift. */
    jclass cls = (*env)->FindClass(env, "com/trifecta/FSDriverConfig");
    if (!cls) return NULL;

    jobject out = (*env)->NewObject(env, cls, (*env)->GetMethodID(env, cls, "<init>", "()V"));
    if (!out) return NULL;

    if (!init_config_fields(env, cls))
    {
        (*env)->DeleteLocalRef(env, out);
        return NULL;
    }

    fs_driver_config_t cfg = FS_DRIVER_CONFIG_DEFAULT;
    (*env)->SetBooleanField(env, out, g_cfg_interrupt, cfg.use_serial_interrupt_mode ? JNI_TRUE : JNI_FALSE);
    (*env)->SetIntField(env, out, g_cfg_gpio, cfg.serial_data_ready_gpio);
    (*env)->SetIntField(env, out, g_cfg_prio, cfg.background_task_priority);
    (*env)->SetIntField(env, out, g_cfg_core, cfg.background_task_core_affinity);
    (*env)->SetIntField(env, out, g_cfg_timeout, cfg.read_timeout_micros);
    (*env)->SetIntField(env, out, g_cfg_wait, cfg.task_wait_ms);
    (*env)->SetIntField(env, out, g_cfg_stack, cfg.task_stack_size_bytes);

    return out;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1initialize_1networked(JNIEnv *env, jclass clazz,
                                                        jlong devicePtr, jstring ipAddress)
{
    CHECK_DEV(devicePtr)

    if (!ipAddress) return -1;
    const char *ip = (*env)->GetStringUTFChars(env, ipAddress, NULL);
    if (!ip) return -1;

    jint rc = fs_initialize_networked(dev, ip);

    (*env)->ReleaseStringUTFChars(env, ipAddress, ip);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1initialize_1serial(JNIEnv *env, jclass clazz,
                                                     jlong devicePtr, jlong serialContext, jint mode)
{
    CHECK_DEV(devicePtr)
    return fs_initialize_serial(dev, (fs_serial_handle_t)(intptr_t)serialContext,
                                (fs_communication_mode_t)mode);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1closedown(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_closedown(dev);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1reboot_1device(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_reboot_device(dev);
}

/* ---------- discovery ---------- */

/*
 * The C API hands back char rows[N][W]: a flat block of NUL-terminated, fixed-width strings.
 * JNI can only express that as one byte array, so the driver fills it row by row and the Java
 * wrapper splits it. Rows are zeroed first so a short scan leaves the tail empty rather than
 * stale data from an earlier scan.
 */
JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1obtain_1network_1devices_1list(JNIEnv *env, jclass clazz,
                                                                 jbyteArray ipAddrList, jint timeoutMicros)
{
    if (!ipAddrList) return -1;

    jsize len = (*env)->GetArrayLength(env, ipAddrList);
    if (len < (jsize)(FS_MAX_NUMBER_DEVICES * FS_MAX_IP_ADDRESS_LENGTH))
        return -1;

    jbyte *buf = (*env)->GetByteArrayElements(env, ipAddrList, NULL);
    if (!buf) return -1;

    memset(buf, 0, (size_t)len);

    ssize_t found = fs_obtain_network_devices_list((char(*)[FS_MAX_IP_ADDRESS_LENGTH])buf,
                                                   (int)timeoutMicros);

    (*env)->ReleaseByteArrayElements(env, ipAddrList, buf, JNI_ABORT);
    return (jint)found;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1obtain_1serial_1devices_1list(JNIEnv *env, jclass clazz,
                                                                jbyteArray devicePathList,
                                                                jint timeoutMicros)
{
    if (!devicePathList) return -1;

    jsize len = (*env)->GetArrayLength(env, devicePathList);
    if (len < (jsize)(FS_MAX_NUMBER_DEVICES * FS_MAX_DEVICE_PATH_LENGTH))
        return -1;

    jbyte *buf = (*env)->GetByteArrayElements(env, devicePathList, NULL);
    if (!buf) return -1;

    memset(buf, 0, (size_t)len);

    ssize_t found = fs_obtain_serial_devices_list((char(*)[FS_MAX_DEVICE_PATH_LENGTH])buf,
                                                  (int)timeoutMicros);

    (*env)->ReleaseByteArrayElements(env, devicePathList, buf, JNI_ABORT);
    return (jint)found;
}

/* ---------- stream control ---------- */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1start_1stream(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_start_stream(dev);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1stop_1stream(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_stop_stream(dev);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1read_1one_1shot(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_read_one_shot(dev);
}

/* ---------- data export ---------- */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1last_1timestamp(JNIEnv *env, jclass clazz,
                                                       jlong devicePtr, jintArray timeOut)
{
    CHECK_DEV(devicePtr)

    uint32_t time = 0;
    jint rc = fs_get_last_timestamp(dev, &time);
    if (rc == 0)
        set_out_int(env, timeOut, 0, (jint)time);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1raw_1packet_1queue_1size(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_get_raw_packet_queue_size(dev);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1orientation(JNIEnv *env, jclass clazz,
                                                   jlong devicePtr, jobject orientationBuffer)
{
    CHECK_DEV(devicePtr)

    if (!orientationBuffer) return -1;
    fs_quaternion_t q;
    jint rc = fs_get_orientation(dev, &q);
    if (rc == 0)
        set_quaternion(env, orientationBuffer, &q);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1orientation_1euler(JNIEnv *env, jclass clazz,
                                                          jlong devicePtr, jobject orientationBuffer,
                                                          jboolean degrees)
{
    CHECK_DEV(devicePtr)

    if (!orientationBuffer) return -1;
    fs_vector3_t euler;
    jint rc = fs_get_orientation_euler(dev, &euler, degrees ? true : false);
    if (rc == 0)
        set_vector3(env, orientationBuffer, &euler);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1acceleration(JNIEnv *env, jclass clazz,
                                                    jlong devicePtr, jobject accelerationBuffer)
{
    CHECK_DEV(devicePtr)

    if (!accelerationBuffer) return -1;
    fs_vector3_t acc;
    jint rc = fs_get_acceleration(dev, &acc);
    if (rc == 0)
        set_vector3(env, accelerationBuffer, &acc);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1angular_1velocity(JNIEnv *env, jclass clazz,
                                                         jlong devicePtr, jobject angularVelocityBuffer)
{
    CHECK_DEV(devicePtr)

    if (!angularVelocityBuffer) return -1;
    fs_vector3_t gyro;
    jint rc = fs_get_angular_velocity(dev, &gyro);
    if (rc == 0)
        set_vector3(env, angularVelocityBuffer, &gyro);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1magnetic_1field(JNIEnv *env, jclass clazz,
                                                       jlong devicePtr, jobject magBuffer)
{
    CHECK_DEV(devicePtr)

    if (!magBuffer) return -1;
    fs_vector3_t mag;
    jint rc = fs_get_magnetic_field(dev, &mag);
    if (rc == 0)
        set_vector3(env, magBuffer, &mag);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1velocity(JNIEnv *env, jclass clazz,
                                                jlong devicePtr, jobject velocityBuffer)
{
    CHECK_DEV(devicePtr)

    if (!velocityBuffer) return -1;
    fs_vector3_t vel;
    jint rc = fs_get_velocity(dev, &vel);
    if (rc == 0)
        set_vector3(env, velocityBuffer, &vel);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1movement_1state(JNIEnv *env, jclass clazz,
                                                       jlong devicePtr, jintArray stateOut)
{
    CHECK_DEV(devicePtr)

    fs_run_status_t state = FS_RUN_STATUS_ERROR;
    jint rc = fs_get_movement_state(dev, &state);
    if (rc == 0)
        set_out_int(env, stateOut, 0, (jint)state);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1position(JNIEnv *env, jclass clazz,
                                                jlong devicePtr, jobject positionBuffer)
{
    CHECK_DEV(devicePtr)

    if (!positionBuffer) return -1;
    fs_vector3_d_t pos;
    jint rc = fs_get_position(dev, &pos);
    if (rc == 0)
        set_vector3d(env, positionBuffer, &pos);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1device_1diagnostics(JNIEnv *env, jclass clazz,
                                                           jlong devicePtr, jintArray flagsOut)
{
    CHECK_DEV(devicePtr)

    uint8_t flags = 0;
    jint rc = fs_get_device_diagnostics(dev, &flags);
    if (rc == 0)
        set_out_int(env, flagsOut, 0, (jint)flags);
    return rc;
}

/* ---------- packet helpers ---------- */

/*
 * These take a Java FSPacketUnion and hand it to a C helper that expects an
 * fs_packet_union_t. Reconstructing the C union field by field would be both slow and wrong:
 * the layouts are packed and the union is 185 bytes wide, so the only sound way to get a C
 * union back is to copy the bytes the device sent. Java cannot express that copy, so each
 * helper reads the live member it needs out of the Java mirror instead.
 */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1euler_1angles_1from_1packet(JNIEnv *env, jclass clazz,
                                                              jobject packet, jobject eulerAnglesOut)
{
    if (!packet || !eulerAnglesOut) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t euler;
    jint rc = fs_euler_angles_from_packet(&u, &euler);
    if (rc == 0)
        set_vector3(env, eulerAnglesOut, &euler);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1lat_1long_1from_1packet(JNIEnv *env, jclass clazz,
                                                          jobject packet, jobject latLongHeight)
{
    if (!packet || !latLongHeight) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_d_t pos;
    jint rc = fs_lat_long_from_packet(&u, &pos);
    if (rc == 0)
        set_vector3d(env, latLongHeight, &pos);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1angular_1velocity_1from_1packet(JNIEnv *env, jclass clazz,
                                                                  jobject packet, jobject angularVelocity)
{
    if (!packet || !angularVelocity) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t gyro;
    jint rc = fs_angular_velocity_from_packet(&u, &gyro);
    if (rc == 0)
        set_vector3(env, angularVelocity, &gyro);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1angular_1velocity_1raw_1from_1packet(JNIEnv *env, jclass clazz,
                                                                       jobject packet, jobject angularVelocity)
{
    if (!packet || !angularVelocity) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t gyro;
    jint rc = fs_angular_velocity_raw_from_packet(&u, &gyro);
    if (rc == 0)
        set_vector3(env, angularVelocity, &gyro);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1acceleration_1from_1packet(JNIEnv *env, jclass clazz,
                                                             jobject packet, jobject acceleration)
{
    if (!packet || !acceleration) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t acc;
    jint rc = fs_acceleration_from_packet(&u, &acc);
    if (rc == 0)
        set_vector3(env, acceleration, &acc);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1acceleration_1raw_1from_1packet(JNIEnv *env, jclass clazz,
                                                                  jobject packet, jobject acceleration)
{
    if (!packet || !acceleration) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t acc;
    jint rc = fs_acceleration_raw_from_packet(&u, &acc);
    if (rc == 0)
        set_vector3(env, acceleration, &acc);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1magnetic_1field_1from_1packet(JNIEnv *env, jclass clazz,
                                                                jobject packet, jobject magValues)
{
    if (!packet || !magValues) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t mag;
    jint rc = fs_magnetic_field_from_packet(&u, &mag);
    if (rc == 0)
        set_vector3(env, magValues, &mag);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1barometric_1pressure_1from_1packet(JNIEnv *env, jclass clazz,
                                                                     jobject packet, jfloatArray pressureOut)
{
    if (!packet) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    float pressure = 0.0f;
    jint rc = fs_barometric_pressure_from_packet(&u, &pressure);
    if (rc == 0)
        set_out_float(env, pressureOut, 0, pressure);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1velocity_1from_1packet(JNIEnv *env, jclass clazz,
                                                         jobject packet, jobject velocity)
{
    if (!packet || !velocity) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    fs_vector3_t vel;
    jint rc = fs_velocity_from_packet(&u, &vel);
    if (rc == 0)
        set_vector3(env, velocity, &vel);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1heading_1from_1packet(JNIEnv *env, jclass clazz,
                                                        jobject packet, jfloatArray headingDegOut)
{
    if (!packet) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    float heading = 0.0f;
    jint rc = fs_heading_from_packet(&u, &heading);
    if (rc == 0)
        set_out_float(env, headingDegOut, 0, heading);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1gnss_1status_1from_1packet(JNIEnv *env, jclass clazz,
                                                             jobject packet, jintArray diagnosticFlagsOut)
{
    if (!packet) return -1;

    fs_packet_union_t u;
    if (!fs_jni_reconstruct_union(env, packet, &u))
        return -1;

    uint8_t flags = 0;
    jint rc = fs_gnss_status_from_packet(&u, &flags);
    if (rc == 0)
        set_out_int(env, diagnosticFlagsOut, 0, (jint)flags);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1eulers_1from_1quaternion(JNIEnv *env, jclass clazz,
                                                           jobject eulerAngles, jobject quaternion)
{
    if (!eulerAngles || !quaternion) return -1;

    fs_vector3_t euler;
    fs_quaternion_t q;

    jclass cls = (*env)->GetObjectClass(env, quaternion);
    if (!cls || !init_quat_fields(env, cls)) return -1;
    q.w = (*env)->GetFloatField(env, quaternion, g_quat_w);
    q.x = (*env)->GetFloatField(env, quaternion, g_quat_x);
    q.y = (*env)->GetFloatField(env, quaternion, g_quat_y);
    q.z = (*env)->GetFloatField(env, quaternion, g_quat_z);

    jint rc = fs_eulers_from_quaternion(&euler, &q);
    if (rc == 0)
        set_vector3(env, eulerAngles, &euler);
    return rc;
}

/* ---------- device configuration ---------- */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1device_1name(JNIEnv *env, jclass clazz,
                                                    jlong devicePtr, jstring name)
{
    CHECK_DEV(devicePtr)

    if (!name) return -1;
    const char *utf = (*env)->GetStringUTFChars(env, name, NULL);
    if (!utf) return -1;

    /* The C parameter is const char name[32]; anything longer would run past the field. */
    char bounded[32];
    jsize len = (jsize)strlen(utf);
    if (len > 31) len = 31;
    memcpy(bounded, utf, (size_t)len);
    bounded[len] = '\0';

    jint rc = fs_set_device_name(dev, bounded);

    (*env)->ReleaseStringUTFChars(env, name, utf);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1communication_1mode(JNIEnv *env, jclass clazz,
                                                           jlong devicePtr, jint modes)
{
    CHECK_DEV(devicePtr)
    return fs_set_communication_mode(dev, (int)modes);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1network_1parameters(JNIEnv *env, jclass clazz,
                                                           jlong devicePtr, jstring ssid, jstring pw,
                                                           jboolean accessPoint)
{
    CHECK_DEV(devicePtr)

    if (!ssid || !pw) return -1;

    const char *ssidUtf = (*env)->GetStringUTFChars(env, ssid, NULL);
    if (!ssidUtf) return -1;
    const char *pwUtf = (*env)->GetStringUTFChars(env, pw, NULL);
    if (!pwUtf)
    {
        (*env)->ReleaseStringUTFChars(env, ssid, ssidUtf);
        return -1;
    }

    /* C parameters are const char ssid[32] and const char pw[64]. */
    char boundedSsid[32];
    char boundedPw[64];

    jsize ssidLen = (jsize)strlen(ssidUtf);
    if (ssidLen > 31) ssidLen = 31;
    memcpy(boundedSsid, ssidUtf, (size_t)ssidLen);
    boundedSsid[ssidLen] = '\0';

    jsize pwLen = (jsize)strlen(pwUtf);
    if (pwLen > 63) pwLen = 63;
    memcpy(boundedPw, pwUtf, (size_t)pwLen);
    boundedPw[pwLen] = '\0';

    jint rc = fs_set_network_parameters(dev, boundedSsid, boundedPw, accessPoint ? true : false);

    (*env)->ReleaseStringUTFChars(env, pw, pwUtf);
    (*env)->ReleaseStringUTFChars(env, ssid, ssidUtf);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1network_1udp_1port(JNIEnv *env, jclass clazz,
                                                          jlong devicePtr, jint port)
{
    CHECK_DEV(devicePtr)
    return fs_set_network_udp_port(dev, (int)port);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1serial_1uart_1baudrate(JNIEnv *env, jclass clazz,
                                                              jlong devicePtr, jint baudrate)
{
    CHECK_DEV(devicePtr)
    return fs_set_serial_uart_baudrate(dev, (int)baudrate);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1gnss_1baseline(JNIEnv *env, jclass clazz,
                                                      jlong devicePtr, jobject baseline)
{
    CHECK_DEV(devicePtr)

    if (!baseline) return -1;
    fs_vector3_t v;
    get_vector3(env, baseline, &v);
    return fs_set_gnss_baseline(dev, v);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1gnss_1lever_1arm(JNIEnv *env, jclass clazz,
                                                        jlong devicePtr, jobject leverArm)
{
    CHECK_DEV(devicePtr)

    if (!leverArm) return -1;
    fs_vector3_t v;
    get_vector3(env, leverArm, &v);
    return fs_set_gnss_lever_arm(dev, v);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1ahrs_1heading(JNIEnv *env, jclass clazz,
                                                     jlong devicePtr, jfloat headingDeg)
{
    CHECK_DEV(devicePtr)
    return fs_set_ahrs_heading(dev, headingDeg);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1ins_1position(JNIEnv *env, jclass clazz,
                                                     jlong devicePtr, jobject position)
{
    CHECK_DEV(devicePtr)

    if (!position) return -1;
    fs_vector3_d_t pos;
    get_vector3d(env, position, &pos);
    return fs_set_ins_position(dev, &pos);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1set_1date_1time(JNIEnv *env, jclass clazz, jlong devicePtr,
                                                  jint day, jint month, jint year, jint hour,
                                                  jint minute, jint second, jint millisecond,
                                                  jint timezoneHours)
{
    CHECK_DEV(devicePtr)
    return fs_set_date_time(dev, (int)day, (int)month, (int)year, (int)hour, (int)minute,
                            (int)second, (int)millisecond, (int)timezoneHours);
}

/* ---------- device state ---------- */

/* Cached field IDs of com.trifecta.FSDeviceParams. */
static jboolean g_params_inited = JNI_FALSE;
static jfieldID g_params_mode, g_params_status, g_params_interfaces;
static jfieldID g_params_ip, g_params_ssid, g_params_ssid_ap, g_params_pw_ap;
static jfieldID g_params_tcp_port, g_params_udp_port, g_params_tcp_sock, g_params_udp_sock;
static jfieldID g_params_serial_path, g_params_serial_port, g_params_baud, g_params_ping, g_params_hp;

static jboolean init_params_fields(JNIEnv *env, jclass cls)
{
    if (g_params_inited) return JNI_TRUE;

    g_params_mode = (*env)->GetFieldID(env, cls, "communicationMode", "Lcom/trifecta/FSCommunicationMode;");
    g_params_status = (*env)->GetFieldID(env, cls, "status", "Lcom/trifecta/FSRunStatus;");
    g_params_interfaces = (*env)->GetFieldID(env, cls, "allEnabledInterfaces", "I");
    g_params_ip = (*env)->GetFieldID(env, cls, "ipAddr", "Ljava/lang/String;");
    g_params_ssid = (*env)->GetFieldID(env, cls, "ssid", "Ljava/lang/String;");
    g_params_ssid_ap = (*env)->GetFieldID(env, cls, "ssidAp", "Ljava/lang/String;");
    g_params_pw_ap = (*env)->GetFieldID(env, cls, "pwAp", "Ljava/lang/String;");
    g_params_tcp_port = (*env)->GetFieldID(env, cls, "tcpPort", "I");
    g_params_udp_port = (*env)->GetFieldID(env, cls, "udpPort", "I");
    g_params_tcp_sock = (*env)->GetFieldID(env, cls, "tcpSock", "J");
    g_params_udp_sock = (*env)->GetFieldID(env, cls, "udpSock", "J");
    g_params_serial_path = (*env)->GetFieldID(env, cls, "serialPath", "Ljava/lang/String;");
    g_params_serial_port = (*env)->GetFieldID(env, cls, "serialPort", "J");
    g_params_baud = (*env)->GetFieldID(env, cls, "baudrate", "I");
    g_params_ping = (*env)->GetFieldID(env, cls, "ping", "I");
    g_params_hp = (*env)->GetFieldID(env, cls, "hpTimestamp", "J");

    if (!g_params_mode || !g_params_status || !g_params_interfaces || !g_params_ip ||
        !g_params_ssid || !g_params_ssid_ap || !g_params_pw_ap || !g_params_tcp_port ||
        !g_params_udp_port || !g_params_tcp_sock || !g_params_udp_sock || !g_params_serial_path ||
        !g_params_serial_port || !g_params_baud || !g_params_ping || !g_params_hp)
        return JNI_FALSE;

    g_params_inited = JNI_TRUE;
    return JNI_TRUE;
}

/* Constant names of fs_communication_mode_t, indexed by bit position. */
static const char *const kCommModeNames[] = {
    "FS_COMMUNICATION_MODE_UNINITIALIZED", /* -1, handled separately */
    "FS_COMMUNICATION_MODE_USB_CDC",
    "FS_COMMUNICATION_MODE_UART",
    "FS_COMMUNICATION_MODE_TCP_UDP",
    NULL, /* 3 is unused in the C enum */
    "FS_COMMUNICATION_MODE_TCP_UDP_AP",
    "FS_COMMUNICATION_MODE_CAN",
    "FS_COMMUNICATION_MODE_I2C",
    "FS_COMMUNICATION_MODE_ESPN",
    "FS_COMMUNICATION_MODE_SPI",
    "FS_COMMUNICATION_MODE_BLE",
};

static jobject communication_mode_object(JNIEnv *env, int mode)
{
    if (mode == FS_COMMUNICATION_MODE_UNINITIALIZED)
        return enum_constant(env, "com/trifecta/FSCommunicationMode",
                             "FS_COMMUNICATION_MODE_UNINITIALIZED");

    /* The mode is a bitmask, but the driver stores a single selected mode in
     * device_params.communication_mode, so map the value directly. */
    switch (mode)
    {
        case 0: case 1: case 2: case 4: case 8: case 16: case 32: case 64: case 128:
            break;
        default:
            return enum_constant(env, "com/trifecta/FSCommunicationMode",
                                 "FS_COMMUNICATION_MODE_UNINITIALIZED");
    }

    /* Index by log2 of the value: 0->1, 1->2, 2->4, 3->8, 4->16, 5->32, 6->64, 7->128. */
    int idx = 0;
    int v = mode;
    while (v > 1)
    {
        v >>= 1;
        idx++;
    }

    const char *name = kCommModeNames[idx];
    if (!name)
        return enum_constant(env, "com/trifecta/FSCommunicationMode",
                             "FS_COMMUNICATION_MODE_UNINITIALIZED");

    return enum_constant(env, "com/trifecta/FSCommunicationMode", name);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1device_1operating_1state(JNIEnv *env, jclass clazz,
                                                                jlong devicePtr, jobject paramsInfo)
{
    CHECK_DEV(devicePtr)

    if (!paramsInfo) return -1;

    /* Snapshot the driver's view under its own lock: the background task writes these fields
     * continuously, and reading them half-updated would report a mode that never existed. */
    fs_device_params_t snap;
    fs_mutex_lock(&dev->lock);
    snap = dev->device_params;
    fs_mutex_unlock(&dev->lock);

    jclass cls = (*env)->GetObjectClass(env, paramsInfo);
    if (!cls || !init_params_fields(env, cls)) return -1;

    jobject mode = communication_mode_object(env, (int)snap.communication_mode);
    if (mode)
    {
        (*env)->SetObjectField(env, paramsInfo, g_params_mode, mode);
        (*env)->DeleteLocalRef(env, mode);
    }

    const char *statusName = "FS_RUN_STATUS_ERROR";
    if (snap.status == FS_RUN_STATUS_IDLE)
        statusName = "FS_RUN_STATUS_IDLE";
    else if (snap.status == FS_RUN_STATUS_RUNNING)
        statusName = "FS_RUN_STATUS_RUNNING";

    jobject status = enum_constant(env, "com/trifecta/FSRunStatus", statusName);
    if (status)
    {
        (*env)->SetObjectField(env, paramsInfo, g_params_status, status);
        (*env)->DeleteLocalRef(env, status);
    }

    (*env)->SetIntField(env, paramsInfo, g_params_interfaces, snap.all_enabled_interfaces);
    set_cstring_field(env, paramsInfo, g_params_ip, snap.ip_addr, sizeof(snap.ip_addr));
    set_cstring_field(env, paramsInfo, g_params_ssid, snap.ssid, sizeof(snap.ssid));
    set_cstring_field(env, paramsInfo, g_params_ssid_ap, snap.ssid_ap, sizeof(snap.ssid_ap));
    set_cstring_field(env, paramsInfo, g_params_pw_ap, snap.pw_ap, sizeof(snap.pw_ap));
    (*env)->SetIntField(env, paramsInfo, g_params_tcp_port, snap.tcp_port);
    (*env)->SetIntField(env, paramsInfo, g_params_udp_port, snap.udp_port);
    (*env)->SetLongField(env, paramsInfo, g_params_tcp_sock, (jlong)(intptr_t)snap.tcp_sock);
    (*env)->SetLongField(env, paramsInfo, g_params_udp_sock, (jlong)(intptr_t)snap.udp_sock);
    set_cstring_field(env, paramsInfo, g_params_serial_path, snap.serial_path, sizeof(snap.serial_path));
    (*env)->SetLongField(env, paramsInfo, g_params_serial_port, (jlong)(intptr_t)snap.serial_port);
    (*env)->SetIntField(env, paramsInfo, g_params_baud, snap.baudrate);
    (*env)->SetIntField(env, paramsInfo, g_params_ping, snap.ping);
    (*env)->SetLongField(env, paramsInfo, g_params_hp, (jlong)snap.hp_timestamp);

    return 0;
}

/*
 * Maps fs_device_id_t to the name of the matching FSDeviceId constant.
 *
 * The driver has no such helper, and the C enum values are not referenced anywhere in its own
 * source, so the table lives here. It has to stay in step with FSDeviceId.java.
 */
static const char *fs_device_id_constant_name(fs_device_id_t id)
{
    switch (id)
    {
        case FS_DEVICE_ID_TK: return "FS_DEVICE_ID_TK";
        case FS_DEVICE_ID_TK0: return "FS_DEVICE_ID_TK0";
        case FS_DEVICE_ID_TK1: return "FS_DEVICE_ID_TK1";
        case FS_DEVICE_ID_TK2: return "FS_DEVICE_ID_TK2";
        case FS_DEVICE_ID_TM: return "FS_DEVICE_ID_TM";
        case FS_DEVICE_ID_TM0: return "FS_DEVICE_ID_TM0";
        case FS_DEVICE_ID_TM1: return "FS_DEVICE_ID_TM1";
        case FS_DEVICE_ID_TM2: return "FS_DEVICE_ID_TM2";
        case FS_DEVICE_ID_STV: return "FS_DEVICE_ID_STV";
        case FS_DEVICE_ID_STV1: return "FS_DEVICE_ID_STV1";
        case FS_DEVICE_ID_STV2: return "FS_DEVICE_ID_STV2";
        case FS_DEVICE_ID_UNKNOWN:
        default: return "FS_DEVICE_ID_UNKNOWN";
    }
}

/* Cached field IDs of com.trifecta.FSDeviceDescriptor. */
static jboolean g_desc_inited = JNI_FALSE;
static jfieldID g_desc_id, g_desc_name, g_desc_fw, g_desc_desc, g_desc_sn, g_desc_model;

static jboolean init_desc_fields(JNIEnv *env, jclass cls)
{
    if (g_desc_inited) return JNI_TRUE;

    g_desc_id = (*env)->GetFieldID(env, cls, "deviceId", "Lcom/trifecta/FSDeviceId;");
    g_desc_name = (*env)->GetFieldID(env, cls, "deviceName", "Ljava/lang/String;");
    g_desc_fw = (*env)->GetFieldID(env, cls, "deviceFw", "Ljava/lang/String;");
    g_desc_desc = (*env)->GetFieldID(env, cls, "deviceDesc", "Ljava/lang/String;");
    g_desc_sn = (*env)->GetFieldID(env, cls, "deviceSn", "Ljava/lang/String;");
    g_desc_model = (*env)->GetFieldID(env, cls, "deviceModel", "Ljava/lang/String;");

    if (!g_desc_id || !g_desc_name || !g_desc_fw || !g_desc_desc || !g_desc_sn || !g_desc_model)
        return JNI_FALSE;

    g_desc_inited = JNI_TRUE;
    return JNI_TRUE;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1device_1descriptors(JNIEnv *env, jclass clazz,
                                                           jlong devicePtr, jobject desc)
{
    CHECK_DEV(devicePtr)

    if (!desc) return -1;

    fs_device_descriptor_t snap;
    fs_mutex_lock(&dev->lock);
    snap = dev->device_descriptor;
    fs_mutex_unlock(&dev->lock);

    jclass cls = (*env)->GetObjectClass(env, desc);
    if (!cls || !init_desc_fields(env, cls)) return -1;

    const char *idName = fs_device_id_constant_name(snap.device_id);

    jobject id = enum_constant(env, "com/trifecta/FSDeviceId", idName);
    if (id)
    {
        (*env)->SetObjectField(env, desc, g_desc_id, id);
        (*env)->DeleteLocalRef(env, id);
    }

    set_cstring_field(env, desc, g_desc_name, snap.device_name, sizeof(snap.device_name));
    set_cstring_field(env, desc, g_desc_fw, snap.device_fw, sizeof(snap.device_fw));
    set_cstring_field(env, desc, g_desc_desc, snap.device_desc, sizeof(snap.device_desc));
    set_cstring_field(env, desc, g_desc_sn, snap.device_sn, sizeof(snap.device_sn));
    set_cstring_field(env, desc, g_desc_model, snap.device_model, sizeof(snap.device_model));

    return 0;
}

/* ---------- debug utilities ---------- */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1enable_1logging(JNIEnv *env, jclass clazz, jboolean doEnable)
{
    return fs_enable_logging(doEnable ? true : false);
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1enable_1logging_1at_1path(JNIEnv *env, jclass clazz,
                                                            jstring path, jboolean doEnable)
{
    if (!path) return -1;

    const char *utf = (*env)->GetStringUTFChars(env, path, NULL);
    if (!utf) return -1;

    jint rc = fs_enable_logging_at_path(utf, doEnable ? true : false);

    (*env)->ReleaseStringUTFChars(env, path, utf);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1factory_1reset(JNIEnv *env, jclass clazz, jlong devicePtr)
{
    CHECK_DEV(devicePtr)
    return fs_factory_reset(dev);
}