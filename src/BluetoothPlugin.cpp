#include "BluetoothPlugin.h"
#include <cstdio>

BluetoothPlugin BluetoothPlugin::m_instance;

BluetoothPlugin::BluetoothPlugin()
    : m_device_count(0)
    , m_refresh_counter(0)
{
    RefreshDevices();
}

BluetoothPlugin& BluetoothPlugin::Instance()
{
    return m_instance;
}

void BluetoothPlugin::RefreshDevices()
{
    m_device_count = BluetoothManager::EnumeratePairedDevices(m_devices, MAX_BT_DEVICES);

    // Bind each item to its device slot
    for (int i = 0; i < MAX_BT_DEVICES; i++)
    {
        if (i < m_device_count)
            m_items[i].SetDevice(&m_devices[i]);
        else
            m_items[i].SetDevice(nullptr);
    }
}

IPluginItem* BluetoothPlugin::GetItem(int index)
{
    if (index >= 0 && index < m_device_count)
        return &m_items[index];
    return nullptr;
}

void BluetoothPlugin::DataRequired()
{
    // Refresh connection status and battery for all devices every call
    // TrafficMonitor typically calls this every 1 second
    for (int i = 0; i < m_device_count; i++)
    {
        BluetoothManager::RefreshConnectionStatus(m_devices[i]);
    }
}

const wchar_t* BluetoothPlugin::GetInfo(PluginInfoIndex index)
{
    switch (index)
    {
    case TMI_NAME:
        return L"Bluetooth Monitor";
    case TMI_DESCRIPTION:
        return L"Shows connected Bluetooth devices and battery levels. Right-click to connect/disconnect.";
    case TMI_AUTHOR:
        return L"quoc.tran";
    case TMI_COPYRIGHT:
        return L"Copyright (C) 2026";
    case TMI_VERSION:
        return L"1.0";
    case TMI_URL:
        return L"https://github.com";
    default:
        break;
    }
    return L"";
}

const wchar_t* BluetoothPlugin::GetTooltipInfo()
{
    m_tooltip_text.clear();

    bool hasAny = false;
    for (int i = 0; i < m_device_count; i++)
    {
        const BTDeviceInfo& dev = m_devices[i];
        if (!dev.active)
            continue;

        if (hasAny)
            m_tooltip_text += L"\n";

        m_tooltip_text += dev.name;
        m_tooltip_text += L": ";

        if (dev.connected)
        {
            if (dev.battery_percent >= 0)
            {
                wchar_t buf[32];
                swprintf_s(buf, L"%d%%", dev.battery_percent);
                m_tooltip_text += buf;
            }
            else
            {
                m_tooltip_text += L"Connected";
            }
        }
        else
        {
            m_tooltip_text += L"Disconnected";
        }

        hasAny = true;
    }

    if (!hasAny)
        m_tooltip_text = L"No Bluetooth devices";

    return m_tooltip_text.c_str();
}

void BluetoothPlugin::OnExtenedInfo(ExtendedInfoIndex index, const wchar_t* data)
{
    if (index == EI_CONFIG_DIR && data != nullptr)
    {
        m_config_dir = data;
    }
}

int BluetoothPlugin::GetCommandCount()
{
    return 1;
}

const wchar_t* BluetoothPlugin::GetCommandName(int command_index)
{
    if (command_index == 0)
        return L"Refresh Bluetooth Devices";
    return nullptr;
}

void BluetoothPlugin::OnPluginCommand(int command_index, void* hWnd, void* para)
{
    if (command_index == 0)
    {
        RefreshDevices();
    }
}

ITMPlugin* TMPluginGetInstance()
{
    return &BluetoothPlugin::Instance();
}
