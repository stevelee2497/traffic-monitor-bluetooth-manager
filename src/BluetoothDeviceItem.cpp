#include "BluetoothDeviceItem.h"
#include <windows.h>

// Menu command IDs
#define IDM_BT_CONNECT    40001
#define IDM_BT_DISCONNECT 40002

BluetoothDeviceItem::BluetoothDeviceItem()
    : m_device(nullptr)
{
}

void BluetoothDeviceItem::SetDevice(BTDeviceInfo* device)
{
    m_device = device;
}

const wchar_t* BluetoothDeviceItem::GetItemName() const
{
    if (m_device != nullptr && m_device->active)
        return m_device->name.c_str();
    return L"BT Device";
}

const wchar_t* BluetoothDeviceItem::GetItemId() const
{
    if (m_device != nullptr && m_device->active)
        return m_device->id_str;
    return L"BTUnknown";
}

const wchar_t* BluetoothDeviceItem::GetItemLableText() const
{
    if (m_device != nullptr && m_device->active)
        return m_device->name.c_str();
    return L"BT";
}

const wchar_t* BluetoothDeviceItem::GetItemValueText() const
{
    if (m_device != nullptr && m_device->active)
        return m_device->value_text;
    return L"N/A";
}

const wchar_t* BluetoothDeviceItem::GetItemValueSampleText() const
{
    return L"100%";
}

bool BluetoothDeviceItem::IsCustomDraw() const
{
    return true;
}

int BluetoothDeviceItem::GetItemWidthEx(void* hDC) const
{
    HDC hdc = static_cast<HDC>(hDC);

    // Get text metrics for the current font (used by value text)
    TEXTMETRICW tm;
    GetTextMetricsW(hdc, &tm);
    int iconWidth = tm.tmHeight;  // icon is square, matching text height
    int padding = 3;

    // Measure sample value text with the current font
    const wchar_t* sample = GetItemValueSampleText();
    SIZE textSize = {};
    GetTextExtentPoint32W(hdc, sample, (int)wcslen(sample), &textSize);

    return iconWidth + padding + textSize.cx;
}

void BluetoothDeviceItem::DrawItem(void* hDC, int x, int y, int w, int h, bool dark_mode)
{
    HDC hdc = static_cast<HDC>(hDC);

    int oldBkMode = SetBkMode(hdc, TRANSPARENT);
    HFONT hOrigFont = (HFONT)GetCurrentObject(hdc, OBJ_FONT);

    // --- Draw Bluetooth icon ---
    // Blue when connected, gray when disconnected
    COLORREF iconColor;
    if (m_device && m_device->connected)
        iconColor = RGB(0, 120, 215);
    else
        iconColor = dark_mode ? RGB(128, 128, 128) : RGB(160, 160, 160);

    COLORREF oldColor = SetTextColor(hdc, iconColor);

    HFONT hIconFont = CreateFontW(h, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe MDL2 Assets");

    SelectObject(hdc, hIconFont);

    // U+E702 = Bluetooth icon in Segoe MDL2 Assets
    wchar_t btIcon[] = { 0xE702, 0 };
    SIZE iconSize = {};
    GetTextExtentPoint32W(hdc, btIcon, 1, &iconSize);
    int iconY = y + (h - iconSize.cy) / 2;
    TextOutW(hdc, x, iconY, btIcon, 1);

    int textX = x + iconSize.cx + 3;

    // --- Draw value text with original font ---
    SelectObject(hdc, hOrigFont);
    DeleteObject(hIconFont);

    COLORREF valueColor = dark_mode ? RGB(255, 255, 255) : RGB(0, 0, 0);
    SetTextColor(hdc, valueColor);

    const wchar_t* valueText = GetItemValueText();
    SIZE valSize = {};
    GetTextExtentPoint32W(hdc, valueText, (int)wcslen(valueText), &valSize);
    int textY = y + (h - valSize.cy) / 2;
    TextOutW(hdc, textX, textY, valueText, (int)wcslen(valueText));

    // Restore DC state
    SetTextColor(hdc, oldColor);
    SetBkMode(hdc, oldBkMode);
}

int BluetoothDeviceItem::OnMouseEvent(MouseEventType type, int x, int y, void* hWnd, int flag)
{
    if (type != MT_RCLICKED)
        return 0;

    if (m_device == nullptr || !m_device->active)
        return 0;

    HWND hwnd = static_cast<HWND>(hWnd);

    // Create popup menu
    HMENU hMenu = CreatePopupMenu();
    if (hMenu == nullptr)
        return 0;

    // Add device name as disabled header
    AppendMenuW(hMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, m_device->name.c_str());
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);

    if (m_device->connected)
    {
        // Show battery info if available
        if (m_device->battery_percent >= 0)
        {
            wchar_t batteryText[64];
            swprintf_s(batteryText, L"Battery: %d%%", m_device->battery_percent);
            AppendMenuW(hMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, batteryText);
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        }
        AppendMenuW(hMenu, MF_STRING, IDM_BT_DISCONNECT, L"Disconnect");
    }
    else
    {
        AppendMenuW(hMenu, MF_STRING, IDM_BT_CONNECT, L"Connect");
    }

    // Get cursor position for the menu
    POINT pt;
    GetCursorPos(&pt);

    // Show the menu and wait for selection
    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTBUTTON,
        pt.x, pt.y, 0, hwnd, nullptr);

    DestroyMenu(hMenu);

    if (cmd == IDM_BT_CONNECT)
    {
        BluetoothManager::ConnectDevice(m_device->address);
        // Refresh status after attempting connect
        BluetoothManager::RefreshConnectionStatus(*m_device);
    }
    else if (cmd == IDM_BT_DISCONNECT)
    {
        BluetoothManager::DisconnectDevice(m_device->address);
        // Refresh status after attempting disconnect
        BluetoothManager::RefreshConnectionStatus(*m_device);
    }

    return 1; // We handled the right-click, prevent TrafficMonitor's default menu
}
