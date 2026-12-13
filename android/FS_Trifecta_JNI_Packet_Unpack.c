#include <jni.h>
#include <stdint.h>
#include "FS_Trifecta.h"
#include "FS_Trifecta_JNI_Internal.h"

/* ---------- Regular packet field cache ---------- */

static jboolean g_regular_inited = JNI_FALSE;
static jfieldID g_reg_type;
static jfieldID g_reg_time;
static jfieldID g_reg_omega_x0;
static jfieldID g_reg_omega_y0;
static jfieldID g_reg_omega_z0;
static jfieldID g_reg_q0;
static jfieldID g_reg_q1;
static jfieldID g_reg_q2;
static jfieldID g_reg_q3;
static jfieldID g_reg_mag_x;
static jfieldID g_reg_mag_y;
static jfieldID g_reg_mag_z;
static jfieldID g_reg_acc_x;
static jfieldID g_reg_acc_y;
static jfieldID g_reg_acc_z;
static jfieldID g_reg_reserved_0_1;
static jfieldID g_reg_reserved_0_2;
static jfieldID g_reg_reserved_0_3;
static jfieldID g_reg_temperature;      // short[]
static jfieldID g_reg_device_motion_status;
static jfieldID g_reg_diagnostic_flag;
static jfieldID g_reg_reserved;         // byte[]
static jfieldID g_reg_c;
static jfieldID g_reg_barometric_pressure;

static void init_regular_fields(JNIEnv *env, jobject outObj)
{
    if (g_regular_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);

    g_reg_type      = (*env)->GetFieldID(env, cls, "type", "B");
    g_reg_time      = (*env)->GetFieldID(env, cls, "time", "I");
    g_reg_omega_x0  = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    g_reg_omega_y0  = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    g_reg_omega_z0  = (*env)->GetFieldID(env, cls, "omega_z0", "F");
    g_reg_q0        = (*env)->GetFieldID(env, cls, "q0", "F");
    g_reg_q1        = (*env)->GetFieldID(env, cls, "q1", "F");
    g_reg_q2        = (*env)->GetFieldID(env, cls, "q2", "F");
    g_reg_q3        = (*env)->GetFieldID(env, cls, "q3", "F");
    g_reg_mag_x     = (*env)->GetFieldID(env, cls, "mag_x", "F");
    g_reg_mag_y     = (*env)->GetFieldID(env, cls, "mag_y", "F");
    g_reg_mag_z     = (*env)->GetFieldID(env, cls, "mag_z", "F");
    g_reg_acc_x     = (*env)->GetFieldID(env, cls, "acc_x", "F");
    g_reg_acc_y     = (*env)->GetFieldID(env, cls, "acc_y", "F");
    g_reg_acc_z     = (*env)->GetFieldID(env, cls, "acc_z", "F");
    g_reg_reserved_0_1 = (*env)->GetFieldID(env, cls, "reserved_0_1", "F");
    g_reg_reserved_0_2 = (*env)->GetFieldID(env, cls, "reserved_0_2", "F");
    g_reg_reserved_0_3 = (*env)->GetFieldID(env, cls, "reserved_0_3", "F");

    g_reg_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_reg_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    g_reg_diagnostic_flag      = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    g_reg_reserved             = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_reg_c                    = (*env)->GetFieldID(env, cls, "c", "B");
    g_reg_barometric_pressure  = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");

    g_regular_inited = JNI_TRUE;
}

static void fill_regular_packet(JNIEnv *env, jobject outObj, const fs_imu_regular_packet_t *src)
{
    init_regular_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_reg_type, (jbyte)src->type);
    (*env)->SetIntField(env, outObj, g_reg_time, (jint)src->time);

    (*env)->SetFloatField(env, outObj, g_reg_omega_x0, src->omega_x0);
    (*env)->SetFloatField(env, outObj, g_reg_omega_y0, src->omega_y0);
    (*env)->SetFloatField(env, outObj, g_reg_omega_z0, src->omega_z0);

    (*env)->SetFloatField(env, outObj, g_reg_q0, src->q0);
    (*env)->SetFloatField(env, outObj, g_reg_q1, src->q1);
    (*env)->SetFloatField(env, outObj, g_reg_q2, src->q2);
    (*env)->SetFloatField(env, outObj, g_reg_q3, src->q3);

    (*env)->SetFloatField(env, outObj, g_reg_mag_x, src->mag_x);
    (*env)->SetFloatField(env, outObj, g_reg_mag_y, src->mag_y);
    (*env)->SetFloatField(env, outObj, g_reg_mag_z, src->mag_z);

    (*env)->SetFloatField(env, outObj, g_reg_acc_x, src->acc_x);
    (*env)->SetFloatField(env, outObj, g_reg_acc_y, src->acc_y);
    (*env)->SetFloatField(env, outObj, g_reg_acc_z, src->acc_z);

    (*env)->SetFloatField(env, outObj, g_reg_reserved_0_1, src->reserved_0_1);
    (*env)->SetFloatField(env, outObj, g_reg_reserved_0_2, src->reserved_0_2);
    (*env)->SetFloatField(env, outObj, g_reg_reserved_0_3, src->reserved_0_3);

    // temperature[3] (short[])
    jshortArray tempArr = (jshortArray)(*env)->GetObjectField(env, outObj, g_reg_temperature);
    jshort tvals[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
    (*env)->SetShortArrayRegion(env, tempArr, 0, 3, tvals);

    (*env)->SetByteField(env, outObj, g_reg_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_reg_diagnostic_flag, (jbyte)src->diagnostic_flag);

    // reserved[3] (byte[])
    jbyteArray resArr = (jbyteArray)(*env)->GetObjectField(env, outObj, g_reg_reserved);
    jbyte rvals[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
    (*env)->SetByteArrayRegion(env, resArr, 0, 3, rvals);

    (*env)->SetByteField(env, outObj, g_reg_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_reg_barometric_pressure, src->barometric_pressure);
}

/* ---------- Composite packet field cache ---------- */

static jboolean g_comp_inited = JNI_FALSE;
static jfieldID g_comp_type;
static jfieldID g_comp_time;
static jfieldID g_comp_ax0, g_comp_ay0, g_comp_az0, g_comp_gx0, g_comp_gy0, g_comp_gz0;
static jfieldID g_comp_ax1, g_comp_ay1, g_comp_az1, g_comp_gx1, g_comp_gy1, g_comp_gz1;
static jfieldID g_comp_ax2, g_comp_ay2, g_comp_az2, g_comp_gx2, g_comp_gy2, g_comp_gz2;
static jfieldID g_comp_q0, g_comp_q1, g_comp_q2, g_comp_q3;
static jfieldID g_comp_mag_x, g_comp_mag_y, g_comp_mag_z;
static jfieldID g_comp_acc_x, g_comp_acc_y, g_comp_acc_z;
static jfieldID g_comp_omega_x0, g_comp_omega_y0, g_comp_omega_z0;
static jfieldID g_comp_temperature;      // short[]
static jfieldID g_comp_device_motion_status;
static jfieldID g_comp_diagnostic_flag;
static jfieldID g_comp_reserved;         // byte[]
static jfieldID g_comp_c;
static jfieldID g_comp_barometric_pressure;

static void init_composite_fields(JNIEnv *env, jobject outObj)
{
    if (g_comp_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);

    g_comp_type = (*env)->GetFieldID(env, cls, "type", "B");
    g_comp_time = (*env)->GetFieldID(env, cls, "time", "I");

    g_comp_ax0 = (*env)->GetFieldID(env, cls, "ax0", "F");
    g_comp_ay0 = (*env)->GetFieldID(env, cls, "ay0", "F");
    g_comp_az0 = (*env)->GetFieldID(env, cls, "az0", "F");
    g_comp_gx0 = (*env)->GetFieldID(env, cls, "gx0", "F");
    g_comp_gy0 = (*env)->GetFieldID(env, cls, "gy0", "F");
    g_comp_gz0 = (*env)->GetFieldID(env, cls, "gz0", "F");

    g_comp_ax1 = (*env)->GetFieldID(env, cls, "ax1", "F");
    g_comp_ay1 = (*env)->GetFieldID(env, cls, "ay1", "F");
    g_comp_az1 = (*env)->GetFieldID(env, cls, "az1", "F");
    g_comp_gx1 = (*env)->GetFieldID(env, cls, "gx1", "F");
    g_comp_gy1 = (*env)->GetFieldID(env, cls, "gy1", "F");
    g_comp_gz1 = (*env)->GetFieldID(env, cls, "gz1", "F");

    g_comp_ax2 = (*env)->GetFieldID(env, cls, "ax2", "F");
    g_comp_ay2 = (*env)->GetFieldID(env, cls, "ay2", "F");
    g_comp_az2 = (*env)->GetFieldID(env, cls, "az2", "F");
    g_comp_gx2 = (*env)->GetFieldID(env, cls, "gx2", "F");
    g_comp_gy2 = (*env)->GetFieldID(env, cls, "gy2", "F");
    g_comp_gz2 = (*env)->GetFieldID(env, cls, "gz2", "F");

    g_comp_q0 = (*env)->GetFieldID(env, cls, "q0", "F");
    g_comp_q1 = (*env)->GetFieldID(env, cls, "q1", "F");
    g_comp_q2 = (*env)->GetFieldID(env, cls, "q2", "F");
    g_comp_q3 = (*env)->GetFieldID(env, cls, "q3", "F");

    g_comp_mag_x = (*env)->GetFieldID(env, cls, "mag_x", "F");
    g_comp_mag_y = (*env)->GetFieldID(env, cls, "mag_y", "F");
    g_comp_mag_z = (*env)->GetFieldID(env, cls, "mag_z", "F");

    g_comp_acc_x = (*env)->GetFieldID(env, cls, "acc_x", "F");
    g_comp_acc_y = (*env)->GetFieldID(env, cls, "acc_y", "F");
    g_comp_acc_z = (*env)->GetFieldID(env, cls, "acc_z", "F");

    g_comp_omega_x0 = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    g_comp_omega_y0 = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    g_comp_omega_z0 = (*env)->GetFieldID(env, cls, "omega_z0", "F");

    g_comp_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_comp_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    g_comp_diagnostic_flag      = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    g_comp_reserved             = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_comp_c                    = (*env)->GetFieldID(env, cls, "c", "B");
    g_comp_barometric_pressure  = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");

    g_comp_inited = JNI_TRUE;
}

static void fill_composite_packet(JNIEnv *env, jobject outObj, const fs_imu_composite_packet_t *src)
{
    init_composite_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_comp_type, (jbyte)src->type);
    (*env)->SetIntField(env, outObj, g_comp_time, (jint)src->time);

    #define SF(fid, val) (*env)->SetFloatField(env, outObj, fid, (jfloat)(val))

    SF(g_comp_ax0, src->ax0); SF(g_comp_ay0, src->ay0); SF(g_comp_az0, src->az0);
    SF(g_comp_gx0, src->gx0); SF(g_comp_gy0, src->gy0); SF(g_comp_gz0, src->gz0);

    SF(g_comp_ax1, src->ax1); SF(g_comp_ay1, src->ay1); SF(g_comp_az1, src->az1);
    SF(g_comp_gx1, src->gx1); SF(g_comp_gy1, src->gy1); SF(g_comp_gz1, src->gz1);

    SF(g_comp_ax2, src->ax2); SF(g_comp_ay2, src->ay2); SF(g_comp_az2, src->az2);
    SF(g_comp_gx2, src->gx2); SF(g_comp_gy2, src->gy2); SF(g_comp_gz2, src->gz2);

    SF(g_comp_q0, src->q0); SF(g_comp_q1, src->q1); SF(g_comp_q2, src->q2); SF(g_comp_q3, src->q3);

    SF(g_comp_mag_x, src->mag_x); SF(g_comp_mag_y, src->mag_y); SF(g_comp_mag_z, src->mag_z);
    SF(g_comp_acc_x, src->acc_x); SF(g_comp_acc_y, src->acc_y); SF(g_comp_acc_z, src->acc_z);
    SF(g_comp_omega_x0, src->omega_x0); SF(g_comp_omega_y0, src->omega_y0); SF(g_comp_omega_z0, src->omega_z0);

    #undef SF

    // temperature
    jshortArray tempArr = (jshortArray)(*env)->GetObjectField(env, outObj, g_comp_temperature);
    jshort tvals[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
    (*env)->SetShortArrayRegion(env, tempArr, 0, 3, tvals);

    (*env)->SetByteField(env, outObj, g_comp_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_comp_diagnostic_flag, (jbyte)src->diagnostic_flag);

    // reserved[3]
    jbyteArray resArr = (jbyteArray)(*env)->GetObjectField(env, outObj, g_comp_reserved);
    jbyte rvals[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
    (*env)->SetByteArrayRegion(env, resArr, 0, 3, rvals);

    (*env)->SetByteField(env, outObj, g_comp_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_comp_barometric_pressure, src->barometric_pressure);
}

/* ---------- Composite2 packet field cache ---------- */

static jboolean g_comp2_inited = JNI_FALSE;
static jfieldID g_c2_type;
static jfieldID g_c2_time;
static jfieldID g_c2_ax0, g_c2_ay0, g_c2_az0, g_c2_gx0, g_c2_gy0, g_c2_gz0;
static jfieldID g_c2_ax1, g_c2_ay1, g_c2_az1, g_c2_gx1, g_c2_gy1, g_c2_gz1;
static jfieldID g_c2_ax2, g_c2_ay2, g_c2_az2, g_c2_gx2, g_c2_gy2, g_c2_gz2;
static jfieldID g_c2_q0, g_c2_q1, g_c2_q2, g_c2_q3;
static jfieldID g_c2_mag_x, g_c2_mag_y, g_c2_mag_z;
static jfieldID g_c2_omega_x0, g_c2_omega_y0, g_c2_omega_z0;
static jfieldID g_c2_acc_x, g_c2_acc_y, g_c2_acc_z;
static jfieldID g_c2_vx, g_c2_vy, g_c2_vz;
static jfieldID g_c2_rx, g_c2_ry, g_c2_rz;   // double
static jfieldID g_c2_temperature;           // short[]
static jfieldID g_c2_device_motion_status;
static jfieldID g_c2_diagnostic_flag;
static jfieldID g_c2_reserved;              // byte[]
static jfieldID g_c2_c;
static jfieldID g_c2_barometric_pressure;

static void init_composite2_fields(JNIEnv *env, jobject outObj)
{
    if (g_comp2_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);

    g_c2_type = (*env)->GetFieldID(env, cls, "type", "B");
    g_c2_time = (*env)->GetFieldID(env, cls, "time", "I");

    g_c2_ax0 = (*env)->GetFieldID(env, cls, "ax0", "F");
    g_c2_ay0 = (*env)->GetFieldID(env, cls, "ay0", "F");
    g_c2_az0 = (*env)->GetFieldID(env, cls, "az0", "F");
    g_c2_gx0 = (*env)->GetFieldID(env, cls, "gx0", "F");
    g_c2_gy0 = (*env)->GetFieldID(env, cls, "gy0", "F");
    g_c2_gz0 = (*env)->GetFieldID(env, cls, "gz0", "F");

    g_c2_ax1 = (*env)->GetFieldID(env, cls, "ax1", "F");
    g_c2_ay1 = (*env)->GetFieldID(env, cls, "ay1", "F");
    g_c2_az1 = (*env)->GetFieldID(env, cls, "az1", "F");
    g_c2_gx1 = (*env)->GetFieldID(env, cls, "gx1", "F");
    g_c2_gy1 = (*env)->GetFieldID(env, cls, "gy1", "F");
    g_c2_gz1 = (*env)->GetFieldID(env, cls, "gz1", "F");

    g_c2_ax2 = (*env)->GetFieldID(env, cls, "ax2", "F");
    g_c2_ay2 = (*env)->GetFieldID(env, cls, "ay2", "F");
    g_c2_az2 = (*env)->GetFieldID(env, cls, "az2", "F");
    g_c2_gx2 = (*env)->GetFieldID(env, cls, "gx2", "F");
    g_c2_gy2 = (*env)->GetFieldID(env, cls, "gy2", "F");
    g_c2_gz2 = (*env)->GetFieldID(env, cls, "gz2", "F");

    g_c2_q0 = (*env)->GetFieldID(env, cls, "q0", "F");
    g_c2_q1 = (*env)->GetFieldID(env, cls, "q1", "F");
    g_c2_q2 = (*env)->GetFieldID(env, cls, "q2", "F");
    g_c2_q3 = (*env)->GetFieldID(env, cls, "q3", "F");

    g_c2_mag_x = (*env)->GetFieldID(env, cls, "mag_x", "F");
    g_c2_mag_y = (*env)->GetFieldID(env, cls, "mag_y", "F");
    g_c2_mag_z = (*env)->GetFieldID(env, cls, "mag_z", "F");

    g_c2_omega_x0 = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    g_c2_omega_y0 = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    g_c2_omega_z0 = (*env)->GetFieldID(env, cls, "omega_z0", "F");

    g_c2_acc_x = (*env)->GetFieldID(env, cls, "acc_x", "F");
    g_c2_acc_y = (*env)->GetFieldID(env, cls, "acc_y", "F");
    g_c2_acc_z = (*env)->GetFieldID(env, cls, "acc_z", "F");

    g_c2_vx = (*env)->GetFieldID(env, cls, "vx", "F");
    g_c2_vy = (*env)->GetFieldID(env, cls, "vy", "F");
    g_c2_vz = (*env)->GetFieldID(env, cls, "vz", "F");

    g_c2_rx = (*env)->GetFieldID(env, cls, "rx", "D");
    g_c2_ry = (*env)->GetFieldID(env, cls, "ry", "D");
    g_c2_rz = (*env)->GetFieldID(env, cls, "rz", "D");

    g_c2_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_c2_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    g_c2_diagnostic_flag      = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    g_c2_reserved             = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_c2_c                    = (*env)->GetFieldID(env, cls, "c", "B");
    g_c2_barometric_pressure  = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");

    g_comp2_inited = JNI_TRUE;
}

static void fill_composite2_packet(JNIEnv *env, jobject outObj, const fs_imu_composite_packet_2_t *src)
{
    init_composite2_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_c2_type, (jbyte)src->type);
    (*env)->SetIntField(env, outObj, g_c2_time, (jint)src->time);

    #define SF(fid, val) (*env)->SetFloatField(env, outObj, fid, (jfloat)(val))

    SF(g_c2_ax0, src->ax0); SF(g_c2_ay0, src->ay0); SF(g_c2_az0, src->az0);
    SF(g_c2_gx0, src->gx0); SF(g_c2_gy0, src->gy0); SF(g_c2_gz0, src->gz0);

    SF(g_c2_ax1, src->ax1); SF(g_c2_ay1, src->ay1); SF(g_c2_az1, src->az1);
    SF(g_c2_gx1, src->gx1); SF(g_c2_gy1, src->gy1); SF(g_c2_gz1, src->gz1);

    SF(g_c2_ax2, src->ax2); SF(g_c2_ay2, src->ay2); SF(g_c2_az2, src->az2);
    SF(g_c2_gx2, src->gx2); SF(g_c2_gy2, src->gy2); SF(g_c2_gz2, src->gz2);

    SF(g_c2_q0, src->q0); SF(g_c2_q1, src->q1); SF(g_c2_q2, src->q2); SF(g_c2_q3, src->q3);

    SF(g_c2_mag_x, src->mag_x); SF(g_c2_mag_y, src->mag_y); SF(g_c2_mag_z, src->mag_z);
    SF(g_c2_omega_x0, src->omega_x0); SF(g_c2_omega_y0, src->omega_y0); SF(g_c2_omega_z0, src->omega_z0);
    SF(g_c2_acc_x, src->acc_x); SF(g_c2_acc_y, src->acc_y); SF(g_c2_acc_z, src->acc_z);

    SF(g_c2_vx, src->vx); SF(g_c2_vy, src->vy); SF(g_c2_vz, src->vz);

    #undef SF

    (*env)->SetDoubleField(env, outObj, g_c2_rx, src->rx);
    (*env)->SetDoubleField(env, outObj, g_c2_ry, src->ry);
    (*env)->SetDoubleField(env, outObj, g_c2_rz, src->rz);

    // temperature
    jshortArray tempArr = (jshortArray)(*env)->GetObjectField(env, outObj, g_c2_temperature);
    jshort tvals[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
    (*env)->SetShortArrayRegion(env, tempArr, 0, 3, tvals);

    (*env)->SetByteField(env, outObj, g_c2_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_c2_diagnostic_flag, (jbyte)src->diagnostic_flag);

    // reserved[3]
    jbyteArray resArr = (jbyteArray)(*env)->GetObjectField(env, outObj, g_c2_reserved);
    jbyte rvals[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
    (*env)->SetByteArrayRegion(env, resArr, 0, 3, rvals);

    (*env)->SetByteField(env, outObj, g_c2_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_c2_barometric_pressure, src->barometric_pressure);
}

/* ---------- 64-bit packet families ----------
 *
 * The three families above were the only ones implemented when this file was written. The
 * Trifecta-M GNSS/INS family is the one that matters most in practice, and its packets use the
 * 64-bit UTC timestamp layouts, so the remaining three are filled here in the same style.
 */

/* ---------- fs_imu_composite_packet_64 field cache ---------- */

static jboolean g_comp64_inited = JNI_FALSE;
static jfieldID g_comp64_type;
static jfieldID g_comp64_time;
static jfieldID g_comp64_ax0;
static jfieldID g_comp64_ay0;
static jfieldID g_comp64_az0;
static jfieldID g_comp64_gx0;
static jfieldID g_comp64_gy0;
static jfieldID g_comp64_gz0;
static jfieldID g_comp64_ax1;
static jfieldID g_comp64_ay1;
static jfieldID g_comp64_az1;
static jfieldID g_comp64_gx1;
static jfieldID g_comp64_gy1;
static jfieldID g_comp64_gz1;
static jfieldID g_comp64_ax2;
static jfieldID g_comp64_ay2;
static jfieldID g_comp64_az2;
static jfieldID g_comp64_gx2;
static jfieldID g_comp64_gy2;
static jfieldID g_comp64_gz2;
static jfieldID g_comp64_q0;
static jfieldID g_comp64_q1;
static jfieldID g_comp64_q2;
static jfieldID g_comp64_q3;
static jfieldID g_comp64_mag_x;
static jfieldID g_comp64_mag_y;
static jfieldID g_comp64_mag_z;
static jfieldID g_comp64_acc_x;
static jfieldID g_comp64_acc_y;
static jfieldID g_comp64_acc_z;
static jfieldID g_comp64_omega_x0;
static jfieldID g_comp64_omega_y0;
static jfieldID g_comp64_omega_z0;
static jfieldID g_comp64_temperature; // array
static jfieldID g_comp64_device_motion_status;
static jfieldID g_comp64_diagnostic_flag;
static jfieldID g_comp64_reserved; // array
static jfieldID g_comp64_c;
static jfieldID g_comp64_barometric_pressure;

static void init_comp64_fields(JNIEnv *env, jobject outObj)
{
    if (g_comp64_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);
    if (!cls) return;

    g_comp64_type = (*env)->GetFieldID(env, cls, "type", "B");
    if (!g_comp64_type) return;
    g_comp64_time = (*env)->GetFieldID(env, cls, "time", "J");
    if (!g_comp64_time) return;
    g_comp64_ax0 = (*env)->GetFieldID(env, cls, "ax0", "F");
    if (!g_comp64_ax0) return;
    g_comp64_ay0 = (*env)->GetFieldID(env, cls, "ay0", "F");
    if (!g_comp64_ay0) return;
    g_comp64_az0 = (*env)->GetFieldID(env, cls, "az0", "F");
    if (!g_comp64_az0) return;
    g_comp64_gx0 = (*env)->GetFieldID(env, cls, "gx0", "F");
    if (!g_comp64_gx0) return;
    g_comp64_gy0 = (*env)->GetFieldID(env, cls, "gy0", "F");
    if (!g_comp64_gy0) return;
    g_comp64_gz0 = (*env)->GetFieldID(env, cls, "gz0", "F");
    if (!g_comp64_gz0) return;
    g_comp64_ax1 = (*env)->GetFieldID(env, cls, "ax1", "F");
    if (!g_comp64_ax1) return;
    g_comp64_ay1 = (*env)->GetFieldID(env, cls, "ay1", "F");
    if (!g_comp64_ay1) return;
    g_comp64_az1 = (*env)->GetFieldID(env, cls, "az1", "F");
    if (!g_comp64_az1) return;
    g_comp64_gx1 = (*env)->GetFieldID(env, cls, "gx1", "F");
    if (!g_comp64_gx1) return;
    g_comp64_gy1 = (*env)->GetFieldID(env, cls, "gy1", "F");
    if (!g_comp64_gy1) return;
    g_comp64_gz1 = (*env)->GetFieldID(env, cls, "gz1", "F");
    if (!g_comp64_gz1) return;
    g_comp64_ax2 = (*env)->GetFieldID(env, cls, "ax2", "F");
    if (!g_comp64_ax2) return;
    g_comp64_ay2 = (*env)->GetFieldID(env, cls, "ay2", "F");
    if (!g_comp64_ay2) return;
    g_comp64_az2 = (*env)->GetFieldID(env, cls, "az2", "F");
    if (!g_comp64_az2) return;
    g_comp64_gx2 = (*env)->GetFieldID(env, cls, "gx2", "F");
    if (!g_comp64_gx2) return;
    g_comp64_gy2 = (*env)->GetFieldID(env, cls, "gy2", "F");
    if (!g_comp64_gy2) return;
    g_comp64_gz2 = (*env)->GetFieldID(env, cls, "gz2", "F");
    if (!g_comp64_gz2) return;
    g_comp64_q0 = (*env)->GetFieldID(env, cls, "q0", "F");
    if (!g_comp64_q0) return;
    g_comp64_q1 = (*env)->GetFieldID(env, cls, "q1", "F");
    if (!g_comp64_q1) return;
    g_comp64_q2 = (*env)->GetFieldID(env, cls, "q2", "F");
    if (!g_comp64_q2) return;
    g_comp64_q3 = (*env)->GetFieldID(env, cls, "q3", "F");
    if (!g_comp64_q3) return;
    g_comp64_mag_x = (*env)->GetFieldID(env, cls, "mag_x", "F");
    if (!g_comp64_mag_x) return;
    g_comp64_mag_y = (*env)->GetFieldID(env, cls, "mag_y", "F");
    if (!g_comp64_mag_y) return;
    g_comp64_mag_z = (*env)->GetFieldID(env, cls, "mag_z", "F");
    if (!g_comp64_mag_z) return;
    g_comp64_acc_x = (*env)->GetFieldID(env, cls, "acc_x", "F");
    if (!g_comp64_acc_x) return;
    g_comp64_acc_y = (*env)->GetFieldID(env, cls, "acc_y", "F");
    if (!g_comp64_acc_y) return;
    g_comp64_acc_z = (*env)->GetFieldID(env, cls, "acc_z", "F");
    if (!g_comp64_acc_z) return;
    g_comp64_omega_x0 = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    if (!g_comp64_omega_x0) return;
    g_comp64_omega_y0 = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    if (!g_comp64_omega_y0) return;
    g_comp64_omega_z0 = (*env)->GetFieldID(env, cls, "omega_z0", "F");
    if (!g_comp64_omega_z0) return;
    g_comp64_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_comp64_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    if (!g_comp64_device_motion_status) return;
    g_comp64_diagnostic_flag = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    if (!g_comp64_diagnostic_flag) return;
    g_comp64_reserved = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_comp64_c = (*env)->GetFieldID(env, cls, "c", "B");
    if (!g_comp64_c) return;
    g_comp64_barometric_pressure = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");
    if (!g_comp64_barometric_pressure) return;

    g_comp64_inited = JNI_TRUE;
}

static void fill_comp64(JNIEnv *env, jobject outObj, const fs_imu_composite_packet_64_t *src)
{
    if (!g_comp64_inited) init_comp64_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_comp64_type, (jbyte)src->type);
    (*env)->SetLongField(env, outObj, g_comp64_time, (jlong)src->time);
    (*env)->SetFloatField(env, outObj, g_comp64_ax0, src->ax0);
    (*env)->SetFloatField(env, outObj, g_comp64_ay0, src->ay0);
    (*env)->SetFloatField(env, outObj, g_comp64_az0, src->az0);
    (*env)->SetFloatField(env, outObj, g_comp64_gx0, src->gx0);
    (*env)->SetFloatField(env, outObj, g_comp64_gy0, src->gy0);
    (*env)->SetFloatField(env, outObj, g_comp64_gz0, src->gz0);
    (*env)->SetFloatField(env, outObj, g_comp64_ax1, src->ax1);
    (*env)->SetFloatField(env, outObj, g_comp64_ay1, src->ay1);
    (*env)->SetFloatField(env, outObj, g_comp64_az1, src->az1);
    (*env)->SetFloatField(env, outObj, g_comp64_gx1, src->gx1);
    (*env)->SetFloatField(env, outObj, g_comp64_gy1, src->gy1);
    (*env)->SetFloatField(env, outObj, g_comp64_gz1, src->gz1);
    (*env)->SetFloatField(env, outObj, g_comp64_ax2, src->ax2);
    (*env)->SetFloatField(env, outObj, g_comp64_ay2, src->ay2);
    (*env)->SetFloatField(env, outObj, g_comp64_az2, src->az2);
    (*env)->SetFloatField(env, outObj, g_comp64_gx2, src->gx2);
    (*env)->SetFloatField(env, outObj, g_comp64_gy2, src->gy2);
    (*env)->SetFloatField(env, outObj, g_comp64_gz2, src->gz2);
    (*env)->SetFloatField(env, outObj, g_comp64_q0, src->q0);
    (*env)->SetFloatField(env, outObj, g_comp64_q1, src->q1);
    (*env)->SetFloatField(env, outObj, g_comp64_q2, src->q2);
    (*env)->SetFloatField(env, outObj, g_comp64_q3, src->q3);
    (*env)->SetFloatField(env, outObj, g_comp64_mag_x, src->mag_x);
    (*env)->SetFloatField(env, outObj, g_comp64_mag_y, src->mag_y);
    (*env)->SetFloatField(env, outObj, g_comp64_mag_z, src->mag_z);
    (*env)->SetFloatField(env, outObj, g_comp64_acc_x, src->acc_x);
    (*env)->SetFloatField(env, outObj, g_comp64_acc_y, src->acc_y);
    (*env)->SetFloatField(env, outObj, g_comp64_acc_z, src->acc_z);
    (*env)->SetFloatField(env, outObj, g_comp64_omega_x0, src->omega_x0);
    (*env)->SetFloatField(env, outObj, g_comp64_omega_y0, src->omega_y0);
    (*env)->SetFloatField(env, outObj, g_comp64_omega_z0, src->omega_z0);
    (*env)->SetByteField(env, outObj, g_comp64_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_comp64_diagnostic_flag, (jbyte)src->diagnostic_flag);
    (*env)->SetByteField(env, outObj, g_comp64_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_comp64_barometric_pressure, src->barometric_pressure);

    jshortArray arr_temperature = (jshortArray)(*env)->GetObjectField(env, outObj, g_comp64_temperature);
    if (arr_temperature) {
        jshort vals_temperature[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
        (*env)->SetShortArrayRegion(env, arr_temperature, 0, 3, vals_temperature);
    }
    jbyteArray arr_reserved = (jbyteArray)(*env)->GetObjectField(env, outObj, g_comp64_reserved);
    if (arr_reserved) {
        jbyte vals_reserved[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
        (*env)->SetByteArrayRegion(env, arr_reserved, 0, 3, vals_reserved);
    }
}

/* ---------- fs_imu_regular_packet_64 field cache ---------- */

static jboolean g_reg64_inited = JNI_FALSE;
static jfieldID g_reg64_type;
static jfieldID g_reg64_time;
static jfieldID g_reg64_omega_x0;
static jfieldID g_reg64_omega_y0;
static jfieldID g_reg64_omega_z0;
static jfieldID g_reg64_q0;
static jfieldID g_reg64_q1;
static jfieldID g_reg64_q2;
static jfieldID g_reg64_q3;
static jfieldID g_reg64_mag_x;
static jfieldID g_reg64_mag_y;
static jfieldID g_reg64_mag_z;
static jfieldID g_reg64_acc_x;
static jfieldID g_reg64_acc_y;
static jfieldID g_reg64_acc_z;
static jfieldID g_reg64_reserved_0_1;
static jfieldID g_reg64_reserved_0_2;
static jfieldID g_reg64_reserved_0_3;
static jfieldID g_reg64_temperature; // array
static jfieldID g_reg64_device_motion_status;
static jfieldID g_reg64_diagnostic_flag;
static jfieldID g_reg64_reserved; // array
static jfieldID g_reg64_c;
static jfieldID g_reg64_barometric_pressure;

static void init_reg64_fields(JNIEnv *env, jobject outObj)
{
    if (g_reg64_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);
    if (!cls) return;

    g_reg64_type = (*env)->GetFieldID(env, cls, "type", "B");
    if (!g_reg64_type) return;
    g_reg64_time = (*env)->GetFieldID(env, cls, "time", "J");
    if (!g_reg64_time) return;
    g_reg64_omega_x0 = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    if (!g_reg64_omega_x0) return;
    g_reg64_omega_y0 = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    if (!g_reg64_omega_y0) return;
    g_reg64_omega_z0 = (*env)->GetFieldID(env, cls, "omega_z0", "F");
    if (!g_reg64_omega_z0) return;
    g_reg64_q0 = (*env)->GetFieldID(env, cls, "q0", "F");
    if (!g_reg64_q0) return;
    g_reg64_q1 = (*env)->GetFieldID(env, cls, "q1", "F");
    if (!g_reg64_q1) return;
    g_reg64_q2 = (*env)->GetFieldID(env, cls, "q2", "F");
    if (!g_reg64_q2) return;
    g_reg64_q3 = (*env)->GetFieldID(env, cls, "q3", "F");
    if (!g_reg64_q3) return;
    g_reg64_mag_x = (*env)->GetFieldID(env, cls, "mag_x", "F");
    if (!g_reg64_mag_x) return;
    g_reg64_mag_y = (*env)->GetFieldID(env, cls, "mag_y", "F");
    if (!g_reg64_mag_y) return;
    g_reg64_mag_z = (*env)->GetFieldID(env, cls, "mag_z", "F");
    if (!g_reg64_mag_z) return;
    g_reg64_acc_x = (*env)->GetFieldID(env, cls, "acc_x", "F");
    if (!g_reg64_acc_x) return;
    g_reg64_acc_y = (*env)->GetFieldID(env, cls, "acc_y", "F");
    if (!g_reg64_acc_y) return;
    g_reg64_acc_z = (*env)->GetFieldID(env, cls, "acc_z", "F");
    if (!g_reg64_acc_z) return;
    g_reg64_reserved_0_1 = (*env)->GetFieldID(env, cls, "reserved_0_1", "F");
    if (!g_reg64_reserved_0_1) return;
    g_reg64_reserved_0_2 = (*env)->GetFieldID(env, cls, "reserved_0_2", "F");
    if (!g_reg64_reserved_0_2) return;
    g_reg64_reserved_0_3 = (*env)->GetFieldID(env, cls, "reserved_0_3", "F");
    if (!g_reg64_reserved_0_3) return;
    g_reg64_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_reg64_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    if (!g_reg64_device_motion_status) return;
    g_reg64_diagnostic_flag = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    if (!g_reg64_diagnostic_flag) return;
    g_reg64_reserved = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_reg64_c = (*env)->GetFieldID(env, cls, "c", "B");
    if (!g_reg64_c) return;
    g_reg64_barometric_pressure = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");
    if (!g_reg64_barometric_pressure) return;

    g_reg64_inited = JNI_TRUE;
}

static void fill_reg64(JNIEnv *env, jobject outObj, const fs_imu_regular_packet_64_t *src)
{
    if (!g_reg64_inited) init_reg64_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_reg64_type, (jbyte)src->type);
    (*env)->SetLongField(env, outObj, g_reg64_time, (jlong)src->time);
    (*env)->SetFloatField(env, outObj, g_reg64_omega_x0, src->omega_x0);
    (*env)->SetFloatField(env, outObj, g_reg64_omega_y0, src->omega_y0);
    (*env)->SetFloatField(env, outObj, g_reg64_omega_z0, src->omega_z0);
    (*env)->SetFloatField(env, outObj, g_reg64_q0, src->q0);
    (*env)->SetFloatField(env, outObj, g_reg64_q1, src->q1);
    (*env)->SetFloatField(env, outObj, g_reg64_q2, src->q2);
    (*env)->SetFloatField(env, outObj, g_reg64_q3, src->q3);
    (*env)->SetFloatField(env, outObj, g_reg64_mag_x, src->mag_x);
    (*env)->SetFloatField(env, outObj, g_reg64_mag_y, src->mag_y);
    (*env)->SetFloatField(env, outObj, g_reg64_mag_z, src->mag_z);
    (*env)->SetFloatField(env, outObj, g_reg64_acc_x, src->acc_x);
    (*env)->SetFloatField(env, outObj, g_reg64_acc_y, src->acc_y);
    (*env)->SetFloatField(env, outObj, g_reg64_acc_z, src->acc_z);
    (*env)->SetFloatField(env, outObj, g_reg64_reserved_0_1, src->reserved_0_1);
    (*env)->SetFloatField(env, outObj, g_reg64_reserved_0_2, src->reserved_0_2);
    (*env)->SetFloatField(env, outObj, g_reg64_reserved_0_3, src->reserved_0_3);
    (*env)->SetByteField(env, outObj, g_reg64_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_reg64_diagnostic_flag, (jbyte)src->diagnostic_flag);
    (*env)->SetByteField(env, outObj, g_reg64_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_reg64_barometric_pressure, src->barometric_pressure);

    jshortArray arr_temperature = (jshortArray)(*env)->GetObjectField(env, outObj, g_reg64_temperature);
    if (arr_temperature) {
        jshort vals_temperature[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
        (*env)->SetShortArrayRegion(env, arr_temperature, 0, 3, vals_temperature);
    }
    jbyteArray arr_reserved = (jbyteArray)(*env)->GetObjectField(env, outObj, g_reg64_reserved);
    if (arr_reserved) {
        jbyte vals_reserved[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
        (*env)->SetByteArrayRegion(env, arr_reserved, 0, 3, vals_reserved);
    }
}

/* ---------- fs_imu_composite_packet_64_2 field cache ---------- */

static jboolean g_c642_inited = JNI_FALSE;
static jfieldID g_c642_type;
static jfieldID g_c642_time;
static jfieldID g_c642_ax0;
static jfieldID g_c642_ay0;
static jfieldID g_c642_az0;
static jfieldID g_c642_gx0;
static jfieldID g_c642_gy0;
static jfieldID g_c642_gz0;
static jfieldID g_c642_ax1;
static jfieldID g_c642_ay1;
static jfieldID g_c642_az1;
static jfieldID g_c642_gx1;
static jfieldID g_c642_gy1;
static jfieldID g_c642_gz1;
static jfieldID g_c642_ax2;
static jfieldID g_c642_ay2;
static jfieldID g_c642_az2;
static jfieldID g_c642_gx2;
static jfieldID g_c642_gy2;
static jfieldID g_c642_gz2;
static jfieldID g_c642_q0;
static jfieldID g_c642_q1;
static jfieldID g_c642_q2;
static jfieldID g_c642_q3;
static jfieldID g_c642_mag_x;
static jfieldID g_c642_mag_y;
static jfieldID g_c642_mag_z;
static jfieldID g_c642_omega_x0;
static jfieldID g_c642_omega_y0;
static jfieldID g_c642_omega_z0;
static jfieldID g_c642_acc_x;
static jfieldID g_c642_acc_y;
static jfieldID g_c642_acc_z;
static jfieldID g_c642_vx;
static jfieldID g_c642_vy;
static jfieldID g_c642_vz;
static jfieldID g_c642_rx;
static jfieldID g_c642_ry;
static jfieldID g_c642_rz;
static jfieldID g_c642_temperature; // array
static jfieldID g_c642_device_motion_status;
static jfieldID g_c642_diagnostic_flag;
static jfieldID g_c642_reserved; // array
static jfieldID g_c642_c;
static jfieldID g_c642_barometric_pressure;

static void init_c642_fields(JNIEnv *env, jobject outObj)
{
    if (g_c642_inited) return;

    jclass cls = (*env)->GetObjectClass(env, outObj);
    if (!cls) return;

    g_c642_type = (*env)->GetFieldID(env, cls, "type", "B");
    if (!g_c642_type) return;
    g_c642_time = (*env)->GetFieldID(env, cls, "time", "J");
    if (!g_c642_time) return;
    g_c642_ax0 = (*env)->GetFieldID(env, cls, "ax0", "F");
    if (!g_c642_ax0) return;
    g_c642_ay0 = (*env)->GetFieldID(env, cls, "ay0", "F");
    if (!g_c642_ay0) return;
    g_c642_az0 = (*env)->GetFieldID(env, cls, "az0", "F");
    if (!g_c642_az0) return;
    g_c642_gx0 = (*env)->GetFieldID(env, cls, "gx0", "F");
    if (!g_c642_gx0) return;
    g_c642_gy0 = (*env)->GetFieldID(env, cls, "gy0", "F");
    if (!g_c642_gy0) return;
    g_c642_gz0 = (*env)->GetFieldID(env, cls, "gz0", "F");
    if (!g_c642_gz0) return;
    g_c642_ax1 = (*env)->GetFieldID(env, cls, "ax1", "F");
    if (!g_c642_ax1) return;
    g_c642_ay1 = (*env)->GetFieldID(env, cls, "ay1", "F");
    if (!g_c642_ay1) return;
    g_c642_az1 = (*env)->GetFieldID(env, cls, "az1", "F");
    if (!g_c642_az1) return;
    g_c642_gx1 = (*env)->GetFieldID(env, cls, "gx1", "F");
    if (!g_c642_gx1) return;
    g_c642_gy1 = (*env)->GetFieldID(env, cls, "gy1", "F");
    if (!g_c642_gy1) return;
    g_c642_gz1 = (*env)->GetFieldID(env, cls, "gz1", "F");
    if (!g_c642_gz1) return;
    g_c642_ax2 = (*env)->GetFieldID(env, cls, "ax2", "F");
    if (!g_c642_ax2) return;
    g_c642_ay2 = (*env)->GetFieldID(env, cls, "ay2", "F");
    if (!g_c642_ay2) return;
    g_c642_az2 = (*env)->GetFieldID(env, cls, "az2", "F");
    if (!g_c642_az2) return;
    g_c642_gx2 = (*env)->GetFieldID(env, cls, "gx2", "F");
    if (!g_c642_gx2) return;
    g_c642_gy2 = (*env)->GetFieldID(env, cls, "gy2", "F");
    if (!g_c642_gy2) return;
    g_c642_gz2 = (*env)->GetFieldID(env, cls, "gz2", "F");
    if (!g_c642_gz2) return;
    g_c642_q0 = (*env)->GetFieldID(env, cls, "q0", "F");
    if (!g_c642_q0) return;
    g_c642_q1 = (*env)->GetFieldID(env, cls, "q1", "F");
    if (!g_c642_q1) return;
    g_c642_q2 = (*env)->GetFieldID(env, cls, "q2", "F");
    if (!g_c642_q2) return;
    g_c642_q3 = (*env)->GetFieldID(env, cls, "q3", "F");
    if (!g_c642_q3) return;
    g_c642_mag_x = (*env)->GetFieldID(env, cls, "mag_x", "F");
    if (!g_c642_mag_x) return;
    g_c642_mag_y = (*env)->GetFieldID(env, cls, "mag_y", "F");
    if (!g_c642_mag_y) return;
    g_c642_mag_z = (*env)->GetFieldID(env, cls, "mag_z", "F");
    if (!g_c642_mag_z) return;
    g_c642_omega_x0 = (*env)->GetFieldID(env, cls, "omega_x0", "F");
    if (!g_c642_omega_x0) return;
    g_c642_omega_y0 = (*env)->GetFieldID(env, cls, "omega_y0", "F");
    if (!g_c642_omega_y0) return;
    g_c642_omega_z0 = (*env)->GetFieldID(env, cls, "omega_z0", "F");
    if (!g_c642_omega_z0) return;
    g_c642_acc_x = (*env)->GetFieldID(env, cls, "acc_x", "F");
    if (!g_c642_acc_x) return;
    g_c642_acc_y = (*env)->GetFieldID(env, cls, "acc_y", "F");
    if (!g_c642_acc_y) return;
    g_c642_acc_z = (*env)->GetFieldID(env, cls, "acc_z", "F");
    if (!g_c642_acc_z) return;
    g_c642_vx = (*env)->GetFieldID(env, cls, "vx", "F");
    if (!g_c642_vx) return;
    g_c642_vy = (*env)->GetFieldID(env, cls, "vy", "F");
    if (!g_c642_vy) return;
    g_c642_vz = (*env)->GetFieldID(env, cls, "vz", "F");
    if (!g_c642_vz) return;
    g_c642_rx = (*env)->GetFieldID(env, cls, "rx", "D");
    if (!g_c642_rx) return;
    g_c642_ry = (*env)->GetFieldID(env, cls, "ry", "D");
    if (!g_c642_ry) return;
    g_c642_rz = (*env)->GetFieldID(env, cls, "rz", "D");
    if (!g_c642_rz) return;
    g_c642_temperature = (*env)->GetFieldID(env, cls, "temperature", "[S");
    g_c642_device_motion_status = (*env)->GetFieldID(env, cls, "device_motion_status", "B");
    if (!g_c642_device_motion_status) return;
    g_c642_diagnostic_flag = (*env)->GetFieldID(env, cls, "diagnostic_flag", "B");
    if (!g_c642_diagnostic_flag) return;
    g_c642_reserved = (*env)->GetFieldID(env, cls, "reserved", "[B");
    g_c642_c = (*env)->GetFieldID(env, cls, "c", "B");
    if (!g_c642_c) return;
    g_c642_barometric_pressure = (*env)->GetFieldID(env, cls, "barometric_pressure", "F");
    if (!g_c642_barometric_pressure) return;

    g_c642_inited = JNI_TRUE;
}

static void fill_c642(JNIEnv *env, jobject outObj, const fs_imu_composite_packet_64_2_t *src)
{
    if (!g_c642_inited) init_c642_fields(env, outObj);

    (*env)->SetByteField(env, outObj, g_c642_type, (jbyte)src->type);
    (*env)->SetLongField(env, outObj, g_c642_time, (jlong)src->time);
    (*env)->SetFloatField(env, outObj, g_c642_ax0, src->ax0);
    (*env)->SetFloatField(env, outObj, g_c642_ay0, src->ay0);
    (*env)->SetFloatField(env, outObj, g_c642_az0, src->az0);
    (*env)->SetFloatField(env, outObj, g_c642_gx0, src->gx0);
    (*env)->SetFloatField(env, outObj, g_c642_gy0, src->gy0);
    (*env)->SetFloatField(env, outObj, g_c642_gz0, src->gz0);
    (*env)->SetFloatField(env, outObj, g_c642_ax1, src->ax1);
    (*env)->SetFloatField(env, outObj, g_c642_ay1, src->ay1);
    (*env)->SetFloatField(env, outObj, g_c642_az1, src->az1);
    (*env)->SetFloatField(env, outObj, g_c642_gx1, src->gx1);
    (*env)->SetFloatField(env, outObj, g_c642_gy1, src->gy1);
    (*env)->SetFloatField(env, outObj, g_c642_gz1, src->gz1);
    (*env)->SetFloatField(env, outObj, g_c642_ax2, src->ax2);
    (*env)->SetFloatField(env, outObj, g_c642_ay2, src->ay2);
    (*env)->SetFloatField(env, outObj, g_c642_az2, src->az2);
    (*env)->SetFloatField(env, outObj, g_c642_gx2, src->gx2);
    (*env)->SetFloatField(env, outObj, g_c642_gy2, src->gy2);
    (*env)->SetFloatField(env, outObj, g_c642_gz2, src->gz2);
    (*env)->SetFloatField(env, outObj, g_c642_q0, src->q0);
    (*env)->SetFloatField(env, outObj, g_c642_q1, src->q1);
    (*env)->SetFloatField(env, outObj, g_c642_q2, src->q2);
    (*env)->SetFloatField(env, outObj, g_c642_q3, src->q3);
    (*env)->SetFloatField(env, outObj, g_c642_mag_x, src->mag_x);
    (*env)->SetFloatField(env, outObj, g_c642_mag_y, src->mag_y);
    (*env)->SetFloatField(env, outObj, g_c642_mag_z, src->mag_z);
    (*env)->SetFloatField(env, outObj, g_c642_omega_x0, src->omega_x0);
    (*env)->SetFloatField(env, outObj, g_c642_omega_y0, src->omega_y0);
    (*env)->SetFloatField(env, outObj, g_c642_omega_z0, src->omega_z0);
    (*env)->SetFloatField(env, outObj, g_c642_acc_x, src->acc_x);
    (*env)->SetFloatField(env, outObj, g_c642_acc_y, src->acc_y);
    (*env)->SetFloatField(env, outObj, g_c642_acc_z, src->acc_z);
    (*env)->SetFloatField(env, outObj, g_c642_vx, src->vx);
    (*env)->SetFloatField(env, outObj, g_c642_vy, src->vy);
    (*env)->SetFloatField(env, outObj, g_c642_vz, src->vz);
    (*env)->SetDoubleField(env, outObj, g_c642_rx, src->rx);
    (*env)->SetDoubleField(env, outObj, g_c642_ry, src->ry);
    (*env)->SetDoubleField(env, outObj, g_c642_rz, src->rz);
    (*env)->SetByteField(env, outObj, g_c642_device_motion_status, (jbyte)src->device_motion_status);
    (*env)->SetByteField(env, outObj, g_c642_diagnostic_flag, (jbyte)src->diagnostic_flag);
    (*env)->SetByteField(env, outObj, g_c642_c, (jbyte)src->c);
    (*env)->SetFloatField(env, outObj, g_c642_barometric_pressure, src->barometric_pressure);

    jshortArray arr_temperature = (jshortArray)(*env)->GetObjectField(env, outObj, g_c642_temperature);
    if (arr_temperature) {
        jshort vals_temperature[3] = { src->temperature[0], src->temperature[1], src->temperature[2] };
        (*env)->SetShortArrayRegion(env, arr_temperature, 0, 3, vals_temperature);
    }
    jbyteArray arr_reserved = (jbyteArray)(*env)->GetObjectField(env, outObj, g_c642_reserved);
    if (arr_reserved) {
        jbyte vals_reserved[3] = { src->reserved[0], src->reserved[1], src->reserved[2] };
        (*env)->SetByteArrayRegion(env, arr_reserved, 0, 3, vals_reserved);
    }
}


/* ---------- Union fill ---------- */

/* Field IDs of the six member objects inside a Java FSPacketUnion, plus the raw byte buffer.
 * Cached on first use. */
static jboolean g_union_inited = JNI_FALSE;
static jfieldID g_union_composite;
static jfieldID g_union_regular;
static jfieldID g_union_composite2;
static jfieldID g_union_composite64;
static jfieldID g_union_regular64;
static jfieldID g_union_composite64_2;
static jfieldID g_union_raw;

static jboolean init_union_fields(JNIEnv *env, jobject unionObj)
{
    if (g_union_inited) return JNI_TRUE;

    jclass cls = (*env)->GetObjectClass(env, unionObj);
    if (!cls) return JNI_FALSE;

    g_union_composite = (*env)->GetFieldID(env, cls, "composite", "Lcom/trifecta/FSPacketUnion$Composite;");
    g_union_regular = (*env)->GetFieldID(env, cls, "regular", "Lcom/trifecta/FSPacketUnion$Regular;");
    g_union_composite2 = (*env)->GetFieldID(env, cls, "composite2", "Lcom/trifecta/FSPacketUnion$Composite2;");
    g_union_composite64 = (*env)->GetFieldID(env, cls, "composite64", "Lcom/trifecta/FSPacketUnion$Composite64;");
    g_union_regular64 = (*env)->GetFieldID(env, cls, "regular64", "Lcom/trifecta/FSPacketUnion$Regular64;");
    g_union_composite64_2 = (*env)->GetFieldID(env, cls, "composite64_2", "Lcom/trifecta/FSPacketUnion$Composite64_2;");
    g_union_raw = (*env)->GetFieldID(env, cls, "raw", "[B");

    if (!g_union_composite || !g_union_regular || !g_union_composite2 ||
        !g_union_composite64 || !g_union_regular64 || !g_union_composite64_2 || !g_union_raw)
        return JNI_FALSE;

    g_union_inited = JNI_TRUE;
    return JNI_TRUE;
}

/* Fills all six members of the Java union mirror from one C union.
 *
 * Every layout stores the same discriminant in its first byte, so the Java side decodes the
 * live family from the type field via FSPacketUnion.getLiveMember(). The other members are
 * populated from the same bytes as well, which means a caller that ignores the type byte gets
 * a plausible-looking but wrong reading rather than an error. Prefer the per-family unpack
 * entry points when the family is already known: they fill one member instead of six.
 */
void fs_jni_fill_packet_union(JNIEnv *env, jobject unionObj, const fs_packet_union_t *src)
{
    if (!unionObj || !src) return;
    if (!init_union_fields(env, unionObj)) return;

    jobject composite = (*env)->GetObjectField(env, unionObj, g_union_composite);
    jobject regular = (*env)->GetObjectField(env, unionObj, g_union_regular);
    jobject composite2 = (*env)->GetObjectField(env, unionObj, g_union_composite2);
    jobject composite64 = (*env)->GetObjectField(env, unionObj, g_union_composite64);
    jobject regular64 = (*env)->GetObjectField(env, unionObj, g_union_regular64);
    jobject composite64_2 = (*env)->GetObjectField(env, unionObj, g_union_composite64_2);

    if (composite) fill_composite_packet(env, composite, &src->composite);
    if (regular) fill_regular_packet(env, regular, &src->regular);
    if (composite2) fill_composite2_packet(env, composite2, &src->composite2);
    if (composite64) fill_comp64(env, composite64, &src->composite64);
    if (regular64) fill_reg64(env, regular64, &src->regular64);
    if (composite64_2) fill_c642(env, composite64_2, &src->composite64_2);

    /* Keep a byte-exact copy alongside the structured members so the packet can be handed back
     * to the C helpers without rebuilding the packed layouts field by field. */
    jbyteArray raw = (jbyteArray)(*env)->GetObjectField(env, unionObj, g_union_raw);
    if (raw && (*env)->GetArrayLength(env, raw) == (jsize)sizeof(fs_packet_union_t))
        (*env)->SetByteArrayRegion(env, raw, 0, (jsize)sizeof(fs_packet_union_t), (const jbyte *)src);
}

jboolean fs_jni_reconstruct_union(JNIEnv *env, jobject unionObj, fs_packet_union_t *out)
{
    if (!unionObj || !out) return JNI_FALSE;

    memset(out, 0, sizeof(*out));

    if (!init_union_fields(env, unionObj)) return JNI_FALSE;

    jbyteArray raw = (jbyteArray)(*env)->GetObjectField(env, unionObj, g_union_raw);
    if (!raw) return JNI_FALSE;

    if ((*env)->GetArrayLength(env, raw) != (jsize)sizeof(fs_packet_union_t))
        return JNI_FALSE;

    (*env)->GetByteArrayRegion(env, raw, 0, (jsize)sizeof(fs_packet_union_t), (jbyte *)out);
    return JNI_TRUE;
}

/* ---------- JNI entry points ---------- */

/* The device handle is an fs_device_info_t* carried as a long, matching the C# binding. */

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1raw_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;

    fs_packet_union_t packet;
    jint rc = fs_get_raw_packet(dev, &packet);
    if (rc == 0)
        fs_jni_fill_packet_union(env, outObj, &packet);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1get_1raw_1packet_1from_1queue(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj, jint pos)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;

    fs_packet_union_t packet;
    jint rc = fs_get_raw_packet_from_queue(dev, &packet, (int)pos);
    if (rc == 0)
        fs_jni_fill_packet_union(env, outObj, &packet);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_fs_1pop_1raw_1packet_1from_1queue(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;

    fs_packet_union_t packet;
    jint rc = fs_pop_raw_packet_from_queue(dev, &packet);
    if (rc == 0)
        fs_jni_fill_packet_union(env, outObj, &packet);
    return rc;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1regular_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_regular_packet(env, outObj, &dev->last_received_packet.regular);
    return 0;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1composite_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_composite_packet(env, outObj, &dev->last_received_packet.composite);
    return 0;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1composite2_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_composite2_packet(env, outObj, &dev->last_received_packet.composite2);
    return 0;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1composite64_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_comp64(env, outObj, &dev->last_received_packet.composite64);
    return 0;
}

JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1regular64_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_reg64(env, outObj, &dev->last_received_packet.regular64);
    return 0;
}

/* Note the JNI name escaping: the Java method is unpack_composite64_2_packet, and each
 * underscore in it becomes _1, so the "64_2" shows up here as "64_12". */
JNIEXPORT jint JNICALL
Java_com_trifecta_TrifectaAPI_unpack_1composite64_12_1packet(JNIEnv *env, jclass clazz, jlong devPtr, jobject outObj)
{
    fs_device_info_t *dev = (fs_device_info_t *)(intptr_t)devPtr;
    if (!dev || !outObj) return -1;
    fill_c642(env, outObj, &dev->last_received_packet.composite64_2);
    return 0;
}
