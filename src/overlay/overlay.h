#pragma once
#include <windows.h>

class Overlay {
public:
    static bool Create(HINSTANCE hInstance);
    static void Destroy();
    static void Redraw();
    static HWND GetWindow() { return hwnd; }
    static HDC GetDC() { return hdc; }
    static HDC GetMemDC() { return memDC; }
    static int GetWidth() { return width; }
    static int GetHeight() { return height; }

private:
    static HWND hwnd;
    static HDC hdc;
    static HDC memDC;
    static HBITMAP hBitmap;
    static int width, height;
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
};
