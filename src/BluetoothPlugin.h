#pragma once
#include "PluginInterface.h"
#include "BluetoothDeviceItem.h"
#include "BluetoothManager.h"
#include <string>

class BluetoothPlugin : public ITMPlugin
{
private:
    BluetoothPlugin();

public:
    static BluetoothPlugin& Instance();

    // ITMPlugin overrides
    virtual IPluginItem* GetItem(int index) override;
    virtual void DataRequired() override;
    virtual const wchar_t* GetInfo(PluginInfoIndex index) override;
    virtual const wchar_t* GetTooltipInfo() override;
    virtual void OnExtenedInfo(ExtendedInfoIndex index, const wchar_t* data) override;
    virtual int GetCommandCount() override;
    virtual const wchar_t* GetCommandName(int command_index) override;
    virtual void OnPluginCommand(int command_index, void* hWnd, void* para) override;

    void RefreshDevices();

private:
    BTDeviceInfo m_devices[MAX_BT_DEVICES];
    BluetoothDeviceItem m_items[MAX_BT_DEVICES];
    int m_device_count;
    int m_refresh_counter;
    std::wstring m_tooltip_text;
    std::wstring m_config_dir;

    static BluetoothPlugin m_instance;
};

#ifdef __cplusplus
extern "C" {
#endif
    __declspec(dllexport) ITMPlugin* TMPluginGetInstance();
#ifdef __cplusplus
}
#endif
