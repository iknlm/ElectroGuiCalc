#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
#include "Resource.h"

#pragma comment(lib, "shell32.lib")

namespace tray_icon {
    inline constexpr UINT kCallbackMessage = WM_APP + 0x51;
    inline constexpr UINT kIconId = 1;
    inline constexpr UINT kOpenCommand = 0x7101;
    inline constexpr UINT kHideCommand = 0x7102;
    inline constexpr UINT kExitCommand = 0x7103;

    inline bool& IsAdded() {
        static bool added = false;
        return added;
    }

    inline void SetAppUserModelId(const wchar_t* appId) {
        if (appId && *appId)
            (void)::SetCurrentProcessExplicitAppUserModelID(appId);
    }

    inline HICON LoadBigIcon(HINSTANCE instance) {
        return ::LoadIconW(instance, MAKEINTRESOURCEW(IDI_ELECTROGUICALC));
    }

    inline HICON LoadSmallIcon(HINSTANCE instance) {
        HICON icon = ::LoadIconW(instance, MAKEINTRESOURCEW(IDI_SMALL));
        return icon ? icon : LoadBigIcon(instance);
    }

    inline void ShowMainWindow(HWND hwnd) {
        if (!hwnd || !::IsWindow(hwnd))
            return;
        if (::IsIconic(hwnd))
            ::ShowWindow(hwnd, SW_RESTORE);
        else
            ::ShowWindow(hwnd, SW_SHOW);
        ::BringWindowToTop(hwnd);
        ::SetForegroundWindow(hwnd);
    }

    inline void ShowContextMenu(HWND hwnd) {
        HMENU menu = ::CreatePopupMenu();
        if (!menu)
            return;

        ::AppendMenuW(menu, MF_STRING, kOpenCommand, L"Открыть / Open");
        ::AppendMenuW(menu, MF_STRING, kHideCommand, L"Скрыть / Hide");
        ::AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(menu, MF_STRING, kExitCommand, L"Выход / Exit");

        POINT point{};
        ::GetCursorPos(&point);
        ::SetForegroundWindow(hwnd);
        const UINT command = ::TrackPopupMenu(
            menu,
            TPM_RETURNCMD | TPM_RIGHTBUTTON,
            point.x, point.y, 0, hwnd, nullptr);

        ::DestroyMenu(menu);
        ::PostMessageW(hwnd, WM_NULL, 0, 0);

        switch (command) {
        case kOpenCommand:
            ShowMainWindow(hwnd);
            break;
        case kHideCommand:
            ::ShowWindow(hwnd, SW_HIDE);
            break;
        case kExitCommand:
            ::PostMessageW(hwnd, WM_CLOSE, 0, 0);
            break;
        default:
            break;
        }
    }

    inline bool Add(HWND hwnd, HINSTANCE instance, const wchar_t* tooltip) {
        if (!hwnd || !::IsWindow(hwnd))
            return false;
        if (IsAdded())
            return true;

        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = hwnd;
        data.uID = kIconId;
        data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        data.uCallbackMessage = kCallbackMessage;
        data.hIcon = LoadSmallIcon(instance);
        if (!data.hIcon)
            return false;

        ::lstrcpynW(data.szTip, tooltip ? tooltip : L"ElectroGuiCalc",
            static_cast<int>(sizeof(data.szTip) / sizeof(data.szTip[0])));

        if (!::Shell_NotifyIconW(NIM_ADD, &data))
            return false;

        data.uVersion = NOTIFYICON_VERSION_4;
        (void)::Shell_NotifyIconW(NIM_SETVERSION, &data);
        IsAdded() = true;
        return true;
    }

    inline void Remove(HWND hwnd) {
        if (!IsAdded() || !hwnd)
            return;

        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = hwnd;
        data.uID = kIconId;
        (void)::Shell_NotifyIconW(NIM_DELETE, &data);
        IsAdded() = false;
    }

    inline bool HandleMessage(HWND hwnd, UINT message, WPARAM, LPARAM lParam) {
        if (message != kCallbackMessage || !IsAdded())
            return false;

        const UINT event = LOWORD(lParam);
        switch (event) {
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
        case NIN_SELECT:
        case NIN_KEYSELECT:
            ShowMainWindow(hwnd);
            return true;

        case WM_RBUTTONUP:
        case WM_CONTEXTMENU:
            ShowContextMenu(hwnd);
            return true;

        default:
            return false;
        }
    }
} // namespace tray_icon
