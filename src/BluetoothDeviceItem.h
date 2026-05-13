#pragma once
#include "PluginInterface.h"
#include "BluetoothManager.h"

class BluetoothDeviceItem : public IPluginItem
{
public:
    BluetoothDeviceItem();

    // Bind this item to a device info slot
    void SetDevice(BTDeviceInfo* device);
    BTDeviceInfo* GetDevice() { return m_device; }
    bool IsActive() const { return m_device != nullptr && m_device->active; }

    // IPluginItem overrides
    virtual const wchar_t* GetItemName() const override;
    virtual const wchar_t* GetItemId() const override;
    virtual const wchar_t* GetItemLableText() const override;
    virtual const wchar_t* GetItemValueText() const override;
    virtual const wchar_t* GetItemValueSampleText() const override;
    virtual bool IsCustomDraw() const override;
    virtual int GetItemWidthEx(void* hDC) const override;
    virtual void DrawItem(void* hDC, int x, int y, int w, int h, bool dark_mode) override;
    virtual int OnMouseEvent(MouseEventType type, int x, int y, void* hWnd, int flag) override;

private:
    BTDeviceInfo* m_device;
};
