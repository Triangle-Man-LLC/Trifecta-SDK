/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_DEFS_I2C_H
#define TRIFECTA_DEFS_I2C_H

/// @file FS_Trifecta_Defs_I2C.h
/// Constants for driving a Trifecta device over I2C.
///
/// @note Role inversion.
/// Every other transport in this driver is client-side against a passive device. I2C is
/// not: the firmware acts as an I2C *slave* and this driver acts as the bus *master*.
/// The master therefore owns the clock and initiates every transaction, and the device
/// can never send anything to us unprompted. All telemetry here is pull-based, which is
/// the opposite of the serial and TCP paths where the device pushes packets at us.

/// @brief Default 7-bit slave address of a Trifecta device in I2C mode.
///
/// Must match the firmware's I2C_1_ADDR_DEFAULT. Note that the Linux and Android
/// backends want an unshifted 7-bit address (ioctl I2C_SLAVE takes 7 bits directly),
/// whereas ESP-IDF and STM32 want the address already shifted left by one. Convert at
/// the backend boundary; do not store a shifted value here.
#define FS_TRIFECTA_I2C_DEFAULT_ADDRESS 67

/// @brief I2C bus clock speed in Hz.
///
/// The firmware's slave runs at 400 kHz (Fast Mode). Both sides must agree; the master
/// cannot clock faster than the slave is configured for, and a mismatch shows up as
/// corruption rather than a clean failure.
#define FS_TRIFECTA_I2C_DEFAULT_CLOCK_HZ 400000

/// @brief Timeout for a single I2C transaction, in microseconds.
///
/// I2C clock-stretching lets a slave hold SCL low indefinitely while it prepares data.
/// The firmware stretches only for the duration of a sample, so this is generous.
#define FS_TRIFECTA_I2C_TIMEOUT_MICROS 20000

/// @brief Maximum number of I2C retries for a transaction that fails with NAK/bus error.
#define FS_TRIFECTA_I2C_MAX_RETRIES 3

/// @brief Size in bytes of one telemetry packet on the I2C wire.
///
/// I2C carries no framing: there is no start-of-packet marker, no length field, and no
/// way for a master to ask "how many bytes are pending". The firmware pushes a fixed-size
/// fs_imu_regular_packet_t into its slave TX buffer and the master must read exactly that
/// many bytes in one transaction. If the device has not posted a sample since the last
/// read, the bus returns all-ones (released SDA) and the caller must treat the read as a
/// miss rather than as data.
///
/// This is the single most important constraint of the I2C path. Do not read a variable
/// length, and do not assume a read that returns all-0xFF is valid data.
#define FS_TRIFECTA_I2C_PACKET_LENGTH 85

/// @brief How many packets the master may queue ahead before it must drain the bus.
///
/// Bounds how far the driver can fall behind the device's 100 Hz I2C output rate.
#define FS_TRIFECTA_I2C_MAX_PENDING_READS 4

/// @brief Largest command the device will accept in a single I2C transaction.
///
/// Mirrors the firmware's command buffer (MAX_SERIAL_DATA_LENGTH, which is
/// FS_MAX_DATA_LENGTH). The driver's own FS_MAX_CMD_LENGTH is deliberately the larger of
/// the two; a command that fits the serial path may not fit I2C.
#define FS_TRIFECTA_I2C_MAX_COMMAND_LENGTH 512

/// @brief Default bus path on platforms that name their I2C adapters by device node.
///
/// Only used by the Linux and Android backends. ESP-IDF and STM32 address controllers by
/// number instead, and Windows has no I2C master at all.
#define FS_TRIFECTA_I2C_DEFAULT_BUS_PATH "/dev/i2c-1"

/// @brief Number of I2C controller instances the firmware exposes, used as a sanity bound.
#define FS_TRIFECTA_I2C_MAX_BUSES 2

#endif // TRIFECTA_DEFS_I2C_H