#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <string>

// Texto do ESP. Rasteriza com GDI em 2x e reduz por média de caixa, igual ao
// menu — sem isso o mundo fica com fonte de bitmap serrilhada.
class AaText
{
public:
    static constexpr int SS = 2;
    static constexpr int TMPW = 768;
    static constexpr int TMPH = 96;

    void Init()
    {
        if (dc)
            return;
        HDC screen = GetDC(nullptr);
        dc = CreateCompatibleDC(screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = TMPW;
        bi.bmiHeader.biHeight = -TMPH;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void *mem = nullptr;
        bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &mem, nullptr, 0);
        ReleaseDC(nullptr, screen);
        if (!dc || !bmp)
            return;
        old = static_cast<HBITMAP>(SelectObject(dc, bmp));
        bits = static_cast<std::uint32_t *>(mem);
        SetBkMode(dc, TRANSPARENT);

        wchar_t module[MAX_PATH]{};
        GetModuleFileNameW(nullptr, module, MAX_PATH);
        std::wstring path(module);
        const size_t slash = path.find_last_of(L"\\/");
        const std::wstring dir = (slash == std::wstring::npos) ? L"." : path.substr(0, slash);
        const std::wstring fontDir = dir + L"\\assets\\";
        loaded += AddFontResourceExW((fontDir + L"Inter-Regular.ttf").c_str(), FR_PRIVATE, nullptr);
        loaded += AddFontResourceExW((fontDir + L"Inter-Semibold.ttf").c_str(), FR_PRIVATE, nullptr);
    }

    int Measure(const char *text, int px, int weight)
    {
        Init();
        if (!text || !*text || !dc)
            return 0;
        wchar_t w[192]{};
        MultiByteToWideChar(CP_UTF8, 0, text, -1, w, 192);
        const int n = (int)wcslen(w);
        if (n <= 0)
            return 0;
        HGDIOBJ prev = SelectObject(dc, FontFor(px, weight));
        SIZE sz{};
        GetTextExtentPoint32W(dc, w, n, &sz);
        SelectObject(dc, prev);
        return (sz.cx + SS - 1) / SS;
    }

    // shadowAlpha 0 = sem sombra. Cor entra premultiplicada (padrão do buffer).
    int Draw(std::uint32_t *pixels, int W, int H, int x, int y, const char *text,
             std::uint32_t color, int px, int weight, int shadowAlpha = 0)
    {
        if (!text || !*text)
            return 0;
        Init();
        if (!bits)
            return 0;
        wchar_t w[192]{};
        MultiByteToWideChar(CP_UTF8, 0, text, -1, w, 192);
        const int n = (int)wcslen(w);
        if (n <= 0)
            return 0;

        HGDIOBJ prev = SelectObject(dc, FontFor(px, weight));
        SIZE sz{};
        GetTextExtentPoint32W(dc, w, n, &sz);
        const int scx = sz.cx, scy = sz.cy;
        const int maxr = std::min(TMPW - 4, scx + 4);
        const int maxb = std::min(TMPH - 4, scy + 4);
        RECT rc{0, 0, maxr, maxb};
        FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        SetTextColor(dc, RGB(255, 255, 255));
        TextOutW(dc, 0, 0, w, n);
        SelectObject(dc, prev);

        const int ow = (scx + SS - 1) / SS;
        const int oh = (scy + SS - 1) / SS;
        if (ow <= 0 || oh <= 0)
            return 0;

        if (shadowAlpha > 0)
            Blit(pixels, W, H, x + 1, y + 1, ow, oh, (std::uint32_t)shadowAlpha << 24, 255);
        Blit(pixels, W, H, x, y, ow, oh, color, 255);
        return ow;
    }

private:
    struct Face
    {
        int px{};
        int weight{};
        HFONT font{};
    };

    HDC dc{};
    HBITMAP bmp{}, old{};
    std::uint32_t *bits{};
    int loaded{};
    Face faces[12]{};

    HFONT FontFor(int px, int weight)
    {
        px = std::clamp(px, 8, 40);
        weight = weight >= 600 ? 600 : 400;
        for (auto &f : faces)
            if (f.font && f.px == px && f.weight == weight)
                return f.font;
        Face *slot = nullptr;
        for (auto &f : faces)
            if (!f.font) { slot = &f; break; }
        if (!slot)
        {
            slot = &faces[0];
            DeleteObject(slot->font);
        }
        const wchar_t *family = loaded > 0 ? (weight >= 600 ? L"Inter SemiBold" : L"Inter") : L"Segoe UI";
        slot->px = px;
        slot->weight = weight;
        slot->font = CreateFontW(px * SS, 0, 0, 0, weight >= 600 ? FW_SEMIBOLD : FW_NORMAL,
                                 FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, family);
        return slot->font;
    }

    void Blit(std::uint32_t *pixels, int W, int H, int dx0, int dy0, int ow, int oh,
              std::uint32_t color, int alphaScale)
    {
        const int ta = (int)std::min(255u, (color >> 24) & 255u) * alphaScale / 255;
        if (ta <= 0)
            return;
        const int tr = (int)((color >> 16) & 255u) * alphaScale / 255;
        const int tg = (int)((color >> 8) & 255u) * alphaScale / 255;
        const int tb = (int)(color & 255u) * alphaScale / 255;
        for (int oy = 0; oy < oh; ++oy)
        {
            const int dy = dy0 + oy;
            if ((unsigned)dy >= (unsigned)H)
                continue;
            for (int ox = 0; ox < ow; ++ox)
            {
                const int dx = dx0 + ox;
                if ((unsigned)dx >= (unsigned)W)
                    continue;
                int sum = 0;
                for (int ky = 0; ky < SS; ++ky)
                {
                    const std::uint32_t *row = bits + (size_t)(oy * SS + ky) * TMPW + ox * SS;
                    for (int kx = 0; kx < SS; ++kx)
                        sum += row[kx] & 255;
                }
                const int cov = sum / (SS * SS);
                if (!cov)
                    continue;
                std::uint32_t *d = &pixels[(size_t)dy * W + dx];
                const std::uint32_t dst = *d;
                const int da = (dst >> 24) & 255, dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
                const int k = cov * ta / 255;
                const int inv = 255 - k;
                const int na = ta * cov / 255 + da * inv / 255;
                const int nr = tr * cov / 255 + dr * inv / 255;
                const int ng = tg * cov / 255 + dg * inv / 255;
                const int nb = tb * cov / 255 + db * inv / 255;
                *d = ((std::uint32_t)std::clamp(na, 0, 255) << 24) |
                     ((std::uint32_t)std::clamp(nr, 0, 255) << 16) |
                     ((std::uint32_t)std::clamp(ng, 0, 255) << 8) |
                     (std::uint32_t)std::clamp(nb, 0, 255);
            }
        }
    }
};
