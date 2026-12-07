#include "overlay.h"
#include "esp/esp.h"
#include <dwmapi.h>

HWND Overlay::hwnd = nullptr;
HDC Overlay::hdc = nullptr;
HDC Overlay::memDC = nullptr;
HBITMAP Overlay::hBitmap = nullptr;
int Overlay::width = 0;
int Overlay::height = 0;

bool Overlay::Create(HINSTANCE hInstance) {
    width = GetSystemMetrics(SM_CXSCREEN);
    height = GetSystemMetrics(SM_CYSCREEN);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(0, 0, 0));
    wc.lpszClassName = L"OverlayClass";
    RegisterClassExW(&wc);

    hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
        L"OverlayClass", L"", WS_POPUP,
        0, 0, width, height, NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return false;

    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    MARGINS margins = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    hdc = ::GetDC(hwnd);
    memDC = CreateCompatibleDC(hdc);
    hBitmap = CreateCompatibleBitmap(hdc, width, height);
    SelectObject(memDC, hBitmap);

    return true;
}

void Overlay::Destroy() {
    if (hBitmap) DeleteObject(hBitmap);
    if (memDC) DeleteDC(memDC);
    if (hdc) ::ReleaseDC(hwnd, hdc);
    if (hwnd) DestroyWindow(hwnd);
    hwnd = nullptr;
}

void Overlay::Redraw() {
    if (!hwnd || !memDC) return;

    RECT rect = { 0, 0, width, height };
    HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(memDC, &rect, black);
    DeleteObject(black);

    ESP::Render();

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}
