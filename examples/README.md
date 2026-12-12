# Examples #

This folder contains small, self-contained programs demonstrating the common
usage patterns of the Trifecta driver API:

| Example                   | Description                                                                  |
| ------------------------- | ---------------------------------------------------------------------------- |
| `example_device_scan`     | Discovers devices over UDP broadcast and the local serial bus.               |
| `example_device_stream`   | Connects to a device, streams data, and prints orientation/motion/GNSS.      |
| `example_device_config`   | Demonstrates device configuration (name, Wi-Fi, ports, baudrate, etc.).      |
| `example_replay`          | Replays a CSV file recorded by the saver, without any hardware attached.     |
| `example_save`            | Records live device data to CSV files.                                        |

The exported API (`FS_Trifecta.h`) is abstracted over the platform, so the
same sources build unmodified on every host platform (Linux and Windows).
On embedded platforms (ESP-IDF, STM32), the same call sequence applies, but
the transport handle you pass to `fs_initialize_serial()` is a peripheral
handle (UART/I2C/SPI/CAN) instead of a device path.

Language bindings (C#, Java) follow the same flow, except they use the
`fs_export_allocate_*()` / `fs_export_free_*()` handle pairs instead of
statically allocating device handles. Native C/C++ code should prefer
static allocation, as demonstrated here.

## Building ##

From this folder:

```sh
mkdir build && cd build
cmake ..
cmake --build .
```

Or from the repository root, the same applies:

```sh
mkdir -p build && cd build
cmake -S examples -B . -B . # (or add_subdirectory from a parent project)
```

The replay example copies the CSV fixtures from `tests/test_resources/`
into the build directory, so it can be run immediately:

```sh
./example_replay test_resources/OLD_FORMAT.csv
```

## Running against hardware ##

Most examples accept an optional connection argument:

```sh
./example_device_stream 192.168.1.50      # networked device (UDP)
./example_device_stream /dev/ttyACM0      # serial device (Linux)
./example_device_stream COM3              # serial device (Windows)
./example_device_stream                   # auto-discover the first device on the network
```

`example_device_scan` requires no arguments and is safe to run without any
hardware attached.
