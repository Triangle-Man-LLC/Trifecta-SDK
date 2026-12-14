/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_IDF_COMPAT_H
#define TRIFECTA_IDF_COMPAT_H

/// @file FS_Trifecta_Idf_Compat.h
/// Compile-time selection between ESP-IDF driver API generations.
///
/// ESP-IDF 5.x and 6.x do not agree on how the I2C master is driven, and the split is not a
/// deprecation warning - the two APIs are different shapes of object:
///
///   - 5.x legacy: `driver/i2c.h`, a cmd-link API. Configure a port, install a driver on it,
///     then hand-build a transaction out of start/write/read/stop commands.
///   - 5.x+ new:   `driver/i2c_master.h`, a bus/device API. Create a bus, add a device to it,
///     then call transmit/receive against that device handle.
///
/// 6.x removes the legacy `driver` component outright, so `driver/i2c.h` does not exist there
/// and only the second form can compile. 5.x has both, and this driver deliberately keeps using
/// the legacy form on 5.x because it distinguishes a NAK from a bus timeout - see
/// FS_Trifecta_Interfaces_I2C.c for why that distinction matters and what it costs on 6.x.
///
/// @note Why the version macro rather than __has_include("driver/i2c.h").
/// Header visibility is a property of the component's REQUIRES list, not of the SDK version, so
/// a __has_include probe would report "absent" on 5.x for any build that forgot to require
/// `driver` - turning a build-configuration mistake into a silent fallback to the other API.
/// Keying off ESP_IDF_VERSION_MAJOR makes the two failures distinguishable: a missing `driver`
/// requirement stays a hard error on 5.x, which is what we want.

/// @brief 1 when the legacy cmd-link I2C driver (driver/i2c.h) is the backend to use.
///
/// Set for ESP-IDF 5.x, where the `driver` component still ships it. Clear on 6.x, where the
/// component is gone and the bus/device API in driver/i2c_master.h is the only option.
///
/// @note cmake/platform_espidf.cmake has to agree with this. It requests the `driver` component
/// under a matching IDF_VERSION_MAJOR guard, because that is what puts driver/i2c.h on the
/// include path. Change one and you must change the other.
#include "esp_idf_version.h"

#if ESP_IDF_VERSION_MAJOR < 6
#define FS_TRIFECTA_IDF_LEGACY_I2C 1
#else
#define FS_TRIFECTA_IDF_LEGACY_I2C 0
#endif

/// @brief 1 when the SPI master backend must use the legacy driver.
///
/// No backend in this driver uses SPI yet - esp-idf/FS_Trifecta_Interfaces_Serial.c only has
/// TODO stubs for the SPI modes - so this currently selects nothing and is defined here so the
/// I2C and SPI ports stay symmetric once SPI lands. Do not read a guarantee into it: the SPI
/// master API (driver/spi_master.h) has not been audited across the 5.x/6.x boundary, and
/// unlike driver/i2c.h it is not known to move.
///
/// @note cmake/platform_espidf.cmake requests `esp_driver_spi` unconditionally, which is correct
/// for both generations, so this macro has no CMake counterpart to keep in sync.
#if ESP_IDF_VERSION_MAJOR < 6
#define FS_TRIFECTA_IDF_LEGACY_SPI 1
#else
#define FS_TRIFECTA_IDF_LEGACY_SPI 0
#endif

#endif // TRIFECTA_IDF_COMPAT_H

