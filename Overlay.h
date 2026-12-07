#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>
#include <cstring>

class Overlay
{
private:
    HWND window{};
    HDC memoryDC{};
    HBITMAP bitmap{}, oldBitmap{};
    std::uint32_t *pixels{};
    int width{}, height{};
    bool running = true;
    bool interactive = false;
    HWND previousForeground{};
    int cursorShowAdjust{};
    int wheelDelta{};
    bool rawWheel = false;
    ULONGLONG lastWheelMs = 0;
    int frameCounter{}; // para reafirmar topmost periodicamente

    inline static HHOOK wheelHook = nullptr;
    inline static Overlay *wheelOwner = nullptr;

    static LRESULT CALLBACK WheelProc(int code, WPARAM wParam, LPARAM lParam)
    {
        if (code == HC_ACTION && wParam == WM_MOUSEWHEEL && wheelOwner && wheelOwner->interactive)
        {
            const auto *info = reinterpret_cast<const MSLLHOOKSTRUCT *>(lParam);
            wheelOwner->wheelDelta += GET_WHEEL_DELTA_WPARAM(info->mouseData);
            return 1; // menu aberto: não deixa o jogo dar zoom junto
        }
        return CallNextHookEx(wheelHook, code, wParam, lParam);
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        Overlay *overlay = reinterpret_cast<Overlay *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

        if (msg == WM_NCCREATE)
        {
            auto *create = reinterpret_cast<CREATESTRUCTW *>(lParam);
            overlay = static_cast<Overlay *>(create->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(overlay));
        }

        if (overlay && msg == WM_DESTROY)
        {
            overlay->running = false;
            PostQuitMessage(0);
            return 0;
        }
        if (overlay && msg == WM_INPUT)
        {
            // Reserva: só conta quando o hook global não subiu. Com as duas
            // fontes ativas o passo dobra e a lista pula dois itens por notch.
            if (!wheelHook)
            {
                UINT size = 0;
                GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
                if (size > 0 && size <= sizeof(RAWINPUT))
                {
                    RAWINPUT ri{};
                    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, &ri, &size, sizeof(RAWINPUTHEADER)) == size &&
                        ri.header.dwType == RIM_TYPEMOUSE)
                    {
                        if (ri.data.mouse.usButtonFlags & RI_MOUSE_WHEEL)
                            overlay->wheelDelta += static_cast<short>(ri.data.mouse.usButtonData);
                    }
                }
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
        if (overlay && msg == WM_MOUSEWHEEL)
        {
            if (!wheelHook && !overlay->rawWheel)
                overlay->wheelDelta += GET_WHEEL_DELTA_WPARAM(wParam);
            return 0;
        }

        if (msg == WM_ERASEBKGND)
            return 1;
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    bool CreateBuffer()    {
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = width;
        bmi.bmiHeader.biHeight = -height;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void *memory{};
        HDC screenDC = GetDC(nullptr);
        bitmap = CreateDIBSection(screenDC, &bmi, DIB_RGB_COLORS, &memory, nullptr, 0);
        ReleaseDC(nullptr, screenDC);

        if (!bitmap || !memory)
            return false;

        memoryDC = CreateCompatibleDC(nullptr);
        if (!memoryDC)
            return false;

        oldBitmap = static_cast<HBITMAP>(SelectObject(memoryDC, bitmap));
        pixels = static_cast<std::uint32_t *>(memory);
        return true;
    }

    // Hook global e raw input só existem enquanto o menu está aberto.
    // Pendurado em jogo, o WH_MOUSE_LL segura cada evento de mouse na thread do
    // overlay e o mouse fica pesado. Fechado, não encosta em nada.
    void SetWheelCapture(bool on)
    {
        if (on)
        {
            RAWINPUTDEVICE rid{};
            rid.usUsagePage = 0x01; // Generic Desktop
            rid.usUsage = 0x02;     // Mouse
            rid.dwFlags = RIDEV_INPUTSINK;
            rid.hwndTarget = window;
            rawWheel = RegisterRawInputDevices(&rid, 1, sizeof(rid)) != FALSE;
            if (!wheelHook)
            {
                wheelOwner = this;
                wheelHook = SetWindowsHookExW(WH_MOUSE_LL, WheelProc, GetModuleHandleW(nullptr), 0);
            }
        }
        else
        {
            if (wheelHook)
            {
                UnhookWindowsHookEx(wheelHook);
                wheelHook = nullptr;
            }
            wheelOwner = nullptr;
            if (rawWheel)
            {
                RAWINPUTDEVICE rid{};
                rid.usUsagePage = 0x01;
                rid.usUsage = 0x02;
                rid.dwFlags = RIDEV_REMOVE;
                rid.hwndTarget = nullptr;
                RegisterRawInputDevices(&rid, 1, sizeof(rid));
                rawWheel = false;
            }
            wheelDelta = 0;
        }
    }

public:
    bool Create(HINSTANCE instance)
    {
        width = GetSystemMetrics(SM_CXSCREEN);
        height = GetSystemMetrics(SM_CYSCREEN);

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = instance;
        wc.lpszClassName = L"GDIOverlayClass";
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        RegisterClassExW(&wc);

        window = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            wc.lpszClassName, L"Overlay", WS_POPUP,
            0, 0, width, height,
            nullptr, nullptr, instance, this);

        if (!window || !CreateBuffer())
            return false;

        ShowWindow(window, SW_SHOW);
        SetWindowPos(window, HWND_TOPMOST, 0, 0, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);

        // O scroll só é capturado enquanto o menu está aberto (SetMenuInteractive).
        // Fora isso o processo não encosta em nenhum caminho de mouse: hook global
        // pendurado deixa o mouse do jogo pesado.
        return true;
    }

    bool Update()
    {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                running = false;
                return false;
            }

            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        return running;
    }

    void BeginFrame()
    {
        std::memset(pixels, 0, static_cast<size_t>(width) * height * sizeof(std::uint32_t));
    }

    void Present()
    {
        // Reafirma topmost apenas a cada 60 frames — fazer isso a cada frame
        // força reordenação de z-order do Windows e adiciona ~1-5ms de delay.
        if (++frameCounter >= 60)
        {
            frameCounter = 0;
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }

        POINT dst{0, 0};
        POINT src{0, 0};
        SIZE size{width, height};

        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.BlendFlags = 0;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;

        UpdateLayeredWindow(
            window,
            nullptr,
            &dst,
            &size,
            memoryDC,
            &src,
            0,
            &blend,
            ULW_ALPHA);
    }

    void SetMenuInteractive(bool enabled)
    {
        if (!window || interactive == enabled)
            return;
        interactive = enabled;
        SetWheelCapture(enabled);

        LONG_PTR ex = GetWindowLongPtrW(window, GWL_EXSTYLE);
        if (enabled)
        {
            previousForeground = GetForegroundWindow();
            ex &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
            SetWindowLongPtrW(window, GWL_EXSTYLE, ex);
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);

            DWORD currentThread = GetCurrentThreadId();
            DWORD foregroundThread = previousForeground ? GetWindowThreadProcessId(previousForeground, nullptr) : 0;
            bool attached = foregroundThread && foregroundThread != currentThread && AttachThreadInput(currentThread, foregroundThread, TRUE);
            SetForegroundWindow(window);
            SetActiveWindow(window);
            SetFocus(window);
            if (attached)
                AttachThreadInput(currentThread, foregroundThread, FALSE);

            cursorShowAdjust = 0;
            int cursorCount{};
            do
            {
                cursorCount = ShowCursor(TRUE);
                ++cursorShowAdjust;
            } while (cursorCount < 0);
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        }
        else
        {
            ex |= WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
            SetWindowLongPtrW(window, GWL_EXSTYLE, ex);
            SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);

            while (cursorShowAdjust-- > 0)
                ShowCursor(FALSE);
            cursorShowAdjust = 0;
            if (previousForeground && IsWindow(previousForeground))
                SetForegroundWindow(previousForeground);
            previousForeground = nullptr;
        }
    }

    std::uint32_t *Pixels() { return pixels; }
    int Width() const { return width; }
    int Height() const { return height; }
    bool HasWheelHook() const { return wheelHook != nullptr; }
    bool HasRawWheel() const { return rawWheel; }
    int ConsumeWheelDelta()
    {
        int d = wheelDelta;
        wheelDelta = 0;
        return d;
    }

    void Destroy()
    {
        if (wheelHook)
        {
            UnhookWindowsHookEx(wheelHook);
            wheelHook = nullptr;
        }
        wheelOwner = nullptr;
        if (rawWheel)
        {
            RAWINPUTDEVICE rid{};
            rid.usUsagePage = 0x01;
            rid.usUsage = 0x02;
            rid.dwFlags = RIDEV_REMOVE;
            rid.hwndTarget = nullptr;
            RegisterRawInputDevices(&rid, 1, sizeof(rid));
            rawWheel = false;
        }
        if (memoryDC && oldBitmap)
            SelectObject(memoryDC, oldBitmap);
        if (bitmap)
            DeleteObject(bitmap);
        if (memoryDC)
            DeleteDC(memoryDC);
        if (window)
            DestroyWindow(window);

        window = nullptr;
        memoryDC = nullptr;
        bitmap = nullptr;
        oldBitmap = nullptr;
        pixels = nullptr;
    }

    ~Overlay()
    {
        Destroy();
    }
};