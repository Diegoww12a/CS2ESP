#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "AaText.h"
#include "weapon_icons.hpp"

class Draw {
private:
    std::uint32_t* pixels{};
    int width{}, height{};
    AaText type;

    std::uint32_t RGBA(int r, int g, int b, int a = 255) const {
        a = std::clamp(a, 0, 255);
        r = std::clamp(r, 0, 255) * a / 255; g = std::clamp(g, 0, 255) * a / 255; b = std::clamp(b, 0, 255) * a / 255;
        return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(b);
    }

    void Pixel(int x, int y, std::uint32_t color) {
        if (!pixels || (unsigned)x >= (unsigned)width || (unsigned)y >= (unsigned)height) return;
        pixels[(size_t)y * width + x] = color;
    }

    void Digit(int x, int y, int n, std::uint32_t color) {
        static const unsigned char d[10][5] = {{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
        if (n < 0 || n > 9) return;
        for (int r = 0; r < 5; ++r) for (int c = 0; c < 3; ++c) if (d[n][r] & (1 << (2 - c))) Pixel(x + c, y + r, color);
    }

    void Number(int x, int y, int value, std::uint32_t color) {
        value = std::clamp(value, 0, 100);
        if (value == 100) { Digit(x, y, 1, color); Digit(x + 4, y, 0, color); Digit(x + 8, y, 0, color); }
        else if (value >= 10) { Digit(x, y, value / 10, color); Digit(x + 4, y, value % 10, color); }
        else Digit(x, y, value, color);
    }


    const unsigned char* Glyph(char c) const {
        static const unsigned char blank[7]{};
        struct G { char c; unsigned char r[7]; };
        static const G g[] = {
            {'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},
            {'G',{14,17,16,23,17,17,14}},{'H',{17,17,17,31,17,17,17}},{'I',{31,4,4,4,4,4,31}},{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},
            {'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},
            {'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},
            {'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},
            {'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},
            {'-',{0,0,0,31,0,0,0}},{'.',{0,0,0,0,0,6,6}},{'?',{14,17,1,2,4,0,4}},{' ',{0,0,0,0,0,0,0}}
        };
        if (c >= 'a' && c <= 'z') c -= 32;
        for (const auto& e : g) if (e.c == c) return e.r;
        return blank;
    }

public:
    void SetBuffer(std::uint32_t* buffer, int w, int h) { pixels = buffer; width = w; height = h; }
    std::uint32_t Color(int r, int g, int b, int a = 255) const { return RGBA(r, g, b, a); }

    // ---------------- tipografia real ----------------
    int TextW(const char* s, int px, int weight = 400) { return type.Measure(s, px, weight); }
    void Txt(int x, int y, const char* s, std::uint32_t c, int px, int weight = 400, bool shadow = true) {
        type.Draw(pixels, width, height, x, y, s, c, px, weight, shadow ? 175 : 0);
    }
    void TxtCenter(int cx, int y, const char* s, std::uint32_t c, int px, int weight = 400, bool shadow = true) {
        Txt(cx - TextW(s, px, weight) / 2, y, s, c, px, weight, shadow);
    }
    void TxtRight(int rx, int y, const char* s, std::uint32_t c, int px, int weight = 400, bool shadow = true) {
        Txt(rx - TextW(s, px, weight), y, s, c, px, weight, shadow);
    }

    // ---------------- formas redondas ----------------
    void RoundFill(int x, int y, int w, int h, int r, std::uint32_t c) {
        if (!pixels || w <= 0 || h <= 0) return;
        r = std::clamp(r, 0, std::min(w, h) / 2);
        const float rr = (float)(r * r);
        for (int py = 0; py < h; ++py) {
            int inset = 0;
            if (r > 0 && py < r) { const float q = (float)(r - py) - 0.5f; inset = r - (int)std::lround(std::sqrt(std::max(0.0f, rr - q * q))); }
            else if (r > 0 && py >= h - r) { const float q = (float)(py - (h - r)) + 0.5f; inset = r - (int)std::lround(std::sqrt(std::max(0.0f, rr - q * q))); }
            const int yy = y + py;
            if ((unsigned)yy >= (unsigned)height) continue;
            const int x0 = std::max(0, x + inset), x1 = std::min(width, x + w - inset);
            for (int px = x0; px < x1; ++px) pixels[(size_t)yy * width + px] = c;
        }
    }

    void RoundOutline(int x, int y, int w, int h, int r, std::uint32_t c, int thickness = 1) {
        if (!pixels || w <= 0 || h <= 0) return;
        r = std::clamp(r, 0, std::min(w, h) / 2);
        thickness = std::clamp(thickness, 1, std::min(w, h) / 2 + 1);
        const float rr = (float)(r * r);
        for (int py = 0; py < h; ++py) {
            int inset = 0;
            if (r > 0 && py < r) { const float q = (float)(r - py) - 0.5f; inset = r - (int)std::lround(std::sqrt(std::max(0.0f, rr - q * q))); }
            else if (r > 0 && py >= h - r) { const float q = (float)(py - (h - r)) + 0.5f; inset = r - (int)std::lround(std::sqrt(std::max(0.0f, rr - q * q))); }
            const int yy = y + py;
            if ((unsigned)yy >= (unsigned)height) continue;
            const int xL = x + inset, xR = x + w - 1 - inset;
            if (py < thickness || py >= h - thickness) {
                for (int px = std::max(0, xL); px <= std::min(width - 1, xR); ++px) pixels[(size_t)yy * width + px] = c;
            } else {
                for (int t = 0; t < thickness; ++t) {
                    Pixel(xL + t, yy, c);
                    Pixel(xR - t, yy, c);
                }
            }
        }
    }

    void Chip(int cx, int y, int w, int h, int r, std::uint32_t fill, std::uint32_t line) {
        RoundFill(cx - w / 2, y, w, h, r, fill);
        RoundOutline(cx - w / 2, y, w, h, r, line, 1);
    }

    // linha com alpha interpolado (snapline que some na base)
    void FadeLine(int x0, int y0, int x1, int y1, std::uint32_t c0, std::uint32_t c1) {
        if (!pixels) return;
        const int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        const int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        const int steps = std::max(dx, -dy);
        int err = dx + dy, step = 0, x = x0, y = y0;
        for (;;) {
            const float t = steps > 0 ? (float)step / (float)steps : 0.0f;
            const int a = (int)(((c0 >> 24) & 255) * (1.0f - t) + ((c1 >> 24) & 255) * t);
            const int r = (int)(((c0 >> 16) & 255) * (1.0f - t) + ((c1 >> 16) & 255) * t);
            const int g = (int)(((c0 >> 8) & 255) * (1.0f - t) + ((c1 >> 8) & 255) * t);
            const int b = (int)((c0 & 255) * (1.0f - t) + (c1 & 255) * t);
            Pixel(x, y, ((std::uint32_t)std::clamp(a, 0, 255) << 24) |
                        ((std::uint32_t)std::clamp(r, 0, 255) << 16) |
                        ((std::uint32_t)std::clamp(g, 0, 255) << 8) |
                        (std::uint32_t)std::clamp(b, 0, 255));
            if (x == x1 && y == y1) break;
            const int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x += sx; }
            if (e2 <= dx) { err += dx; y += sy; }
            ++step;
        }
    }

    // barra vertical: trilha escura, fantasma do dano, preenchimento com cor cheia
    void HealthBarPro(int x, int y, int h, int hp, float shown, int barW, std::uint32_t high, std::uint32_t low) {
        if (!pixels || h <= 0) return;
        barW = std::max(1, barW);
        hp = std::clamp(hp, 0, 100);
        shown = std::clamp(shown, 0.0f, 100.0f);
        RoundFill(x - 1, y - 1, barW + 2, h + 2, 2, RGBA(0, 0, 0, 200));
        RoundFill(x, y, barW, h, 1, RGBA(10, 12, 14, 210));

        auto lerp = [&](std::uint32_t lo, std::uint32_t hi, float t) {
            const int la = (lo >> 24) & 255, lr = (lo >> 16) & 255, lg = (lo >> 8) & 255, lb = lo & 255;
            const int ha = (hi >> 24) & 255, hr = (hi >> 16) & 255, hg = (hi >> 8) & 255, hb = hi & 255;
            const int a = (int)(la + (ha - la) * t), r = (int)(lr + (hr - lr) * t);
            const int g = (int)(lg + (hg - lg) * t), b = (int)(lb + (hb - lb) * t);
            return ((std::uint32_t)std::clamp(a, 0, 255) << 24) | ((std::uint32_t)std::clamp(r, 0, 255) << 16) |
                   ((std::uint32_t)std::clamp(g, 0, 255) << 8) | (std::uint32_t)std::clamp(b, 0, 255);
        };

        const int ghostH = (int)(h * (shown / 100.0f));
        if (ghostH > 0) RoundFill(x, y + h - ghostH, barW, ghostH, 1, RGBA(255, 255, 255, 72));
        const int fillH = (int)(h * (hp / 100.0f));
        if (fillH > 0) {
            const std::uint32_t c = lerp(low, high, hp / 100.0f);
            RoundFill(x, y + h - fillH, barW, fillH, 1, c);
            if (barW >= 3) {
                const std::uint32_t shine = lerp(low, high, hp / 100.0f);
                Pixel(x, y + h - fillH, ScaleAlpha(shine, 200));
            }
        }
    }

    // mistura premultiplicada — precisa para halo/glow sobre o que já está no buffer
    void BlendPixel(int x, int y, std::uint32_t c) {
        if (!pixels || (unsigned)x >= (unsigned)width || (unsigned)y >= (unsigned)height) return;
        const int sa = (c >> 24) & 255;
        if (!sa) return;
        std::uint32_t* d = &pixels[(size_t)y * width + x];
        if (sa >= 255) { *d = c; return; }
        const int sr = (c >> 16) & 255, sg = (c >> 8) & 255, sb = c & 255;
        const std::uint32_t dv = *d;
        const int da = (dv >> 24) & 255, dr = (dv >> 16) & 255, dg = (dv >> 8) & 255, db = dv & 255;
        const int ia = 255 - sa;
        *d = ((std::uint32_t)std::clamp(sa + da * ia / 255, 0, 255) << 24) |
             ((std::uint32_t)std::clamp(sr + dr * ia / 255, 0, 255) << 16) |
             ((std::uint32_t)std::clamp(sg + dg * ia / 255, 0, 255) << 8) |
             (std::uint32_t)std::clamp(sb + db * ia / 255, 0, 255);
    }

    // cápsula: disco varrido de (x0,y0) a (x1,y1) — UMA passada por pixel.
    // A versão antiga desenhava discos sobrepostos ao longo do eixo (4..10x de
    // overdraw) e comia CPU no jogo. Aqui é distância até o segmento, sem
    // repetir pixel, com borda suave.
    void Capsule(int x0, int y0, int x1, int y1, int r, std::uint32_t c) {
        if (!pixels || r <= 0) return;
        r = std::min(r, 40);
        const int sa = (c >> 24) & 255;
        if (!sa) return;
        const int bx0 = std::min(x0, x1) - r - 1, bx1 = std::max(x0, x1) + r + 1;
        const int by0 = std::min(y0, y1) - r - 1, by1 = std::max(y0, y1) + r + 1;
        if (bx1 < 0 || by1 < 0 || bx0 >= width || by0 >= height) return;
        const int xs = std::max(0, bx0), xe = std::min(width - 1, bx1);
        const int ys = std::max(0, by0), ye = std::min(height - 1, by1);
        const float vx = (float)(x1 - x0), vy = (float)(y1 - y0);
        const float len2 = vx * vx + vy * vy;
        const float inv = len2 > 0.0001f ? 1.0f / len2 : 0.0f;
        const float rad = (float)r;
        // núcleo: cov = 1 quando d <= rad - 1 (sem sqrt)
        const float core = rad - 1.0f;
        const float core2 = core > 0.0f ? core * core : -1.0f;
        const int sr = (c >> 16) & 255, sg = (c >> 8) & 255, sb = c & 255;
        for (int y = ys; y <= ye; ++y) {
            const float py = (float)(y - y0);
            std::uint32_t *row = pixels + (size_t)y * width;
            for (int x = xs; x <= xe; ++x) {
                const float px = (float)(x - x0);
                float t = (px * vx + py * vy) * inv;
                t = std::clamp(t, 0.0f, 1.0f);
                const float dx = px - vx * t, dy = py - vy * t;
                const float d2 = dx * dx + dy * dy;
                float cov;
                if (d2 <= core2) cov = 1.0f;
                else {
                    cov = rad + 0.5f - std::sqrt(d2);
                    if (cov <= 0.0f) continue;
                    if (cov > 1.0f) cov = 1.0f;
                }
                const int a = (int)(sa * cov);
                if (a <= 0) continue;
                const int ia = 255 - a;
                std::uint32_t *d = &row[x];
                if (a >= 255 && ia == 0) { *d = c; continue; }
                const std::uint32_t dv = *d;
                const int da = (dv >> 24) & 255, dr = (dv >> 16) & 255, dg = (dv >> 8) & 255, db = dv & 255;
                const int cr = (int)(sr * cov), cg = (int)(sg * cov), cb = (int)(sb * cov);
                *d = ((std::uint32_t)std::clamp(a + da * ia / 255, 0, 255) << 24) |
                     ((std::uint32_t)std::clamp(cr + dr * ia / 255, 0, 255) << 16) |
                     ((std::uint32_t)std::clamp(cg + dg * ia / 255, 0, 255) << 8) |
                     (std::uint32_t)std::clamp(cb + db * ia / 255, 0, 255);
            }
        }
    }

    void Disc(int cx, int cy, int r, std::uint32_t c) { Capsule(cx, cy, cx, cy, r, c); }

    void ArmorBarPro(int x, int y, int h, int armor, int barW, std::uint32_t color) {        if (armor <= 0 || h <= 0) return;
        barW = std::max(1, barW);
        armor = std::clamp(armor, 0, 100);
        RoundFill(x - 1, y - 1, barW + 2, h + 2, 2, RGBA(0, 0, 0, 180));
        RoundFill(x, y, barW, h, 1, RGBA(10, 12, 14, 190));
        const int fillH = h * armor / 100;
        if (fillH > 0) RoundFill(x, y + h - fillH, barW, fillH, 1, color);
    }

    void Box(int x, int y, int w, int h, std::uint32_t color, int thickness = 1, bool outline = true, std::uint32_t outlineColor = 0xFF000000) {
        if (!pixels || w <= 0 || h <= 0 || thickness <= 0) return;
        if (outline) Box(x - 1, y - 1, w + 2, h + 2, outlineColor, thickness, false);
        for (int t = 0; t < thickness; ++t) {
            int yt = y + t, yb = y + h - 1 - t, xl = x + t, xr = x + w - 1 - t;
            if (yt > yb || xl > xr) break;
            for (int px = xl; px <= xr; ++px) { Pixel(px, yt, color); Pixel(px, yb, color); }
            for (int py = yt; py <= yb; ++py) { Pixel(xl, py, color); Pixel(xr, py, color); }
        }
    }

    void Circle(int cx, int cy, int radius, std::uint32_t color, int thickness = 1) {
    if (!pixels || radius <= 0 || thickness <= 0) return;
    // Algoritmo do círculo de Bresenham
    int x = radius, y = 0;
    int err = 0;
    while (x >= y) {
        // Desenha os 8 pontos simétricos com a espessura
        for (int t = 0; t < thickness; ++t) {
            int r = radius - t;
            if (r < 0) break;
            int xr = r, yr = 0;
            int err2 = 0;
            while (xr >= yr) {
                // Pontos simétricos
                Pixel(cx + xr, cy + yr, color);
                Pixel(cx - xr, cy + yr, color);
                Pixel(cx + xr, cy - yr, color);
                Pixel(cx - xr, cy - yr, color);
                Pixel(cx + yr, cy + xr, color);
                Pixel(cx - yr, cy + xr, color);
                Pixel(cx + yr, cy - xr, color);
                Pixel(cx - yr, cy - xr, color);
                yr++;
                err2 += 2 * yr + 1;
                if (err2 >= 0) {
                    xr--;
                    err2 -= 2 * xr + 1;
                }
            }
        }
        y++;
        err += 2 * y + 1;
        if (err >= 0) {
            x--;
            err -= 2 * x + 1;
        }
    }
}

    void CornerBox(int x, int y, int w, int h, std::uint32_t color, int thickness = 1, bool outline = true, std::uint32_t outlineColor = 0xFF000000) {
        if (!pixels || w <= 0 || h <= 0 || thickness <= 0) return;
        if (outline) CornerBox(x - 1, y - 1, w + 2, h + 2, outlineColor, thickness, false);
        int cw = std::max(4, w / 4), ch = std::max(4, h / 4);
        for (int t = 0; t < thickness; ++t) {
            for (int i = 0; i < cw; ++i) { Pixel(x + i, y + t, color); Pixel(x + w - 1 - i, y + t, color); Pixel(x + i, y + h - 1 - t, color); Pixel(x + w - 1 - i, y + h - 1 - t, color); }
            for (int i = 0; i < ch; ++i) { Pixel(x + t, y + i, color); Pixel(x + w - 1 - t, y + i, color); Pixel(x + t, y + h - 1 - i, color); Pixel(x + w - 1 - t, y + h - 1 - i, color); }
        }
    }

    void FilledBox(int x, int y, int w, int h, int r, int g, int b, int alpha = 150) {
        if (!pixels || w <= 0 || h <= 0) return;
        std::uint32_t color = RGBA(r, g, b, alpha);
        int x1 = std::max(0, x), y1 = std::max(0, y), x2 = std::min(width, x + w), y2 = std::min(height, y + h);
        for (int py = y1; py < y2; ++py) { std::uint32_t* row = pixels + static_cast<size_t>(py) * width; std::fill(row + x1, row + x2, color); }
    }

    void GradientFilledBox(int x, int y, int w, int h, int topR, int topG, int topB, int bottomR, int bottomG, int bottomB, bool fadeMiddle = false, int alpha = 150) {
        if (!pixels || w <= 0 || h <= 0) return;
        int x1 = std::max(0, x), x2 = std::min(width, x + w), y1 = std::max(0, y), y2 = std::min(height, y + h);
        if (x1 >= x2 || y1 >= y2) return;
        for (int py = y1; py < y2; ++py) {
            float t = h > 1 ? static_cast<float>(py - y) / static_cast<float>(h - 1) : 0.0f;
            int r = static_cast<int>(topR + (bottomR - topR) * t), g = static_cast<int>(topG + (bottomG - topG) * t), b = static_cast<int>(topB + (bottomB - topB) * t);
            int a = alpha;
            if (fadeMiddle) { float edge = std::abs(t - 0.5f) * 2.0f; a = static_cast<int>(20.0f + edge * (alpha - 20.0f)); }
            std::uint32_t color = RGBA(r, g, b, a);
            std::uint32_t* row = pixels + static_cast<size_t>(py) * width;
            std::fill(row + x1, row + x2, color);
        }
    }

    void HealthBar(int x, int y, int h, int health, float displayedHealth, int barWidth = 2, bool text = true,
        int highR = 50, int highG = 255, int highB = 90, int highA = 255,
        int lowR = 255, int lowG = 45, int lowB = 45, int lowA = 255) {
        if (!pixels || h <= 0) return;
        health = std::clamp(health, 0, 100); displayedHealth = std::clamp(displayedHealth, 0.0f, 100.0f); barWidth = std::max(barWidth, 1);

        std::uint32_t outline = RGBA(0, 0, 0, 255), background = RGBA(12, 12, 12, 220);
        for (int py = y - 1; py <= y + h; ++py) for (int px = x - 1; px <= x + barWidth; ++px) Pixel(px, py, outline);
        for (int py = y; py < y + h; ++py) for (int px = x; px < x + barWidth; ++px) Pixel(px, py, background);

        int fillH = static_cast<int>(h * (displayedHealth / 100.0f)), fillY = y + h - fillH;
        float t = health / 100.0f;
        int r = static_cast<int>(lowR + (highR - lowR) * t), g = static_cast<int>(lowG + (highG - lowG) * t), b = static_cast<int>(lowB + (highB - lowB) * t), a = static_cast<int>(lowA + (highA - lowA) * t);
        std::uint32_t hp = RGBA(r, g, b, a);
        for (int py = fillY; py < y + h; ++py) for (int px = x; px < x + barWidth; ++px) Pixel(px, py, hp);

        if (text && health > 0 && health < 100 && h >= 20) {
            int textW = health >= 10 ? 7 : 3, tx = x + barWidth / 2 - textW / 2;
            int ty = std::clamp(fillY - 2, y, y + h - 5);
            Number(tx, ty, health, RGBA(255, 255, 255, 255));
        }
    }

    int SmallTextWidth(const char* text) const { return (!text || !*text) ? 0 : (int)std::strlen(text) * 4 - 1; }

    void SmallText(int x, int y, const char* text, std::uint32_t color) {
        if (!text) return;
        static constexpr int rows[5] = {0, 1, 3, 5, 6};
        static constexpr int cols[3] = {0, 2, 4};
        for (int i = 0; text[i]; ++i) {
            const auto* glyph = Glyph(text[i]);
            for (int ry = 0; ry < 5; ++ry)
                for (int rx = 0; rx < 3; ++rx)
                    if (glyph[rows[ry]] & (1 << (4 - cols[rx]))) Pixel(x + i * 4 + rx, y + ry, color);
        }
    }

    void CenterSmallText(int centerX, int y, const char* text, std::uint32_t color, bool shadow = true) {
        int x = centerX - SmallTextWidth(text) / 2;
        if (shadow) SmallText(x + 1, y + 1, text, RGBA(0,0,0,210));
        SmallText(x, y, text, color);
    }

    void Line(int x0, int y0, int x1, int y1, std::uint32_t color, int thickness = 1) {
        thickness = std::clamp(thickness, 1, 3);
        int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
        for (;;) {
            for (int oy = -(thickness / 2); oy <= thickness / 2; ++oy) for (int ox = -(thickness / 2); ox <= thickness / 2; ++ox) Pixel(x0 + ox, y0 + oy, color);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    int TextWidth(const char* text, int scale = 1) const { return (!text || !*text) ? 0 : ((int)std::strlen(text) * 6 - 1) * scale; }

    void Text(int x, int y, const char* text, std::uint32_t color, int scale = 1) {
        if (!text) return; scale = std::clamp(scale, 1, 2);
        for (int i = 0; text[i]; ++i) {
            const auto* rows = Glyph(text[i]);
            for (int ry = 0; ry < 7; ++ry) for (int rx = 0; rx < 5; ++rx) if (rows[ry] & (1 << (4-rx)))
                for (int sy = 0; sy < scale; ++sy) for (int sx = 0; sx < scale; ++sx) Pixel(x + (i*6+rx)*scale + sx, y + ry*scale + sy, color);
        }
    }

    void CenterText(int centerX, int y, const char* text, std::uint32_t color, int scale = 1, bool shadow = true) {
        int x = centerX - TextWidth(text, scale) / 2;
        if (shadow) Text(x + 1, y + 1, text, RGBA(0,0,0,210), scale);
        Text(x, y, text, color, scale);
    }

    void ArmorBar(int x, int y, int h, int armor, int barWidth, std::uint32_t color) {
        if (armor <= 0 || h <= 0) return; armor = std::clamp(armor,0,100); barWidth = std::max(1,barWidth);
        std::uint32_t outline=RGBA(0,0,0,255), bg=RGBA(12,12,12,220);
        for(int py=y-1;py<=y+h;++py) for(int px=x-1;px<=x+barWidth;++px) Pixel(px,py,outline);
        for(int py=y;py<y+h;++py) for(int px=x;px<x+barWidth;++px) Pixel(px,py,bg);
        int fill=h*armor/100, top=y+h-fill; for(int py=top;py<y+h;++py) for(int px=x;px<x+barWidth;++px) Pixel(px,py,color);
    }


    std::uint32_t ScaleAlpha(std::uint32_t color, int alphaScale) const {
        alphaScale = std::clamp(alphaScale, 0, 255);
        std::uint32_t a=((color>>24)&255u)*alphaScale/255u;
        std::uint32_t r=((color>>16)&255u)*alphaScale/255u;
        std::uint32_t g=((color>>8)&255u)*alphaScale/255u;
        std::uint32_t b=(color&255u)*alphaScale/255u;
        return (a<<24)|(r<<16)|(g<<8)|b;
    }

    void Dot(int cx,int cy,int radius,std::uint32_t color) {
        radius=std::clamp(radius,1,4);
        for(int yy=-radius;yy<=radius;++yy) for(int xx=-radius;xx<=radius;++xx)
            if(xx*xx+yy*yy<=radius*radius) Pixel(cx+xx,cy+yy,color);
    }

    void AnimatedTracerBox(int x,int y,int w,int h,std::uint32_t baseColor,std::uint32_t tracerColor,int tracerThickness,float speed,int lengthPercent,bool outline,std::uint32_t outlineColor) {
        if(!pixels||w<2||h<2) return;
        tracerThickness=std::clamp(tracerThickness,1,3); speed=std::clamp(speed,0.25f,3.0f); lengthPercent=std::clamp(lengthPercent,5,65);
        if(outline) Box(x-1,y-1,w+2,h+2,ScaleAlpha(outlineColor,120),1,false);
        // Tracer-only style: no hidden/base guide line under the moving segment.
        const int top=w-1,right=h-1,bottom=w-1,left=h-1,perimeter=std::max(1,top+right+bottom+left);
        // Advance by normalized perimeter progress, not pixels/second.
        // This keeps tracer speed visually constant when camera movement changes box size.
        const double seconds=static_cast<double>(GetTickCount64())/1000.0;
        const double cyclesPerSecond=0.18*static_cast<double>(speed);
        const double phase=std::fmod(seconds*cyclesPerSecond,1.0);
        int head=static_cast<int>(phase*static_cast<double>(perimeter))%perimeter;
        int trail=std::max(3,perimeter*lengthPercent/100);
        auto point=[&](int d,int& px,int& py){d=(d%perimeter+perimeter)%perimeter;if(d<left){px=x;py=y+h-1-d;return;}d-=left;if(d<top){px=x+d;py=y;return;}d-=top;if(d<right){px=x+w-1;py=y+d;return;}d-=right;px=x+w-1-d;py=y+h-1;};
        for(int i=trail;i>=0;--i){int px,py;point(head-i,px,py);int alpha=std::clamp(255-(i*225/std::max(1,trail)),20,255);auto c=ScaleAlpha(tracerColor,alpha);
            for(int t=0;t<tracerThickness;++t){int o=t-(tracerThickness-1)/2;Pixel(px+o,py,c);if(tracerThickness>1)Pixel(px,py+o,c);}
        }
    }

    const MaotawRuntime::WeaponIcons::IconSet* WeaponIconForId(std::uint16_t id) const {
        using namespace MaotawRuntime::WeaponIcons;
        switch(id){
            case 1:return &deagle;case 2:return &elite;case 3:return &fiveseven;case 4:return &glock;case 7:return &ak47;case 8:return &aug;case 9:return &awp;case 10:return &famas;
            case 11:return &g3sg1;case 13:return &galilar;case 14:return &m249;case 16:return &m4a1;case 17:return &mac10;case 19:return &p90;case 23:return &mp5sd;case 24:return &ump45;
            case 25:return &xm1014;case 26:return &bizon;case 27:return &mag7;case 30:return &tec9;case 31:return &taser;case 32:return &p2000;case 33:return &mp7;case 34:return &mp9;
            case 35:return &nova;case 36:return &p250;case 38:return &scar20;case 39:return &sg556;case 40:return &ssg08;case 42:case 59:return &knife;case 49:return &c4;
            case 60:return &m4a1_silencer;case 61:return &usp_silencer;case 63:return &cz75a;case 64:return &revolver;default:return nullptr;
        }
    }

    const MaotawRuntime::WeaponIcons::AlphaSprite& WeaponSpriteForHeight(const MaotawRuntime::WeaponIcons::IconSet& set, int boxH) const {
        if (boxH >= 78) return set.nearIcon; if (boxH >= 44) return set.midIcon; return set.farIcon;
    }

    void WeaponSpriteCentered(int centerX, int y, const MaotawRuntime::WeaponIcons::AlphaSprite& sprite, std::uint32_t color) {
        if (!sprite.alpha) return; int x=centerX-sprite.width/2;
        for(int row=0;row<sprite.height;++row) for(int col=0;col<sprite.width;++col){ std::uint8_t cov=sprite.alpha[row*sprite.width+col]; if(!cov) continue;
            std::uint32_t a=((color>>24)&255u)*cov/255u,r=((color>>16)&255u)*cov/255u,g=((color>>8)&255u)*cov/255u,b=(color&255u)*cov/255u;
            Pixel(x+col,y+row,(a<<24)|(r<<16)|(g<<8)|b); }
    }

};
