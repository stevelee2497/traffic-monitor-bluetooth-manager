#include "BluetoothManager.h"
#include <setupapi.h>
#include <devpkey.h>
#include <devguid.h>
#include <cfgmgr32.h>

// DEVPROPKEY for Bluetooth battery percentage
// {104EA319-6EE2-4701-BD47-8DDBF425BBE5}, 2
static const DEVPROPKEY s_DEVPKEY_Bluetooth_BatteryPercent = {
    { 0x104EA319, 0x6EE2, 0x4701, { 0xBD, 0x47, 0x8D, 0xDB, 0xF4, 0x25, 0xBB, 0xE5 } }, 2
};

// Bluetooth device interface GUID
// {00F40965-E46D-4928-8A32-914AC6B05E48} - BluetoothClassicDevice
static const GUID GUID_BTHPORT_DEVICE_INTERFACE =
    { 0x00F40965, 0xE46D, 0x4928, { 0x8A, 0x32, 0x91, 0x4A, 0xC6, 0xB0, 0x5E, 0x48 } };


void BluetoothManager::GenerateDeviceId(const BLUETOOTH_ADDRESS& address, wchar_t* out, int out_len)
{
    const auto& b = address.rgBytes;
    swprintf_s(out, out_len, L"BT%02X%02X%02X%02X%02X%02X",
        b[5], b[4], b[3], b[2], b[1], b[0]);
}

HANDLE BluetoothManager::FindFirstRadio()
{
    HANDLE hRadio = nullptr;
    BLUETOOTH_FIND_RADIO_PARAMS params = { sizeof(BLUETOOTH_FIND_RADIO_PARAMS) };
    HBLUETOOTH_RADIO_FIND hFind = BluetoothFindFirstRadio(&params, &hRadio);
    if (hFind != nullptr)
    {
        BluetoothFindRadioClose(hFind);
    }
    return hRadio;
}

int BluetoothManager::EnumeratePairedDevices(BTDeviceInfo devices[], int max_count)
{
    // Clear all slots
    for (int i = 0; i < max_count; i++)
    {
        devices[i] = BTDeviceInfo{};
    }

    HANDLE hRadio = FindFirstRadio();
    if (hRadio == nullptr)
        return 0;

    BLUETOOTH_DEVICE_SEARCH_PARAMS searchParams = {};
    searchParams.dwSize = sizeof(BLUETOOTH_DEVICE_SEARCH_PARAMS);
    searchParams.fReturnAuthenticated = TRUE;
    searchParams.fReturnRemembered = TRUE;
    searchParams.fReturnConnected = TRUE;
    searchParams.fReturnUnknown = FALSE;
    searchParams.fIssueInquiry = FALSE;
    searchParams.cTimeoutMultiplier = 0;
    searchParams.hRadio = hRadio;

    BLUETOOTH_DEVICE_INFO deviceInfo = {};
    deviceInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);

    int count = 0;
    HBLUETOOTH_DEVICE_FIND hDeviceFind = BluetoothFindFirstDevice(&searchParams, &deviceInfo);
    if (hDeviceFind != nullptr)
    {
        do
        {
            if (count >= max_count)
                break;

            BTDeviceInfo& dev = devices[count];
            dev.address = deviceInfo.Address;
            dev.name = deviceInfo.szName;
            dev.connected = (deviceInfo.fConnected != FALSE);
            dev.active = true;
            GenerateDeviceId(dev.address, dev.id_str, _countof(dev.id_str));

            // Get battery if connected
            if (dev.connected)
            {
                dev.battery_percent = GetDeviceBattery(dev.address);
            }

            // Format value text
            if (dev.connected)
            {
                if (dev.battery_percent >= 0)
                    swprintf_s(dev.value_text, _countof(dev.value_text), L"%d%%", dev.battery_percent);
                else
                    wcscpy_s(dev.value_text, _countof(dev.value_text), L"Connected");
            }
            else
            {
                wcscpy_s(dev.value_text, _countof(dev.value_text), L"Off");
            }

            count++;
        } while (BluetoothFindNextDevice(hDeviceFind, &deviceInfo));

        BluetoothFindDeviceClose(hDeviceFind);
    }

    CloseHandle(hRadio);
    return count;
}

bool BluetoothManager::RefreshConnectionStatus(BTDeviceInfo& device)
{
    if (!device.active)
        return false;

    HANDLE hRadio = FindFirstRadio();
    if (hRadio == nullptr)
        return false;

    BLUETOOTH_DEVICE_INFO deviceInfo = {};
    deviceInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);
    deviceInfo.Address = device.address;

    DWORD result = BluetoothGetDeviceInfo(hRadio, &deviceInfo);
    CloseHandle(hRadio);

    if (result != ERROR_SUCCESS)
        return false;

    device.connected = (deviceInfo.fConnected != FALSE);
    device.name = deviceInfo.szName;

    if (device.connected)
    {
        device.battery_percent = GetDeviceBattery(device.address);
        if (device.battery_percent >= 0)
            swprintf_s(device.value_text, _countof(device.value_text), L"%d%%", device.battery_percent);
        else
            wcscpy_s(device.value_text, _countof(device.value_text), L"Connected");
    }
    else
    {
        device.battery_percent = -1;
        wcscpy_s(device.value_text, _countof(device.value_text), L"Off");
    }

    return true;
}

int BluetoothManager::GetDeviceBattery(const BLUETOOTH_ADDRESS& address)
{
    // Format the Bluetooth address as a string for matching device instance IDs
    wchar_t addr_str[20];
    const auto& b = address.rgBytes;
    swprintf_s(addr_str, _countof(addr_str), L"%02X%02X%02X%02X%02X%02X",
        b[5], b[4], b[3], b[2], b[1], b[0]);

    // Use SetupDi to find the Bluetooth device and read battery property
    HDEVINFO hDevInfo = SetupDiGetClassDevs(nullptr, L"BTHENUM", nullptr,
        DIGCF_ALLCLASSES | DIGCF_PRESENT);

    if (hDevInfo == INVALID_HANDLE_VALUE)
        return -1;

    SP_DEVINFO_DATA devInfoData = {};
    devInfoData.cbSize = sizeof(SP_DEVINFO_DATA);

    int battery = -1;

    for (DWORD i = 0; SetupDiEnumDeviceInfo(hDevInfo, i, &devInfoData); i++)
    {
        // Get device instance ID to match against our Bluetooth address
        wchar_t instanceId[512] = {};
        if (!SetupDiGetDeviceInstanceId(hDevInfo, &devInfoData, instanceId, _countof(instanceId), nullptr))
            continue;

        // Convert to uppercase for comparison
        _wcsupr_s(instanceId, _countof(instanceId));

        // Check if this device instance ID contains our Bluetooth address
        if (wcsstr(instanceId, addr_str) == nullptr)
            continue;

        // Try to read the battery percentage property
        DEVPROPTYPE propType = 0;
        BYTE propValue = 0;
        if (SetupDiGetDevicePropertyW(hDevInfo, &devInfoData,
            &s_DEVPKEY_Bluetooth_BatteryPercent,
            &propType, &propValue, sizeof(propValue), nullptr, 0))
        {
            if (propType == DEVPROP_TYPE_BYTE)
            {
                battery = static_cast<int>(propValue);
                break;
            }
        }
    }

    SetupDiDestroyDeviceInfoList(hDevInfo);
    return battery;
}

bool BluetoothManager::ConnectDevice(const BLUETOOTH_ADDRESS& address)
{
    HANDLE hRadio = FindFirstRadio();
    if (hRadio == nullptr)
        return false;

    BLUETOOTH_DEVICE_INFO deviceInfo = {};
    deviceInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);
    deviceInfo.Address = address;

    DWORD result = BluetoothGetDeviceInfo(hRadio, &deviceInfo);
    if (result != ERROR_SUCCESS)
    {
        CloseHandle(hRadio);
        return false;
    }

    // Get the number of installed services for this device
    DWORD numServices = 0;
    result = BluetoothEnumerateInstalledServices(hRadio, &deviceInfo, &numServices, nullptr);
    if (result != ERROR_SUCCESS && result != ERROR_MORE_DATA)
    {
        // No services or error — try common audio GUIDs
        // HFP (Hands-Free Profile)
        GUID hfpGuid = { 0x0000111E, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB} };
        // A2DP Sink
        GUID a2dpGuid = { 0x0000110B, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB} };

        BluetoothSetServiceState(hRadio, &deviceInfo, &hfpGuid, BLUETOOTH_SERVICE_ENABLE);
        BluetoothSetServiceState(hRadio, &deviceInfo, &a2dpGuid, BLUETOOTH_SERVICE_ENABLE);

        CloseHandle(hRadio);
        return true;
    }

    if (numServices > 0)
    {
        std::vector<GUID> serviceGuids(numServices);
        result = BluetoothEnumerateInstalledServices(hRadio, &deviceInfo, &numServices, serviceGuids.data());
        if (result == ERROR_SUCCESS)
        {
            for (DWORD i = 0; i < numServices; i++)
            {
                BluetoothSetServiceState(hRadio, &deviceInfo, &serviceGuids[i], BLUETOOTH_SERVICE_ENABLE);
            }
        }
    }

    CloseHandle(hRadio);
    return true;
}

bool BluetoothManager::DisconnectDevice(const BLUETOOTH_ADDRESS& address)
{
    HANDLE hRadio = FindFirstRadio();
    if (hRadio == nullptr)
        return false;

    BLUETOOTH_DEVICE_INFO deviceInfo = {};
    deviceInfo.dwSize = sizeof(BLUETOOTH_DEVICE_INFO);
    deviceInfo.Address = address;

    DWORD result = BluetoothGetDeviceInfo(hRadio, &deviceInfo);
    if (result != ERROR_SUCCESS)
    {
        CloseHandle(hRadio);
        return false;
    }

    DWORD numServices = 0;
    result = BluetoothEnumerateInstalledServices(hRadio, &deviceInfo, &numServices, nullptr);
    if (result != ERROR_SUCCESS && result != ERROR_MORE_DATA)
    {
        CloseHandle(hRadio);
        return false;
    }

    if (numServices > 0)
    {
        std::vector<GUID> serviceGuids(numServices);
        result = BluetoothEnumerateInstalledServices(hRadio, &deviceInfo, &numServices, serviceGuids.data());
        if (result == ERROR_SUCCESS)
        {
            for (DWORD i = 0; i < numServices; i++)
            {
                BluetoothSetServiceState(hRadio, &deviceInfo, &serviceGuids[i], BLUETOOTH_SERVICE_DISABLE);
            }
        }
    }

    CloseHandle(hRadio);
    return true;
}
