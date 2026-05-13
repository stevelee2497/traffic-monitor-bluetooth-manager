#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <bthsdpdef.h>
#include <bluetoothapis.h>

#define MAX_BT_DEVICES 8

struct BTDeviceInfo
{
    BLUETOOTH_ADDRESS address{};
    std::wstring name;
    bool connected{};
    int battery_percent{ -1 };  // -1 = unknown
    bool active{};              // slot in use
    wchar_t id_str[20]{};       // unique ID from address
    wchar_t value_text[64]{};   // cached display text e.g. "85%" or "Off"
};

class BluetoothManager
{
public:
    // Enumerate all paired Bluetooth devices.
    // Fills the devices array up to MAX_BT_DEVICES.
    // Returns the number of devices found.
    static int EnumeratePairedDevices(BTDeviceInfo devices[], int max_count);

    // Refresh connection status for a single device.
    static bool RefreshConnectionStatus(BTDeviceInfo& device);

    // Get battery percentage for a device.
    // Returns -1 if battery info is not available.
    static int GetDeviceBattery(const BLUETOOTH_ADDRESS& address);

    // Connect a Bluetooth device (enable all services).
    static bool ConnectDevice(const BLUETOOTH_ADDRESS& address);

    // Disconnect a Bluetooth device (disable all services).
    static bool DisconnectDevice(const BLUETOOTH_ADDRESS& address);

private:
    static HANDLE FindFirstRadio();
    static void GenerateDeviceId(const BLUETOOTH_ADDRESS& address, wchar_t* out, int out_len);
};
