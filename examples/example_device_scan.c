/// Example: device discovery
/// Demonstrates how to enumerate Trifecta devices on the network (via UDP
/// broadcast) and on the local serial bus. Safe to run without hardware.

#include <stdio.h>

#include "FS_Trifecta.h"

int main()
{
    // -- Network discovery ----------------------------------------------------
    // Listens for UDP broadcasts from devices for the indicated timeout.
    // Only one thread should call this at a time (see FS_Trifecta.h).
    char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_MAX_IP_ADDRESS_LENGTH];
    ssize_t network_count = fs_obtain_network_devices_list(ip_addr_list, 1000000);

    if (network_count < 0)
    {
        printf("[scan] Network scan failed with error %zd\n", network_count);
    }
    else
    {
        printf("[scan] Discovered %zd device(s) on the network:\n", network_count);
        for (ssize_t i = 0; i < network_count; i++)
            printf("  [%zd] %s\n", i, ip_addr_list[i]);
    }

    // -- Serial discovery -----------------------------------------------------
    // On Linux, scans for "/dev/ttyACM*" and "/dev/ttyUSB*".
    // On Windows, scans for "COM*". Scanning can be slow, so use a generous
    // timeout (here: 1 second).
    char device_path_list[FS_MAX_NUMBER_DEVICES][FS_MAX_DEVICE_PATH_LENGTH];
    ssize_t serial_count = fs_obtain_serial_devices_list(device_path_list, 1000000);

    if (serial_count < 0)
    {
        printf("[scan] Serial scan failed with error %zd\n", serial_count);
    }
    else
    {
        printf("[scan] Discovered %zd serial device(s):\n", serial_count);
        for (ssize_t i = 0; i < serial_count; i++)
            printf("  [%zd] %s\n", i, device_path_list[i]);
    }

    return 0;
}
