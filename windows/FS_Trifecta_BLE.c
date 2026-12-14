/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/// Windows BLE backend, implemented against the WinRT GATT client API.
///
/// @file
/// @brief Supplies the fs_*ble* backend symbols for Windows desktop.
///
/// This file is deliberately C, not C++. Two things made that possible and worth the effort:
///
///   - The Windows SDK ships MIDL-generated *C* headers for the WinRT device APIs under
///     <SDK>/Include/<version>/winrt/ - not cppwinrt/, which is C++ only, and not um/, which has
///     none of these APIs. Those headers give real C vtables, C IIDs and C forms of the generic
///     interfaces, including the event handlers. So the whole stack is reachable from C without
///     hand-declaring interfaces or changing language.
///   - The legacy pure-C BLE API (bluetoothleapis.h) is *not* an option. In current SDKs only the
///     BluetoothGATT* helpers survive; BluetoothLeOpen, BluetoothLeScan and BluetoothLeConnectAsync
///     are gone, so there is no way to open a radio or connect a device through it.
///
/// The cost of staying in C is manual COM: reference counting, HSTRINGs, and bridging an
/// asynchronous API onto a synchronous backend contract. Each of those is handled in one place
/// (release_com, await_async, activate_instance) rather than scattered through the call sites.
///
/// @note MSVC only.
/// The MIDL headers above ship with the Windows SDK but not with the MinGW-w64 distribution, so
/// this file cannot be built by toolchain_mingw.cmake. cmake/platform_windows.cmake must keep
/// FS_Trifecta_Interfaces_Unsupported_BLE.c on the MinGW path, or the two will collide.
///
/// @note ATT MTU cannot be controlled from here.
/// WinRT negotiates the ATT MTU inside the OS and gives a GATT client no setter and no getter.
/// MaxPduSize exists only on GattServer (the opposite role) and MaxNotificationSize only on
/// GattSubscribedClient, which is a server-side observer. The firmware refuses to notify unless the
/// peer MTU is at least FS_TRIFECTA_BLE_REQUESTED_MTU, because it does not fragment its composite
/// packet, so the negotiated value is recorded as an assumption rather than a measurement.
/// See FS_BLE_WINRT_ASSUMED_MTU below.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <objbase.h>
#include <roapi.h>
#include <winstring.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "FS_Trifecta.h"
#include "FS_Trifecta_Defs_BLE.h"
#include "FS_Trifecta_Interfaces.h"

/// The MIDL C projection headers. These must come after windows.h and the driver headers.
#include <asyncinfo.h>
#include <windows.devices.bluetooth.h>
#include <windows.devices.bluetooth.advertisement.h>
#include <windows.devices.bluetooth.genericattributeprofile.h>
#include <windows.storage.streams.h>

/// @brief The Trifecta service UUID in 128-bit form, matching BLE_TRIFECTA_UUID in the firmware.
static const GUID FS_BLE_WINRT_SERVICE_UUID = {
    0x6767, 0x0000, 0x1000,
    {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};

/// @brief What this backend records as the negotiated ATT MTU.
///
/// WinRT will not tell a GATT client what MTU it negotiated, and will not let a client request a
/// particular one. The firmware is built with CONFIG_BT_NIMBLE_ATT_PREFERRED_MTU=256, so a healthy
/// Windows connection is expected to settle at or above that. Recording the requested figure keeps
/// fs_ble_mtu_sufficient() true and telemetry flowing; if the real negotiated MTU is smaller the
/// firmware's own guard refuses to notify and the reason shows up in the device log rather than
/// being silent.
#define FS_BLE_WINRT_ASSUMED_MTU FS_TRIFECTA_BLE_REQUESTED_MTU

/// @brief Telemetry arrives at roughly 200 Hz with 145-byte packets, so this holds about 160 ms of
/// buffer. Deep enough to ride out a scheduling hiccup, shallow enough that a stalled consumer
/// drops old data instead of growing without bound.
#define FS_BLE_WINRT_RX_SLOTS 32

/// @brief Ceiling for a single WinRT operation when the caller supplies no timeout.
#define FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS 10000

/// @brief Poll interval while waiting for an async operation to finish.
#define FS_BLE_WINRT_POLL_INTERVAL_MS 2

/// Short aliases. The generated names are long enough that using them inline obscures the code.
typedef __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice ble_device_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice3 ble_device3_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceService ble_service_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristic ble_char_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattValueChangedEventArgs ble_value_changed_t;
typedef __x_ABI_CWindows_CStorage_CStreams_CIBuffer ble_buffer_t;
typedef __x_ABI_CWindows_CStorage_CStreams_CIDataWriter ble_writer_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher ble_watcher_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisement ble_advertisement_t;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcherReceivedEventArgs ble_received_args_t;

/// @brief The telemetry notification handler interface. Declared by the SDK, implemented here.
typedef __FITypedEventHandler_2_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic_Windows__CDevices__CBluetooth__CGattValueChangedEventArgs ble_notify_handler_t;
typedef struct __FITypedEventHandler_2_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic_Windows__CDevices__CBluetooth__CGattValueChangedEventArgsVtbl ble_notify_handler_vtbl_t;

/// @brief The scan callback interface. Declared by the SDK, implemented here.
typedef __FITypedEventHandler_2_Windows__CDevices__CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Windows__CDevices__CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcherReceivedEventArgs ble_scan_handler_t;
typedef struct __FITypedEventHandler_2_Windows__CDevices__CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Windows__CDevices__CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcherReceivedEventArgsVtbl ble_scan_handler_vtbl_t;

/// @brief The one interface declared by hand in this file.
///
/// Microsoft ships IBufferByteAccess only inside the C++ block of robuffer.h, so a C caller has to
/// declare it. That is a deliberate narrow exception: it is a single virtual method, frozen since
/// Windows 8, and every GATT interface used here comes from the SDK instead.
DEFINE_GUID(IID_IBufferByteAccess,
            0x905a0fef, 0xbc53, 0x11df, 0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda);

typedef struct ble_buffer_byte_access ble_buffer_byte_access_t;

typedef struct ble_buffer_byte_access_vtbl
{
    BEGIN_INTERFACE
    HRESULT(STDMETHODCALLTYPE *QueryInterface)(ble_buffer_byte_access_t *This, REFIID riid, void **ppvObject);
    ULONG(STDMETHODCALLTYPE *AddRef)(ble_buffer_byte_access_t *This);
    ULONG(STDMETHODCALLTYPE *Release)(ble_buffer_byte_access_t *This);
    HRESULT(STDMETHODCALLTYPE *Buffer)(ble_buffer_byte_access_t *This, BYTE **value);
    END_INTERFACE
} ble_buffer_byte_access_vtbl_t;

interface ble_buffer_byte_access
{
    CONST_VTBL struct ble_buffer_byte_access_vtbl *lpVtbl;
};

/// @brief One received telemetry packet.
typedef struct ble_rx_slot
{
    uint8_t data[FS_MAX_DATA_LENGTH];
    uint32_t length;
} ble_rx_slot_t;

/// @brief Per-connection state, stored in the device's opaque fs_ble_handle_t.
typedef struct ble_winrt_connection
{
    /// COM objects owned by this connection. All NULL until acquired.
    ble_device_t *device;
    ble_service_t *service;
    ble_char_t *telemetry;
    ble_char_t *commands;
    ble_char_t *informational;

    /// The notification handler. A reference is held while the event is registered so the object
    /// outlives the call that registered it.
    ble_notify_handler_t *handler;
    EventRegistrationToken value_changed_cookie;
    BOOL event_registered;

    /// Ring buffer. The notification callback runs on a WinRT thread pool thread and must never
    /// block, so a full queue drops the oldest packet rather than waiting for the consumer.
    CRITICAL_SECTION rx_lock;
    HANDLE rx_event;
    ble_rx_slot_t slots[FS_BLE_WINRT_RX_SLOTS];
    uint32_t rx_head;
    uint32_t rx_count;

    /// Set once the COM pointers have been released, so teardown is idempotent.
    BOOL torn_down;
} ble_winrt_connection_t;

/// @brief State for one scan, owned by fs_ble_scan_for_devices and filled by the callback.
typedef struct ble_scan_state
{
    CRITICAL_SECTION lock;
    char addresses[FS_MAX_NUMBER_DEVICES][FS_TRIFECTA_BLE_ADDR_STR_LENGTH];
    int count;
    int capacity;
} ble_scan_state_t;

// ---------------------------------------------------------------------------------------------
// COM plumbing
// ---------------------------------------------------------------------------------------------

/// @brief Releases a COM pointer and clears it, so a double release cannot happen.
static void release_com(void **pointer)
{
    if (pointer == NULL || *pointer == NULL)
    {
        return;
    }

    IUnknown *unknown = (IUnknown *)*pointer;
    *pointer = NULL;
    IUnknown_Release(unknown);
}

/// @brief Puts the calling thread into a multi-threaded apartment.
///
/// WinRT requires an apartment before any of its APIs are called. RPC_E_CHANGED_MODE means the host
/// process already initialised this thread differently, such as as an STA; the projection will use
/// whatever apartment is present, so only a genuine failure is fatal.
///
/// @return S_OK if usable, otherwise the failing HRESULT.
static HRESULT ensure_apartment(void)
{
    HRESULT hr = RoInitialize(RO_INIT_MULTITHREADED);

    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
    {
        return hr;
    }

    return S_OK;
}

/// @brief Activates a WinRT runtime class and queries it for an interface.
///
/// @param class_name The runtime class, e.g. L"Windows.Devices.Bluetooth.BluetoothLEDevice".
/// @param iid The interface to query for.
/// @param result Receives a new reference, or NULL on failure.
/// @return S_OK on success.
static HRESULT activate_instance(const WCHAR *class_name, REFIID iid, void **result)
{
    IInspectable *instance = NULL;
    HSTRING class_id = NULL;
    HRESULT hr;

    if (class_name == NULL || result == NULL)
    {
        return E_POINTER;
    }

    *result = NULL;

    hr = WindowsCreateString(class_name, (UINT32)wcslen(class_name), &class_id);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = RoActivateInstance(class_id, &instance);
    WindowsDeleteString(class_id);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = IUnknown_QueryInterface(instance, iid, result);
    IUnknown_Release(instance);
    return hr;
}

/// @brief Obtains a statics interface for a WinRT runtime class.
///
/// Static methods such as FromBluetoothAddressAsync live on the class's statics interface rather
/// than on an instance, so they are reached through the activation factory.
///
/// @return S_OK on success, with a new reference in *statics_interface.
static HRESULT get_statics(const WCHAR *class_name, REFIID iid, void **statics_interface)
{
    HSTRING class_id = NULL;
    HRESULT hr;

    if (class_name == NULL || statics_interface == NULL)
    {
        return E_POINTER;
    }

    *statics_interface = NULL;

    hr = WindowsCreateString(class_name, (UINT32)wcslen(class_name), &class_id);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = RoGetActivationFactory(class_id, iid, statics_interface);
    WindowsDeleteString(class_id);
    return hr;
}

/// @brief Blocks until an async operation finishes.
///
/// WinRT is asynchronous all the way down, but the backend contract is synchronous: fs_init_ble_driver
/// and friends return when they are done. Polling IAsyncInfo is used rather than a completion handler
/// because it needs no COM object of its own and cannot race - the operation is finished or it is not.
///
/// @param operation The IAsyncAction or IAsyncOperation to wait on.
/// @param timeout_ms Ceiling for the wait; zero selects the default.
/// @return The operation's own error code when it completed, otherwise the failure that stopped us.
static HRESULT await_async(IUnknown *operation, DWORD timeout_ms)
{
    IAsyncInfo *info = NULL;
    AsyncStatus status = Started;
    HRESULT error_code = E_FAIL;
    DWORD started;
    HRESULT hr;

    if (operation == NULL)
    {
        return E_POINTER;
    }

    hr = IUnknown_QueryInterface(operation, &IID_IAsyncInfo, (void **)&info);
    if (FAILED(hr))
    {
        return hr;
    }
    if (info == NULL)
    {
        return E_NOINTERFACE;
    }

    if (timeout_ms == 0)
    {
        timeout_ms = FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS;
    }

    started = GetTickCount();
    for (;;)
    {
        hr = info->lpVtbl->get_Status(info, &status);
        if (FAILED(hr))
        {
            break;
        }

        if (status == Completed || status == Error || status == Canceled)
        {
            break;
        }

        /// Subtraction, not comparison, so this survives GetTickCount wrapping.
        if ((int)(GetTickCount() - started) >= (int)timeout_ms)
        {
            hr = E_UNEXPECTED;
            break;
        }

        Sleep(FS_BLE_WINRT_POLL_INTERVAL_MS);
    }

    if (SUCCEEDED(hr) && status == Completed)
    {
        info->lpVtbl->get_ErrorCode(info, &error_code);
        hr = error_code;
    }
    else if (SUCCEEDED(hr))
    {
        /// Timed out or cancelled. Best effort: ask for cancellation and let the caller decide.
        info->lpVtbl->Cancel(info);
    }

    info->lpVtbl->Release(info);
    return hr;
}

// ---------------------------------------------------------------------------------------------
// Buffers
// ---------------------------------------------------------------------------------------------

/// @brief Copies the bytes out of an IBuffer.
///
/// @param buffer Source buffer.
/// @param out Destination, or NULL to query the length only.
/// @param out_capacity Bytes available in out.
/// @param length_out Receives the buffer's full length, which may exceed out_capacity.
/// @return S_OK on success.
static HRESULT read_ibuffer(ble_buffer_t *buffer, uint8_t *out, uint32_t out_capacity, uint32_t *length_out)
{
    ble_buffer_byte_access_t *access = NULL;
    BYTE *source = NULL;
    UINT32 length = 0;
    HRESULT hr;

    if (buffer == NULL)
    {
        return E_POINTER;
    }

    hr = buffer->lpVtbl->get_Length(buffer, &length);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = IUnknown_QueryInterface((IUnknown *)buffer, &IID_IBufferByteAccess, (void **)&access);
    if (FAILED(hr))
    {
        return hr;
    }
    if (access == NULL)
    {
        return E_NOINTERFACE;
    }

    hr = access->lpVtbl->Buffer(access, &source);
    if (SUCCEEDED(hr) && out != NULL && source != NULL)
    {
        uint32_t copy = (length < out_capacity) ? length : out_capacity;
        memcpy(out, source, copy);
    }

    if (SUCCEEDED(hr) && length_out != NULL)
    {
        *length_out = length;
    }

    access->lpVtbl->Release(access);
    return hr;
}

/// @brief Wraps a byte array in an IBuffer.
///
/// WinRT's IBuffer has no constructor reachable from C, so the bytes go through a DataWriter.
/// StoreAsync must complete before DetachBuffer hands the buffer over, which is why this blocks.
///
/// @return A new reference to the buffer, or NULL on failure.
static ble_buffer_t *make_ibuffer(const uint8_t *data, uint32_t length_bytes, DWORD timeout_ms)
{
    ble_writer_t *writer = NULL;
    ble_buffer_t *buffer = NULL;
    HRESULT hr;

    if (data == NULL || length_bytes == 0)
    {
        return NULL;
    }

    hr = activate_instance(L"Windows.Storage.Streams.DataWriter", IID_PPV_ARGS(&writer));
    if (FAILED(hr) || writer == NULL)
    {
        return NULL;
    }

    hr = writer->lpVtbl->WriteBytes(writer, length_bytes, (BYTE *)data);
    if (SUCCEEDED(hr))
    {
        hr = await_async((IUnknown *)writer->lpVtbl->StoreAsync(writer), timeout_ms);
    }

    if (SUCCEEDED(hr))
    {
        hr = writer->lpVtbl->DetachBuffer(writer, &buffer);
        if (FAILED(hr))
        {
            buffer = NULL;
        }
    }

    writer->lpVtbl->Release(writer);
    return buffer;
}

// ---------------------------------------------------------------------------------------------
// Addresses and UUIDs
// ---------------------------------------------------------------------------------------------

/// @brief Parses "AA:BB:CC:DD:EE:FF" into the 64-bit integer WinRT wants.
///
/// WinRT stores the address with the first octet of the MAC in the least significant byte, which is
/// the reverse of how the string reads. Getting this backwards yields a well-formed address that
/// simply never connects, so it is worth stating rather than rediscovering.
///
/// @return S_OK on success, E_FAIL if the string is not six hex octets.
static HRESULT parse_mac_to_winrt(const char *address, uint64_t *winrt_address)
{
    unsigned int octets[6] = {0};
    int parsed;

    if (address == NULL || winrt_address == NULL)
    {
        return E_POINTER;
    }

    parsed = sscanf(address, "%x:%x:%x:%x:%x:%x",
                    &octets[0], &octets[1], &octets[2], &octets[3], &octets[4], &octets[5]);
    if (parsed != 6)
    {
        return E_FAIL;
    }

    *winrt_address = 0;
    for (int i = 0; i < 6; i++)
    {
        if (octets[i] > 0xFF)
        {
            return E_FAIL;
        }

        /// octets[0] is the first octet and belongs in the least significant byte.
        *winrt_address |= ((uint64_t)octets[5 - i]) << (8 * (UINT32)i);
    }

    return S_OK;
}

/// @brief Formats a WinRT address back into "AA:BB:CC:DD:EE:FF". Inverse of parse_mac_to_winrt.
static void format_winrt_to_mac(uint64_t winrt_address, char *out, size_t out_size)
{
    if (out == NULL || out_size == 0)
    {
        return;
    }

    out[0] = '\0';
    for (int i = 0; i < 6; i++)
    {
        unsigned int octet = (unsigned int)((winrt_address >> (8 * (UINT32)(5 - i))) & 0xFF);
        snprintf(out, out_size, (i == 0) ? "%02X" : ":%02X", octet);
    }
}

// ---------------------------------------------------------------------------------------------
// Notification handler
// ---------------------------------------------------------------------------------------------

typedef struct ble_notify_instance
{
    CONST_VTBL ble_notify_handler_vtbl_t vt;
    LONG refs;
    ble_winrt_connection_t *conn;
} ble_notify_instance_t;

static HRESULT STDMETHODCALLTYPE notify_query_interface(IUnknown *self, REFIID iid, void **out)
{
    (void)self;

    if (out == NULL)
    {
        return E_POINTER;
    }

    *out = NULL;

    if (IsEqualIID(iid, &IID_IUnknown))
    {
        *out = self;
        IUnknown_AddRef((IUnknown *)self);
        return S_OK;
    }

    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE notify_add_ref(IUnknown *self)
{
    ble_notify_instance_t *handler = (ble_notify_instance_t *)self;
    return (ULONG)InterlockedIncrement(&handler->refs);
}

static ULONG STDMETHODCALLTYPE notify_release(IUnknown *self)
{
    ble_notify_instance_t *handler = (ble_notify_instance_t *)self;
    LONG remaining = InterlockedDecrement(&handler->refs);

    if (remaining <= 0)
    {
        /// The connection outlives its handler, so only the handler itself is freed here.
        free(handler);
    }

    return (ULONG)remaining;
}

/// @brief Stores one received packet, dropping the oldest if the queue is full.
static void store_received_packet(ble_winrt_connection_t *conn, const uint8_t *data, uint32_t length)
{
    if (length == 0 || length > sizeof(conn->slots[0].data))
    {
        return;
    }

    EnterCriticalSection(&conn->rx_lock);

    if (conn->rx_count == FS_BLE_WINRT_RX_SLOTS)
    {
        /// Full: advance past the oldest packet to make room for the newest.
        conn->rx_head = (conn->rx_head + 1) % FS_BLE_WINRT_RX_SLOTS;
        conn->rx_count--;
    }

    ble_rx_slot_t *slot = &conn->slots[conn->rx_head];
    memcpy(slot->data, data, length);
    slot->length = length;

    conn->rx_head = (conn->rx_head + 1) % FS_BLE_WINRT_RX_SLOTS;
    if (conn->rx_count < FS_BLE_WINRT_RX_SLOTS)
    {
        conn->rx_count++;
    }

    LeaveCriticalSection(&conn->rx_lock);
    SetEvent(conn->rx_event);
}

static HRESULT STDMETHODCALLTYPE notify_invoke(ble_notify_instance_t *self, ble_char_t *sender, ble_value_changed_t *args)
{
    ble_winrt_connection_t *conn = self->conn;
    ble_buffer_t *buffer = NULL;
    uint8_t staging[sizeof(conn->slots[0].data)];
    uint32_t length = 0;
    HRESULT hr;

    (void)sender;

    if (conn == NULL || args == NULL)
    {
        return E_POINTER;
    }

    hr = args->lpVtbl->get_CharacteristicValue(args, &buffer);
    if (FAILED(hr) || buffer == NULL)
    {
        return (FAILED(hr)) ? hr : E_FAIL;
    }

    /// Length first, then copy. A packet larger than a slot is discarded rather than truncated,
    /// because a partial composite packet would parse as garbage.
    hr = read_ibuffer(buffer, NULL, 0, &length);
    if (SUCCEEDED(hr) && length > 0 && length <= sizeof(staging))
    {
        hr = read_ibuffer(buffer, staging, (uint32_t)sizeof(staging), NULL);
        if (SUCCEEDED(hr))
        {
            store_received_packet(conn, staging, length);
        }
    }

    buffer->lpVtbl->Release(buffer);
    return (SUCCEEDED(hr)) ? S_OK : hr;
}

/// @brief Creates the notification handler for a connection.
static ble_notify_instance_t *create_notify_handler(ble_winrt_connection_t *conn)
{
    ble_notify_instance_t *handler = (ble_notify_instance_t *)calloc(1, sizeof(*handler));

    if (handler == NULL)
    {
        return NULL;
    }

    handler->refs = 1;
    handler->conn = conn;
    handler->vt.QueryInterface = notify_query_interface;
    handler->vt.AddRef = notify_add_ref;
    handler->vt.Release = notify_release;
    handler->vt.Invoke = notify_invoke;

    return handler;
}

// ---------------------------------------------------------------------------------------------
// Scan callback
// ---------------------------------------------------------------------------------------------

typedef struct ble_scan_instance
{
    CONST_VTBL ble_scan_handler_vtbl_t vt;
    LONG refs;
    ble_scan_state_t *state;
} ble_scan_instance_t;

static HRESULT STDMETHODCALLTYPE scan_query_interface(IUnknown *self, REFIID iid, void **out)
{
    (void)self;

    if (out == NULL)
    {
        return E_POINTER;
    }

    *out = NULL;

    if (IsEqualIID(iid, &IID_IUnknown))
    {
        *out = self;
        IUnknown_AddRef((IUnknown *)self);
        return S_OK;
    }

    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE scan_add_ref(IUnknown *self)
{
    ble_scan_instance_t *handler = (ble_scan_instance_t *)self;
    return (ULONG)InterlockedIncrement(&handler->refs);
}

static ULONG STDMETHODCALLTYPE scan_release(IUnknown *self)
{
    ble_scan_instance_t *handler = (ble_scan_instance_t *)self;
    LONG remaining = InterlockedDecrement(&handler->refs);

    if (remaining <= 0)
    {
        free(handler);
    }

    return (ULONG)remaining;
}

/// @brief True if the advertisement offers the Trifecta service.
static BOOL advertisement_is_trifecta(ble_advertisement_t *advertisement)
{
    __FIVector_1_GUID *uuids = NULL;
    BOOL matched = FALSE;

    if (advertisement == NULL)
    {
        return FALSE;
    }

    if (FAILED(advertisement->lpVtbl->get_ServiceUuids(advertisement, &uuids)) || uuids == NULL)
    {
        return FALSE;
    }

    UINT32 count = 0;
    if (SUCCEEDED(uuids->lpVtbl->get_Size(uuids, &count)))
    {
        for (UINT32 i = 0; i < count && !matched; i++)
        {
            GUID candidate = {0};
            if (SUCCEEDED(uuids->lpVtbl->GetAt(uuids, i, &candidate)) &&
                IsEqualGUID(&candidate, &FS_BLE_WINRT_SERVICE_UUID))
            {
                matched = TRUE;
            }
        }
    }

    uuids->lpVtbl->Release(uuids);
    return matched;
}

static HRESULT STDMETHODCALLTYPE scan_invoke(ble_scan_instance_t *self, ble_watcher_t *sender, ble_received_args_t *args)
{
    ble_scan_state_t *state = self->state;
    ble_advertisement_t *advertisement = NULL;
    UINT64 address = 0;
    HRESULT hr;

    (void)sender;

    if (state == NULL || args == NULL)
    {
        return E_POINTER;
    }

    hr = args->lpVtbl->get_BluetoothAddress(args, &address);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = args->lpVtbl->get_Advertisement(args, &advertisement);
    if (FAILED(hr) || advertisement == NULL)
    {
        return (FAILED(hr)) ? hr : E_FAIL;
    }

    if (advertisement_is_trifecta(advertisement))
    {
        char formatted[FS_TRIFECTA_BLE_ADDR_STR_LENGTH];
        format_winrt_to_mac(address, formatted, sizeof(formatted));

        EnterCriticalSection(&state->lock);

        BOOL duplicate = FALSE;
        for (int i = 0; i < state->count; i++)
        {
            if (strcmp(state->addresses[i], formatted) == 0)
            {
                duplicate = TRUE;
                break;
            }
        }

        if (!duplicate && state->count < state->capacity)
        {
            strncpy(state->addresses[state->count], formatted, FS_TRIFECTA_BLE_ADDR_STR_LENGTH - 1);
            state->addresses[state->count][FS_TRIFECTA_BLE_ADDR_STR_LENGTH - 1] = '\0';
            state->count++;
        }

        LeaveCriticalSection(&state->lock);
    }

    advertisement->lpVtbl->Release(advertisement);
    return S_OK;
}

/// @brief Creates the scan callback object.
static ble_scan_instance_t *create_scan_handler(ble_scan_state_t *state)
{
    ble_scan_instance_t *handler = (ble_scan_instance_t *)calloc(1, sizeof(*handler));

    if (handler == NULL)
    {
        return NULL;
    }

    handler->refs = 1;
    handler->state = state;
    handler->vt.QueryInterface = scan_query_interface;
    handler->vt.AddRef = scan_add_ref;
    handler->vt.Release = scan_release;
    handler->vt.Invoke = scan_invoke;

    return handler;
}

// ---------------------------------------------------------------------------------------------
// Service discovery
// ---------------------------------------------------------------------------------------------

/// @brief Finds the first characteristic matching a 16-bit UUID.
///
/// @param service The service to search.
/// @param uuid16 The characteristic's 16-bit UUID.
/// @param result Receives a new reference, or NULL if absent.
/// @return S_OK on success.
static HRESULT find_characteristic(ble_service_t *service, uint16_t uuid16, ble_char_t **result)
{
    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic *characters = NULL;
    GUID wanted = uuid_from_uint16(uuid16);
    HRESULT hr;

    if (result == NULL)
    {
        return E_POINTER;
    }

    *result = NULL;

    if (service == NULL)
    {
        return E_POINTER;
    }

    /// The base IGattDeviceService::GetCharacteristics is synchronous, which saves an apartment
    /// round trip that the async variants would need.
    hr = service->lpVtbl->GetCharacteristics(service, wanted, &characters);
    if (FAILED(hr) || characters == NULL)
    {
        return (FAILED(hr)) ? hr : E_FAIL;
    }

    UINT32 count = 0;
    if (SUCCEEDED(characters->lpVtbl->get_Size(characters, &count)) && count > 0)
    {
        hr = characters->lpVtbl->GetAt(characters, 0, result);
    }
    else
    {
        hr = E_FAIL;
    }

    characters->lpVtbl->Release(characters);

    if (FAILED(hr) || *result == NULL)
    {
        release_com((void **)result);
        return (FAILED(hr)) ? hr : E_FAIL;
    }

    return S_OK;
}

// ---------------------------------------------------------------------------------------------
// Connection lifecycle
// ---------------------------------------------------------------------------------------------

/// @brief Releases everything a connection holds. Safe to call more than once.
static void connection_teardown(ble_winrt_connection_t *conn)
{
    if (conn == NULL || conn->torn_down)
    {
        return;
    }

    /// Removing the event first stops notifications arriving while the objects go away.
    if (conn->event_registered && conn->telemetry != NULL && conn->handler != NULL)
    {
        conn->telemetry->lpVtbl->remove_ValueChanged(conn->telemetry, conn->value_changed_cookie);
        conn->event_registered = FALSE;
    }

    release_com((void **)&conn->handler);
    release_com((void **)&conn->informational);
    release_com((void **)&conn->commands);
    release_com((void **)&conn->telemetry);
    release_com((void **)&conn->service);
    release_com((void **)&conn->device);

    if (conn->rx_event != NULL)
    {
        CloseHandle(conn->rx_event);
        conn->rx_event = NULL;
    }

    DeleteCriticalSection(&conn->rx_lock);
    conn->rx_count = 0;
    conn->rx_head = 0;
    conn->torn_down = TRUE;
}

/// @brief Allocates and initialises the connection record for a device.
static ble_winrt_connection_t *connection_allocate(void)
{
    ble_winrt_connection_t *conn = (ble_winrt_connection_t *)calloc(1, sizeof(*conn));

    if (conn == NULL)
    {
        return NULL;
    }

    if (!InitializeCriticalSectionAndSpinCount(&conn->rx_lock, 0x00000400))
    {
        free(conn);
        return NULL;
    }

    conn->rx_event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (conn->rx_event == NULL)
    {
        DeleteCriticalSection(&conn->rx_lock);
        free(conn);
        return NULL;
    }

    return conn;
}

// ---------------------------------------------------------------------------------------------
// Backend entry points
// ---------------------------------------------------------------------------------------------

/// @brief Whether the platform has any BLE capability.
/// @return 0 if BLE is supported, -1 if not.
int fs_platform_supported_ble()
{
    return 0;
}

/// @brief Scans for nearby Trifecta devices and fills in their addresses.
///
/// Advertisements are filtered on the Trifecta service UUID rather than on name, because the
/// firmware advertises under the GAP name "nimble" instead of the product name.
///
/// @param ip_addr_list Buffer of at least FS_MAX_NUMBER_DEVICES address strings.
/// @param num_devices On input the capacity, on output the number found.
/// @param timeout_micros How long to scan for.
/// @return Number of devices discovered, or a negative error code on failure.
ssize_t fs_ble_scan_for_devices(char ip_addr_list[FS_MAX_NUMBER_DEVICES][FS_TRIFECTA_BLE_ADDR_STR_LENGTH], int *num_devices, int timeout_micros)
{
    ble_watcher_t *watcher = NULL;
    ble_scan_instance_t *handler = NULL;
    ble_scan_state_t state;
    EventRegistrationToken cookie = {0};
    BOOL registered = FALSE;
    DWORD deadline;
    int to_copy;
    HRESULT hr;

    if (ip_addr_list == NULL || num_devices == NULL)
    {
        return -1;
    }

    int capacity = *num_devices;
    *num_devices = 0;
    if (capacity <= 0)
    {
        return 0;
    }
    if (capacity > FS_MAX_NUMBER_DEVICES)
    {
        capacity = FS_MAX_NUMBER_DEVICES;
    }

    hr = ensure_apartment();
    if (FAILED(hr))
    {
        fs_log_critical("[Trifecta-BLE] Could not initialise COM for scanning (0x%08lX).", (unsigned long)hr);
        return -1;
    }

    InitializeCriticalSection(&state.lock);
    state.capacity = capacity;
    state.count = 0;

    hr = activate_instance(L"Windows.Devices.Bluetooth.BluetoothLEAdvertisementWatcher",
                           IID_PPV_ARGS(&watcher));
    if (FAILED(hr) || watcher == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Could not create the advertisement watcher (0x%08lX).", (unsigned long)hr);
        DeleteCriticalSection(&state.lock);
        return -1;
    }

    handler = create_scan_handler(&state);
    if (handler == NULL)
    {
        watcher->lpVtbl->Release(watcher);
        DeleteCriticalSection(&state.lock);
        return -1;
    }

    /// Register before starting, so the first advertisement cannot arrive unobserved.
    hr = watcher->lpVtbl->add_Received(watcher, (ble_scan_handler_t *)handler, &cookie);
    if (SUCCEEDED(hr))
    {
        registered = TRUE;
    }
    else
    {
        fs_log_critical("[Trifecta-BLE] Could not register for advertisements (0x%08lX).", (unsigned long)hr);
    }

    if (registered)
    {
        deadline = GetTickCount() + (DWORD)(timeout_micros / 1000);

        hr = watcher->lpVtbl->Start(watcher);
        if (FAILED(hr))
        {
            fs_log_critical("[Trifecta-BLE] Could not start scanning (0x%08lX).", (unsigned long)hr);
        }

        while ((int)(deadline - GetTickCount()) > 0)
        {
            Sleep(FS_BLE_WINRT_POLL_INTERVAL_MS);
        }

        watcher->lpVtbl->Stop(watcher);
        watcher->lpVtbl->remove_Received(watcher, cookie);
        registered = FALSE;
    }

    to_copy = (state.count < capacity) ? state.count : capacity;
    for (int i = 0; i < to_copy; i++)
    {
        strncpy(ip_addr_list[i], state.addresses[i], FS_TRIFECTA_BLE_ADDR_STR_LENGTH - 1);
        ip_addr_list[i][FS_TRIFECTA_BLE_ADDR_STR_LENGTH - 1] = '\0';
    }
    *num_devices = to_copy;

    /// The handler may still be referenced by the watcher; releasing here only drops our reference.
    release_com((void **)&handler);
    watcher->lpVtbl->Release(watcher);
    DeleteCriticalSection(&state.lock);

    return to_copy;
}

/// @brief Connects to the device over BLE and performs GATT service discovery.
///
/// Resolves the telemetry, command and informational characteristics and records their handles, so
/// the portable layer can refuse to write before discovery has completed.
///
/// @param device_handle Pointer to the device information structure. Its ble_addr must be set.
/// @return 0 on success, or a negative error code on failure.
int fs_init_ble_driver(fs_device_info_t *device_handle)
{
    __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDeviceStatics *statics = NULL;
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CBluetoothLEDevice *connect_op = NULL;
    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceServicesResult *services_result = NULL;
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceServicesResult *discover_op = NULL;
    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceService *services = NULL;
    ble_device3_t *device3 = NULL;
    ble_winrt_connection_t *conn = NULL;
    UINT64 address = 0;
    GattCommunicationStatus status = GattCommunicationStatus_Unreachable;
    UINT32 service_count = 0;
    HRESULT hr;

    if (device_handle == NULL)
    {
        return -1;
    }

    fs_device_params_t *params = &device_handle->device_params;

    /// A previous connection, if any, is replaced rather than leaked.
    if (params->ble_conn != NULL)
    {
        connection_teardown((ble_winrt_connection_t *)params->ble_conn);
        free(params->ble_conn);
        params->ble_conn = NULL;
    }

    hr = ensure_apartment();
    if (FAILED(hr))
    {
        fs_log_critical("[Trifecta-BLE] Could not initialise COM (0x%08lX).", (unsigned long)hr);
        return -1;
    }

    hr = parse_mac_to_winrt(params->ble_addr, &address);
    if (FAILED(hr))
    {
        fs_log_critical("[Trifecta-BLE] '%s' is not a valid MAC address.", params->ble_addr);
        return -1;
    }

    conn = connection_allocate();
    if (conn == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Out of memory allocating the connection.");
        return -1;
    }

    hr = get_statics(L"Windows.Devices.Bluetooth.BluetoothLEDevice",
                     IID_PPV_ARGS(&statics));
    if (FAILED(hr) || statics == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Could not reach the BluetoothLEDevice factory (0x%08lX).", (unsigned long)hr);
        free(conn);
        return -1;
    }

    hr = statics->lpVtbl->FromBluetoothAddressAsync(statics, address, &connect_op);
    if (SUCCEEDED(hr))
    {
        hr = await_async((IUnknown *)connect_op, FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS);
    }
    if (SUCCEEDED(hr))
    {
        hr = connect_op->lpVtbl->GetResults(connect_op, (void **)&conn->device);
    }
    if (FAILED(hr) || conn->device == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Could not connect to %s (0x%08lX). Is Bluetooth on?",
                        params->ble_addr, (unsigned long)hr);
        release_com((void **)&statics);
        free(conn);
        return -1;
    }
    release_com((void **)&statics);

    /// GetGattServicesForUuidAsync lives on IBluetoothLEDevice3, so the connection is queried up.
    hr = IUnknown_QueryInterface((IUnknown *)conn->device, IID_PPV_ARGS(&device3));
    if (FAILED(hr) || device3 == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Device does not support filtered service discovery (0x%08lX).", (unsigned long)hr);
        connection_teardown(conn);
        free(conn);
        return -1;
    }

    hr = device3->lpVtbl->GetGattServicesForUuidAsync(device3, FS_BLE_WINRT_SERVICE_UUID, &discover_op);
    if (SUCCEEDED(hr))
    {
        hr = await_async((IUnknown *)discover_op, FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS);
    }
    if (SUCCEEDED(hr))
    {
        hr = discover_op->lpVtbl->GetResults(discover_op, (void **)&services_result);
    }
    device3->lpVtbl->Release(device3);

    if (FAILED(hr) || services_result == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Service discovery failed (0x%08lX).", (unsigned long)hr);
        connection_teardown(conn);
        free(conn);
        return -1;
    }

    services_result->lpVtbl->get_Status(services_result, &status);
    if (status != GattCommunicationStatus_Success)
    {
        fs_log_critical("[Trifecta-BLE] Service discovery returned status %d; the Trifecta service is not present.",
                        (int)status);
        services_result->lpVtbl->Release(services_result);
        connection_teardown(conn);
        free(conn);
        return -1;
    }

    services_result->lpVtbl->get_Services(services_result, &services);
    if (SUCCEEDED(hr = services_result->lpVtbl->get_Size(services, &service_count)) && service_count == 0)
    {
        hr = E_FAIL;
    }
    if (SUCCEEDED(hr))
    {
        hr = services->lpVtbl->GetAt(services, 0, (void **)&conn->service);
    }
    services->lpVtbl->Release(services);
    services_result->lpVtbl->Release(services_result);

    if (FAILED(hr) || conn->service == NULL)
    {
        fs_log_critical("[Trifecta-BLE] No Trifecta GATT service found (0x%08lX).", (unsigned long)hr);
        connection_teardown(conn);
        free(conn);
        return -1;
    }

    /// Resolve all three characteristics. A missing telemetry characteristic is fatal, because
    /// there would be nothing to read; the others are warnings, since the firmware may not expose
    /// every one depending on build.
    if (find_characteristic(conn->service, FS_TRIFECTA_BLE_TELEMETRY_UUID, &conn->telemetry) != S_OK ||
        conn->telemetry == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Telemetry characteristic 0x%04X not found.", FS_TRIFECTA_BLE_TELEMETRY_UUID);
        connection_teardown(conn);
        free(conn);
        return -1;
    }

    if (find_characteristic(conn->service, FS_TRIFECTA_BLE_COMMANDS_UUID, &conn->commands) != S_OK)
    {
        fs_log_critical("[Trifecta-BLE] Command characteristic 0x%04X not found; the device will be read-only.",
                    FS_TRIFECTA_BLE_COMMANDS_UUID);
    }

    if (find_characteristic(conn->service, FS_TRIFECTA_BLE_INFORMATIONAL_UUID, &conn->informational) != S_OK)
    {
        fs_log_critical("[Trifecta-BLE] Informational characteristic 0x%04X not found.",
                    FS_TRIFECTA_BLE_INFORMATIONAL_UUID);
    }

    /// Record the handles the portable layer checks before writing.
    if (conn->telemetry != NULL)
    {
        UINT16 handle = 0;
        if (SUCCEEDED(conn->telemetry->lpVtbl->get_AttributeHandle(conn->telemetry, &handle)))
        {
            params->ble_handle_telemetry = handle;
        }
    }
    if (conn->commands != NULL)
    {
        UINT16 handle = 0;
        if (SUCCEEDED(conn->commands->lpVtbl->get_AttributeHandle(conn->commands, &handle)))
        {
            params->ble_handle_commands = handle;
        }
    }
    if (conn->informational != NULL)
    {
        UINT16 handle = 0;
        if (SUCCEEDED(conn->informational->lpVtbl->get_AttributeHandle(conn->informational, &handle)))
        {
            params->ble_handle_informational = handle;
        }
    }

    /// WinRT does not report the negotiated MTU to a client, so this is the assumed figure rather
    /// than a measurement. See FS_BLE_WINRT_ASSUMED_MTU.
    params->ble_mtu = FS_BLE_WINRT_ASSUMED_MTU;
    params->ble_conn = conn;

    fs_log_output("[Trifecta-BLE] Connected to %s. Telemetry handle %u, command handle %u, informational handle %u.",
                params->ble_addr,
                (unsigned)params->ble_handle_telemetry,
                (unsigned)params->ble_handle_commands,
                (unsigned)params->ble_handle_informational);

    return 0;
}

/// @brief Disconnects from the device and releases all BLE resources.
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_shutdown_ble_driver(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
    {
        return -1;
    }

    fs_device_params_t *params = &device_handle->device_params;
    ble_winrt_connection_t *conn = (ble_winrt_connection_t *)params->ble_conn;

    connection_teardown(conn);
    free(conn);

    params->ble_conn = NULL;
    params->ble_handle_telemetry = 0;
    params->ble_handle_commands = 0;
    params->ble_handle_informational = 0;
    params->ble_mtu = 0;
    params->ble_telemetry_subscribed = false;

    return 0;
}

/// @brief Enables telemetry notifications by writing the TELEMETRY CCCD.
///
/// The event handler is registered *before* the CCCD write. Registering after would leave a window
/// in which the firmware is already notifying into a connection nobody is listening to, and those
/// packets are gone.
///
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_ble_subscribe_telemetry(fs_device_info_t *device_handle)
{
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCommunicationStatus *cccd_op = NULL;
    GattCommunicationStatus status = GattCommunicationStatus_Unreachable;
    ble_winrt_connection_t *conn;
    HRESULT hr;

    if (device_handle == NULL)
    {
        return -1;
    }

    conn = (ble_winrt_connection_t *)device_handle->device_params.ble_conn;
    if (conn == NULL || conn->telemetry == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Cannot subscribe before a connection is established.");
        return -1;
    }

    if (conn->event_registered)
    {
        /// Already subscribed; nothing to do.
        device_handle->device_params.ble_telemetry_subscribed = true;
        return 0;
    }

    conn->handler = create_notify_handler(conn);
    if (conn->handler == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Out of memory allocating the notification handler.");
        return -1;
    }

    hr = conn->telemetry->lpVtbl->add_ValueChanged(conn->telemetry, (ble_notify_handler_t *)conn->handler,
                                                   &conn->value_changed_cookie);
    if (FAILED(hr))
    {
        fs_log_critical("[Trifecta-BLE] Could not register for telemetry notifications (0x%08lX).", (unsigned long)hr);
        release_com((void **)&conn->handler);
        return -1;
    }
    conn->event_registered = TRUE;

    hr = conn->telemetry->lpVtbl->WriteClientCharacteristicConfigurationDescriptorAsync(
        conn->telemetry, GattClientCharacteristicConfigurationDescriptorValue_Notify, &cccd_op);
    if (SUCCEEDED(hr))
    {
        hr = await_async((IUnknown *)cccd_op, FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS);
    }
    if (SUCCEEDED(hr))
    {
        hr = cccd_op->lpVtbl->GetResults(cccd_op, &status);
    }

    if (FAILED(hr) || status != GattCommunicationStatus_Success)
    {
        fs_log_critical("[Trifecta-BLE] Enabling notifications failed with status %d (0x%08lX).",
                        (int)status, (unsigned long)hr);
        conn->telemetry->lpVtbl->remove_ValueChanged(conn->telemetry, conn->value_changed_cookie);
        conn->event_registered = FALSE;
        release_com((void **)&conn->handler);
        return -1;
    }

    device_handle->device_params.ble_telemetry_subscribed = true;
    return 0;
}

/// @brief Writes a command string to the device's COMMANDS characteristic.
/// @param device_handle Pointer to the device information structure.
/// @param tx_buffer Pointer to the data buffer to transmit.
/// @param length_bytes Number of bytes to transmit.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes sent on success, or a negative error code on failure.
ssize_t fs_transmit_ble(fs_device_info_t *device_handle, void *tx_buffer, size_t length_bytes, int timeout_micros)
{
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCommunicationStatus *write_op = NULL;
    ble_buffer_t *buffer = NULL;
    GattCommunicationStatus status = GattCommunicationStatus_Unreachable;
    ble_winrt_connection_t *conn;
    DWORD timeout_ms;
    HRESULT hr;

    if (device_handle == NULL || tx_buffer == NULL)
    {
        return -1;
    }

    conn = (ble_winrt_connection_t *)device_handle->device_params.ble_conn;
    if (conn == NULL || conn->commands == NULL)
    {
        /// The handle was never resolved, so writing would go nowhere.
        fs_log_critical("[Trifecta-BLE] Command characteristic unavailable; dropping %u bytes.",
                    (unsigned)length_bytes);
        return -1;
    }

    if (length_bytes > FS_TRIFECTA_BLE_MAX_COMMAND_LENGTH)
    {
        fs_log_critical("[Trifecta-BLE] Command of %u bytes exceeds the %u byte limit.",
                    (unsigned)length_bytes, FS_TRIFECTA_BLE_MAX_COMMAND_LENGTH);
        return -1;
    }

    timeout_ms = (timeout_micros > 0) ? (DWORD)(timeout_micros / 1000) : FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS;
    if (timeout_ms == 0)
    {
        timeout_ms = FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS;
    }

    buffer = make_ibuffer((const uint8_t *)tx_buffer, (uint32_t)length_bytes, timeout_ms);
    if (buffer == NULL)
    {
        fs_log_critical("[Trifecta-BLE] Could not build the command buffer.");
        return -1;
    }

    hr = conn->commands->lpVtbl->WriteValueAsync(
        conn->commands, buffer, GattWriteOption_WriteWithResponse, &write_op);
    if (SUCCEEDED(hr))
    {
        hr = await_async((IUnknown *)write_op, timeout_ms);
    }
    if (SUCCEEDED(hr))
    {
        hr = write_op->lpVtbl->GetResults(write_op, &status);
    }

    buffer->lpVtbl->Release(buffer);

    if (FAILED(hr) || status != GattCommunicationStatus_Success)
    {
        fs_log_critical("[Trifecta-BLE] Command write failed with status %d (0x%08lX).",
                        (int)status, (unsigned long)hr);
        return -1;
    }

    return (ssize_t)length_bytes;
}

/// @brief Receives the next telemetry notification from the device.
///
/// Reads from the ring buffer the notification callback fills. Returns 0 on timeout, which the
/// portable layer treats as "nothing arrived" rather than as an error.
///
/// @param device_handle Pointer to the device information structure.
/// @param rx_buffer Pointer to the buffer to store received data.
/// @param length_bytes Maximum bytes to receive.
/// @param timeout_micros Timeout for the operation in microseconds.
/// @return Number of bytes received, 0 on timeout, or a negative error code on failure.
ssize_t fs_receive_ble(fs_device_info_t *device_handle, void *rx_buffer, size_t length_bytes, int timeout_micros)
{
    ble_winrt_connection_t *conn;
    DWORD deadline;
    uint32_t remaining_ms;

    if (device_handle == NULL || rx_buffer == NULL)
    {
        return -1;
    }

    conn = (ble_winrt_connection_t *)device_handle->device_params.ble_conn;
    if (conn == NULL)
    {
        return -1;
    }

    if (length_bytes == 0 || length_bytes > FS_MAX_DATA_LENGTH)
    {
        return -1;
    }

    remaining_ms = (timeout_micros > 0) ? (DWORD)(timeout_micros / 1000) : FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS;
    if (remaining_ms == 0)
    {
        remaining_ms = FS_BLE_WINRT_DEFAULT_OP_TIMEOUT_MS;
    }

    deadline = GetTickCount() + remaining_ms;

    for (;;)
    {
        EnterCriticalSection(&conn->rx_lock);
        if (conn->rx_count > 0)
        {
            ble_rx_slot_t *slot = &conn->slots[conn->rx_head];
            uint32_t copy = (slot->length < (uint32_t)length_bytes) ? slot->length : (uint32_t)length_bytes;

            memcpy(rx_buffer, slot->data, copy);

            /// Consume the packet. It is not returned to the queue.
            conn->rx_head = (conn->rx_head + 1) % FS_BLE_WINRT_RX_SLOTS;
            conn->rx_count--;

            LeaveCriticalSection(&conn->rx_lock);
            return (ssize_t)copy;
        }
        LeaveCriticalSection(&conn->rx_lock);

        if ((int)(deadline - GetTickCount()) <= 0)
        {
            return 0;
        }

        /// Wait for the callback to signal, but wake early so the deadline is still honoured.
        DWORD wait_ms = deadline - GetTickCount();
        if (wait_ms > FS_BLE_WINRT_POLL_INTERVAL_MS)
        {
            wait_ms = FS_BLE_WINRT_POLL_INTERVAL_MS;
        }

        WaitForSingleObject(conn->rx_event, wait_ms);
    }
}

/// @brief Attempts to reconnect to the device over BLE.
///
/// Tears the old connection down and builds a fresh one, then re-subscribes. WinRT has no notion of
/// resuming a GATT connection, so a reconnect is a reconnect from scratch.
///
/// @param device_handle Pointer to the device information structure.
/// @return 0 on success, or a negative error code on failure.
int fs_attempt_reconnect_ble(fs_device_info_t *device_handle)
{
    if (device_handle == NULL)
    {
        return -1;
    }

    fs_shutdown_ble_driver(device_handle);

    if (fs_init_ble_driver(device_handle) != 0)
    {
        return -1;
    }

    /// Subscription is part of reconnecting, not a separate step the caller has to remember.
    return fs_ble_subscribe_telemetry(device_handle);
}