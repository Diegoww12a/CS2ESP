#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>
#include <algorithm>
#include <array>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include <cmath>
#include <string>
#include <vector>
#include <functional>
#include "Settings.h"

// Menu light/soft no estilo reztools: shell cinza, painel branco, cards,
// toggles arredondados, tipografia Segoe UI. Mesma API pública do menu antigo.
class Menu {
public:
    enum class ColorTarget { None, Box, Outline, Tracer, FillTop, FillBottom, FillBody, HealthHigh, HealthLow, Skeleton, Snapline, Name, Armor, Weapon, Distance, AimbotFovCircle };
    enum class CaptureTarget { None, CloseKey, PanicKey, AimbotKey };
    enum class Tab { Assistencia = 0, Visuais, Diversos, Mundo, Perfis, Config, Count };

private:
    std::uint32_t* pixels{};
    int screenW{}, screenH{};
    bool open = false, dragging = false, pickerDragging = false, scrollDragging = false;
    bool sliderDragging = false, captureArmed = false, panicRequested = false, clipContent = false;
    ColorTarget colorTarget = ColorTarget::None;
    CaptureTarget captureTarget = CaptureTarget::None;
    Tab tab = Tab::Assistencia;
    int x = 60, y = 40, dragX{}, dragY{}, mouseX = -1, mouseY = -1;
    int pickerPart = -1, scrollOffset = 0, wheelPending = 0;
    int savedFlash = 0;
    float fpsShow = 0;
    bool aimingShow = false;
    std::function<void(float)> sliderSet;
    float sliderBaseN = 0;
    int sliderTrackX = 0, sliderTrackW = 160;

    // ---------------- layout ----------------
    static constexpr int windowW = 700, windowH = 500;
    static constexpr int topH = 52, sideW = 166;
    static constexpr int contentX0 = sideW + 18;              // 184
    static constexpr int contentW = windowW - contentX0 - 18; // 498
    static constexpr int pickerW = 248, pickerH = 164;
    static constexpr int toggleW = 38, toggleH = 20;

    // ---------------- palette (premultiplied RGBA) ----------------
    std::uint32_t RGBA(int r, int g, int b, int a = 255) const {
        a = std::clamp(a, 0, 255);
        r = std::clamp(r, 0, 255) * a / 255;
        g = std::clamp(g, 0, 255) * a / 255;
        b = std::clamp(b, 0, 255) * a / 255;
        return ((std::uint32_t)a << 24) | ((std::uint32_t)r << 16) | ((std::uint32_t)g << 8) | (std::uint32_t)b;
    }
    std::uint32_t Accent() const {
        switch (Settings::MenuTheme::accent & 3) {
        case 1: return RGBA(0, 168, 219);
        case 2: return RGBA(27, 163, 118);
        case 3: return RGBA(126, 92, 240);
        default: return RGBA(56, 107, 242);
        }
    }
    std::uint32_t AccentSoft(int a) const {
        switch (Settings::MenuTheme::accent & 3) {
        case 1: return RGBA(0, 168, 219, a);
        case 2: return RGBA(27, 163, 118, a);
        case 3: return RGBA(126, 92, 240, a);
        default: return RGBA(56, 107, 242, a);
        }
    }
    std::uint32_t Ink() const { return RGBA(27, 27, 29); }
    std::uint32_t Muted() const { return RGBA(104, 106, 114); }
    std::uint32_t Paper() const { return RGBA(255, 255, 255); }
    std::uint32_t Shell() const { return RGBA(232, 232, 235); }
    std::uint32_t Panel() const { return RGBA(249, 249, 250); }
    std::uint32_t Sidebar() const { return RGBA(243, 243, 245); }
    std::uint32_t Wash() const { return RGBA(241, 241, 244); }
    std::uint32_t Line() const { return RGBA(230, 230, 234); }
    std::uint32_t LineSoft() const { return RGBA(237, 237, 240); }
    std::uint32_t Slate() const { return RGBA(59, 63, 74); }
    std::uint32_t Chevron() const { return RGBA(140, 142, 150); }

    // ---------------- fonts ----------------
    HDC tmpDC = nullptr; HBITMAP tmpBmp = nullptr, tmpOld = nullptr;
    std::uint32_t* tmpBits = nullptr;
    static constexpr int SS = 2; // supersample: texto desenhado em 2x e reduzido
    static constexpr int TMPW = 2048, TMPH = 160;
    HFONT fReg = nullptr, fBold = nullptr, fBig = nullptr, fSmall = nullptr;

    bool interLoaded = false;
    std::wstring exeDir;
    void InitFonts() {
        if (tmpDC) return;
        HDC scr = GetDC(nullptr);
        tmpDC = CreateCompatibleDC(scr);
        BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = TMPW; bi.bmiHeader.biHeight = -TMPH;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void* mem = nullptr;
        tmpBmp = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &mem, nullptr, 0);
        ReleaseDC(nullptr, scr);
        tmpOld = (HBITMAP)SelectObject(tmpDC, tmpBmp);
        tmpBits = (std::uint32_t*)mem;
        SetBkMode(tmpDC, TRANSPARENT);

        wchar_t module[MAX_PATH]{};
        GetModuleFileNameW(nullptr, module, MAX_PATH);
        std::wstring path(module);
        const size_t slash = path.find_last_of(L"\\/");
        exeDir = (slash == std::wstring::npos) ? L"." : path.substr(0, slash);
        const std::wstring fontDir = exeDir + L"\\assets\\";
        int loaded = 0;
        loaded += AddFontResourceExW((fontDir + L"Inter-Regular.ttf").c_str(), FR_PRIVATE, nullptr);
        loaded += AddFontResourceExW((fontDir + L"Inter-Semibold.ttf").c_str(), FR_PRIVATE, nullptr);
        loaded += AddFontResourceExW((fontDir + L"Inter-Display.ttf").c_str(), FR_PRIVATE, nullptr);
        interLoaded = loaded > 0;

        // famílias reais dos TTFs: "Inter", "Inter SemiBold", "Inter 20pt".
        // "Inter Display" não existe — caía no bitmap MS Sans Serif (texto serrilhado).
        const wchar_t* regFace = interLoaded ? L"Inter" : L"Segoe UI";
        const wchar_t* semiFace = interLoaded ? L"Inter SemiBold" : L"Segoe UI";
        const wchar_t* dispFace = interLoaded ? L"Inter 20pt" : L"Segoe UI";
        auto mk = [](int h, int weight, const wchar_t* face) {
            return CreateFontW(h, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, face);
        };
        fReg = mk(16 * SS, FW_NORMAL, regFace);
        fBold = mk(16 * SS, FW_NORMAL, semiFace);
        fBig = mk(26 * SS, FW_NORMAL, dispFace);
        fSmall = mk(12 * SS, FW_NORMAL, regFace);
    }
    HFONT PickFont(int kind) const {
        if (kind == 2) return fBig;
        if (kind == 3) return fSmall;
        return kind == 1 ? fBold : fReg;
    }
    // ---------------- idioma ----------------
    // A tradução acontece na hora de desenhar/medir: qualquer label do menu
    // passa por aqui, então EN→PT não precisa tocar em cada chamada.
    static const char* Tr(const char* s) {
        if (!s || !*s) return s;
        if (Settings::MenuLang::lang != 0) return s;
        static const char* const map[][2] = {
            {"Aim","Mira"},
            {"Visuals","Visual"},
            {"Target selection, response and recoil control.","Seleção de alvo, resposta e controle de recuo."},
            {"Player rendering, boxes and world overlays.","Render do jogador, caixas e overlays do mundo."},
            {"Triggerbot and input helpers.","Triggerbot e ajustes de entrada."},
            {"Match rules used by the visuals.","Regras de partida usadas pelos visuais."},
            {"One-click setups for the aimbot.","Ajustes prontos para o aimbot."},
            {"Overlay, theme and hotkeys.","Overlay, tema e atalhos."},
            {"TARGETING","ALVOS"},
            {"BEHAVIOR","COMPORTAMENTO"},
            {"RESPONSE","RESPOSTA"},
            {"INDICATOR","INDICADOR"},
            {"BOX","CAIXA"},
            {"FILL","PREENCHIMENTO"},
            {"HEALTH","VIDA"},
            {"SKELETON","ESQUELETO"},
            {"SNAPLINE","LINHA"},
            {"PLAYER INFO","INFO DO JOGADOR"},
            {"MATCH","PARTIDA"},
            {"HOTKEYS","ATALHOS"},
            {"SESSION","SESSÃO"},
            {"Aim key","Tecla de mira"},
            {"Range","Alcance"},
            {"Sticky target","Travar no alvo"},
            {"Predict movement","Prever movimento"},
            {"Ignore still","Ignorar parados"},
            {"Ignore NPCs","Ignorar NPCs"},
            {"Visibility","Visibilidade"},
            {"Reaction","Reação"},
            {"Smooth X","Suavidade X"},
            {"Smooth Y","Suavidade Y"},
            {"Humanizer","Humanizador"},
            {"Mouse mode","Modo mouse"},
            {"Mouse force","Força do mouse"},
            {"FOV circle","Círculo de FOV"},
            {"Circle color","Cor do círculo"},
            {"Enabled","Ativado"},
            {"Style","Estilo"},
            {"Outline","Contorno"},
            {"Thickness","Espessura"},
            {"Box color","Cor da caixa"},
            {"Outline color","Cor do contorno"},
            {"Opacity","Opacidade"},
            {"Number","Número"},
            {"Position","Posição"},
            {"Target","Alvo"},
            {"Name","Nome"},
            {"Armor","Colete"},
            {"Weapon icon","Ícone da arma"},
            {"Distance","Distância"},
            {"Delay","Atraso"},
            {"Draw FPS","FPS do overlay"},
            {"Overlay FPS","FPS do overlay"},
            {"Size","Tamanho"},
            {"Accent","Cor de destaque"},
            {"Language","Idioma"},
            {"Close key","Tecla de fechar"},
            {"Panic key","Tecla de pânico"},
            {"Panic","Pânico"},
            {"Save settings","Salvar configurações"},
            {"apply","aplicar"},
            {"save","salvar"},
            {"Saved","Salvo"},
            {"Save","Salvar"},
            {"exit now","sair agora"},
            {"press key...","aperte a tecla..."},
            {"master","geral"},
            {"Head","Cabeça"},
            {"Chest","Peito"},
            {"Corner","Canto"},
            {"Tracer","Traçante"},
            {"Glow","Brilho"},
            {"Pulse","Pulso"},
            {"Solid","Sólido"},
            {"Center","Centro"},
            {"Top","Topo"},
            {"Bottom","Base"},
            {"Feet","Pés"},
            {"Off","Desligado"},
            {"Spotted","Visto"},
            {"Me only","Só eu"},
            {"Gradient","Gradiente"},
            {"Silhouette","Silhueta"},
            {"Body color","Cor do corpo"},
            {"Skeleton color","Cor do esqueleto"},
            {"Red","Vermelho"},
            {"Cyan","Ciano"},
            {"Green","Verde"},
            {"Purple","Roxo"},
            {"Blue","Azul"},
            {"Color","Cor"},
        };
        for (const auto& e : map)
            if (e[0][0] == s[0] && std::strcmp(e[0], s) == 0) return e[1];
        return s;
    }

    int Measure(const char* s, int kind) {
        if (!s || !*s) return 0;
        s = Tr(s);
        InitFonts();
        wchar_t w[256]{}; MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 256);
        SIZE sz{};
        HGDIOBJ old = SelectObject(tmpDC, PickFont(kind));
        GetTextExtentPoint32W(tmpDC, w, (int)wcslen(w), &sz);
        SelectObject(tmpDC, old);
        return (sz.cx + SS - 1) / SS;
    }
    void GText(int px, int py, const char* s, std::uint32_t c, int kind = 0) {
        if (!s || !*s || !pixels) return;
        s = Tr(s);
        InitFonts();
        wchar_t w[256]{}; MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 256);
        int n = (int)wcslen(w);
        SIZE sz{};
        HGDIOBJ old = SelectObject(tmpDC, PickFont(kind));
        GetTextExtentPoint32W(tmpDC, w, n, &sz);
        const int scx = (int)sz.cx, scy = (int)sz.cy;
        const int maxr = std::min(TMPW - 8, scx + 8);
        const int maxb = std::min(TMPH - 8, scy + 8);
        RECT rc{ 0, 0, maxr, maxb };
        FillRect(tmpDC, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        SetTextColor(tmpDC, RGB(255, 255, 255));
        TextOutW(tmpDC, 0, 0, w, n);
        SelectObject(tmpDC, old);
        const int ta = (c >> 24) & 255, tr = (c >> 16) & 255, tg = (c >> 8) & 255, tb = c & 255;
        const int ow = std::min((scx + SS - 1) / SS, TMPW / SS);
        const int oh = std::min((scy + SS - 1) / SS, TMPH / SS);
        for (int oy = 0; oy < oh; ++oy) {
            const int dy = py + oy;
            if ((unsigned)dy >= (unsigned)screenH) continue;
            for (int ox = 0; ox < ow; ++ox) {
                int sum = 0;
                for (int ky = 0; ky < SS; ++ky) {
                    const int sy = oy * SS + ky;
                    const std::uint32_t* row = tmpBits + (size_t)sy * TMPW + ox * SS;
                    for (int kx = 0; kx < SS; ++kx) sum += row[kx] & 255;
                }
                const int cov = sum / (SS * SS);
                if (!cov) continue;
                const int dx = px + ox;
                if ((unsigned)dx >= (unsigned)screenW) continue;
                if (clipContent && !InContentView(dx, dy)) continue;
                const std::uint32_t d = pixels[(size_t)dy * screenW + dx];
                const int da = (d >> 24) & 255, dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
                const int k = cov * ta / 255;
                const int na = ta * cov / 255 + da * (255 - k) / 255;
                const int nr = (tr * cov / 255) + dr * (255 - k) / 255;
                const int ng = (tg * cov / 255) + dg * (255 - k) / 255;
                const int nb = (tb * cov / 255) + db * (255 - k) / 255;
                pixels[(size_t)dy * screenW + dx] =
                    ((std::uint32_t)std::clamp(na, 0, 255) << 24) |
                    ((std::uint32_t)std::clamp(nr, 0, 255) << 16) |
                    ((std::uint32_t)std::clamp(ng, 0, 255) << 8) |
                    (std::uint32_t)std::clamp(nb, 0, 255);
            }
        }
    }
    void GTextCenter(int px, int py, int w, const char* s, std::uint32_t c, int kind = 0) {
        GText(px + (w - Measure(s, kind)) / 2, py, s, c, kind);
    }

    // ---------------- pixels ----------------
    bool InContentView(int px, int py) const {
        return px >= x + contentX0 - 2 && px < x + contentX0 + contentW + 2 &&
               py >= ViewTop() && py < ViewBottom();
    }
    int ViewTop() const { return y + topH + 64; }
    int ViewBottom() const { return y + windowH - 14; }
    int ViewHeight() const { return ViewBottom() - ViewTop(); }

    void Blend(int px, int py, std::uint32_t c) {
        if (!pixels || (unsigned)px >= (unsigned)screenW || (unsigned)py >= (unsigned)screenH) return;
        if (clipContent && !InContentView(px, py)) return;
        const int sa = (c >> 24) & 255;
        if (!sa) return;
        std::uint32_t* dst = &pixels[(size_t)py * screenW + px];
        if (sa >= 255) { *dst = c; return; }
        const int sr = (c >> 16) & 255, sg = (c >> 8) & 255, sb = c & 255;
        const int d = *dst;
        const int da = (d >> 24) & 255, dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
        const int ia = 255 - sa;
        *dst = ((std::uint32_t)std::clamp(sa + da * ia / 255, 0, 255) << 24) |
               ((std::uint32_t)std::clamp(sr + dr * ia / 255, 0, 255) << 16) |
               ((std::uint32_t)std::clamp(sg + dg * ia / 255, 0, 255) << 8) |
               (std::uint32_t)std::clamp(sb + db * ia / 255, 0, 255);
    }
    void Span(int px, int py, int w, std::uint32_t c) {
        if (!pixels || w <= 0) return;
        int x1 = std::max(0, px), x2 = std::min(screenW, px + w);
        if (py < 0 || py >= screenH) return;
        if (clipContent) {
            x1 = std::max(x1, x + contentX0 - 2);
            x2 = std::min(x2, x + contentX0 + contentW + 2);
            if (py < ViewTop() || py >= ViewBottom()) return;
        }
        if (x1 >= x2) return;
        if (((c >> 24) & 255) >= 255) {
            std::fill(pixels + (size_t)py * screenW + x1, pixels + (size_t)py * screenW + x2, c);
        } else {
            for (int xx = x1; xx < x2; ++xx) Blend(xx, py, c);
        }
    }
    void Fill(int px, int py, int w, int h, std::uint32_t c) {
        for (int yy = py; yy < py + h; ++yy) Span(px, yy, w, c);
    }
    static std::uint32_t ScaleCov(std::uint32_t c, float cov) {
        cov = std::clamp(cov, 0.f, 1.f);
        const std::uint32_t a = (std::uint32_t)(((c >> 24) & 255) * cov);
        const std::uint32_t r = (std::uint32_t)(((c >> 16) & 255) * cov);
        const std::uint32_t g = (std::uint32_t)(((c >> 8) & 255) * cov);
        const std::uint32_t b = (std::uint32_t)((c & 255) * cov);
        return (a << 24) | (r << 16) | (g << 8) | b;
    }
    void RoundFill(int px, int py, int w, int h, int r, std::uint32_t c) {
        if (w <= 0 || h <= 0) return;
        r = std::clamp(r, 0, std::min(w, h) / 2);
        for (int yy = 0; yy < h; ++yy) {
            double fin = 0.0;
            if (yy < r) {
                const double dy = r - yy - 0.5;
                fin = r - std::sqrt(std::max(0.0, (double)r * r - dy * dy)) - 0.5;
            } else if (yy >= h - r) {
                const double dy = yy - (h - r) + 0.5;
                fin = r - std::sqrt(std::max(0.0, (double)r * r - dy * dy)) - 0.5;
            }
            fin = std::max(0.0, fin);
            const int p = px + (int)std::floor(fin);
            const int q = px + w - 1 - (int)std::floor(fin);
            const float cov = (float)(1.0 - (fin - std::floor(fin)));
            if (p > q) continue;
            if (p == q) {
                Blend(p, py + yy, ScaleCov(c, cov));
            } else {
                Blend(p, py + yy, ScaleCov(c, cov));
                if (q - p > 1) Span(p + 1, py + yy, q - p - 1, c);
                Blend(q, py + yy, ScaleCov(c, cov));
            }
        }
    }
    void RoundOutline(int px, int py, int w, int h, int r, std::uint32_t border, std::uint32_t fill) {
        RoundFill(px, py, w, h, r, border);
        if (w > 2 && h > 2) RoundFill(px + 1, py + 1, w - 2, h - 2, std::max(0, r - 1), fill);
    }
    void RoundFrame(int px, int py, int w, int h, int r, std::uint32_t c) {
        r = std::clamp(r, 0, std::min(w, h) / 2);
        Fill(px + r, py, w - r * 2, 1, c);
        Fill(px + r, py + h - 1, w - r * 2, 1, c);
        Fill(px, py + r, 1, h - r * 2, c);
        Fill(px + w - 1, py + r, 1, h - r * 2, c);
        for (int yy = 0; yy < r; ++yy) {
            const int dx = r - (int)std::lround(std::sqrt((double)(r * r - (r - yy) * (r - yy))));
            Blend(px + dx, py + yy, c);
            Blend(px + w - 1 - dx, py + yy, c);
            Blend(px + dx, py + h - 1 - yy, c);
            Blend(px + w - 1 - dx, py + h - 1 - yy, c);
        }
    }
    void Line(int x1, int y1, int x2, int y2, std::uint32_t c) {
        int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
        int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
        int err = dx + dy;
        while (true) {
            Blend(x1, y1, c);
            if (x1 == x2 && y1 == y2) break;
            int e2 = err * 2;
            if (e2 >= dy) { err += dy; x1 += sx; }
            if (e2 <= dx) { err += dx; y1 += sy; }
        }
    }
    void Shadow(int px, int py, int w, int h, int r, int spread, int alpha) {
        // anel suave só do lado de fora: preencher a área toda com alpha
        // custava ~700k blends por frame (12ms só de sombra).
        for (int i = spread; i >= 1; --i) {
            const int a = std::max(0, alpha * (spread - i + 1) / (spread + 1));
            RoundFrame(px - i, py - i + 2, w + i * 2, h + i * 2, r + i, RGBA(28, 30, 36, a));
        }
    }

    // ---------------- rows ----------------
    struct Row {
        enum Kind { Title, Toggle, Slider, Drop, Key, Action, Color } kind = Toggle;
        const char* label = "";
        std::function<bool()> getB;
        std::function<void(bool)> setB;
        std::function<float()> getF;
        std::function<void(float)> setF;
        std::function<const char*()> getS;
        std::function<void()> cycle;
        std::function<std::uint32_t()> getC;
        std::function<void()> act;
        ColorTarget colt = ColorTarget::None;
        CaptureTarget cap = CaptureTarget::None;
    };
    std::vector<Row> rows;
    std::vector<int> rowTops;
    int totalHeight = 0;
    char keyText[24]{};
    char valBuf[2048]{};
    char* valPtr = nullptr;

    const char* Num(int v, const char* suf = "") {
        if (!valPtr || valPtr + 24 > valBuf + sizeof(valBuf)) valPtr = valBuf;
        std::snprintf(valPtr, 24, "%d%s", v, suf);
        const char* r = valPtr; valPtr += 24; return r;
    }
    const char* NumF(float v, const char* suf = "") {
        if (!valPtr || valPtr + 24 > valBuf + sizeof(valBuf)) valPtr = valBuf;
        std::snprintf(valPtr, 24, "%.2f%s", v, suf);
        const char* r = valPtr; valPtr += 24; return r;
    }

    void Tit(const char* l) { Row r; r.kind = Row::Title; r.label = l; rows.push_back(r); }
    void Tgl(const char* l, std::function<bool()> g, std::function<void(bool)> s) {
        Row r; r.kind = Row::Toggle; r.label = l; r.getB = g; r.setB = s; rows.push_back(r);
    }
    void Sld(const char* l, std::function<float()> g, std::function<void(float)> s, std::function<const char*()> v) {
        Row r; r.kind = Row::Slider; r.label = l; r.getF = g; r.setF = s; r.getS = v; rows.push_back(r);
    }
    void Drp(const char* l, std::function<const char*()> g, std::function<void()> c) {
        Row r; r.kind = Row::Drop; r.label = l; r.getS = g; r.cycle = c; r.act = c; rows.push_back(r);
    }
    void Key(const char* l, std::function<const char*()> g, CaptureTarget c) {
        Row r; r.kind = Row::Key; r.label = l; r.getS = g; r.cap = c; rows.push_back(r);
    }
    void Act(const char* l, std::function<const char*()> g, std::function<void()> a) {
        Row r; r.kind = Row::Action; r.label = l; r.getS = g; r.act = a; rows.push_back(r);
    }
    void Col(const char* l, std::function<std::uint32_t()> g, ColorTarget c) {
        Row r; r.kind = Row::Color; r.label = l; r.getC = g; r.colt = c; rows.push_back(r);
    }

    int RowHeight(size_t i) const {
        switch (rows[i].kind) {
        case Row::Title: return 30;
        case Row::Slider: return 56;
        default: return 44;
        }
    }
    int ScrollMax() const { return std::max(0, totalHeight - ViewHeight()); }

    bool InSection(size_t i) const { return i < rows.size(); }
    size_t NextTitle(size_t i) const {
        size_t j = i + 1;
        while (j < rows.size() && rows[j].kind != Row::Title) ++j;
        return j;
    }
    int CardTop(size_t titleIdx) const { return rowTops[titleIdx] + 22; }
    int CardBottom(size_t titleIdx) const {
        size_t j = NextTitle(titleIdx);
        if (j < rows.size()) return rowTops[j] - 14;
        const size_t last = rows.size() - 1;
        return rowTops[last] + RowHeight(last) + 8;
    }

    bool Hit(int mx, int my, int rx, int ry, int rw, int rh) const {
        return mx >= rx && my >= ry && mx < rx + rw && my < ry + rh;
    }
    bool Pressed(int vk) const { return vk > 0 && vk < 256 && nowKeys[vk] && !lastKeys[vk]; }
    std::array<bool, 256> nowKeys{}, lastKeys{};

    bool RowHit(size_t i, int mx, int my) const {
        if (i >= rows.size() || rows[i].kind == Row::Title) return false;
        if (!InContentView(mx, my)) return false;
        const int ry = rowTops[i];
        return mx >= x + contentX0 + 4 && mx < x + contentX0 + contentW - 4 &&
               my >= ry && my < ry + RowHeight(i);
    }

    const char* KeyName(int vk) {
        if (vk >= 'A' && vk <= 'Z') { keyText[0] = (char)vk; keyText[1] = 0; return keyText; }
        if (vk >= '0' && vk <= '9') { keyText[0] = (char)vk; keyText[1] = 0; return keyText; }
        if (vk >= VK_F1 && vk <= VK_F24) { std::snprintf(keyText, sizeof(keyText), "F%d", vk - VK_F1 + 1); return keyText; }
        switch (vk) {
        case VK_LBUTTON: return "LMB";
        case VK_RBUTTON: return "RMB";
        case VK_MBUTTON: return "MMB";
        case VK_XBUTTON1: return "X1";
        case VK_XBUTTON2: return "X2";
        case VK_SPACE: return "SPACE";
        case VK_RETURN: return "ENTER";
        case VK_ESCAPE: return "ESC";
        case VK_TAB: return "TAB";
        case VK_BACK: return "BACK";
        case VK_SHIFT: return "SHIFT";
        case VK_CONTROL: return "CTRL";
        case VK_MENU: return "ALT";
        case VK_INSERT: return "INSERT";
        case VK_DELETE: return "DELETE";
        case VK_HOME: return "HOME";
        case VK_END: return "END";
        case VK_PRIOR: return "PGUP";
        case VK_NEXT: return "PGDN";
        case VK_UP: return "UP";
        case VK_DOWN: return "DOWN";
        case VK_LEFT: return "LEFT";
        case VK_RIGHT: return "RIGHT";
        }
        std::snprintf(keyText, sizeof(keyText), "KEY%d", vk);
        return keyText;
    }
    const char* AccName() const {
        switch (Settings::MenuTheme::accent & 3) {
        case 1: return "Cyan";
        case 2: return "Green";
        case 3: return "Purple";
        default: return "Blue";
        }
    }
    const char* VisName() const {
        switch (Settings::Aimbot::visibleMode) {
        case 1: return "Spotted";
        case 2: return "Me only";
        default: return "Off";
        }
    }
    const char* HitboxName() const {
        switch (Settings::Aimbot::hitbox) {
        case 1: return "Chest";
        case 3: return "Auto";
        default: return "Head";
        }
    }
    const char* BoxStyleName() const {
        switch (Settings::Box::style) { case 1: return "Corner"; case 2: return "Tracer"; default: return "Normal"; }
    }
    const char* SkeletonStyleName() const {
        switch (Settings::Visuals::skeletonStyle) { case 1: return "Glow"; case 2: return "Pulse"; case 3: return "Tracer"; default: return "Normal"; }
    }
    const char* SnapPosName() const {
        switch (Settings::Visuals::snaplinePosition) { case 1: return "Center"; case 2: return "Top"; default: return "Bottom"; }
    }
    const char* SnapTargetName() const { return Settings::Visuals::snaplineTarget ? "Head" : "Feet"; }
    const char* SnapStyleName() const { return Settings::Visuals::snaplineStyle ? "Pulse" : "Solid"; }
    const char* TabName(Tab t) const {
        switch (t) {
        case Tab::Assistencia: return "Aim";
        case Tab::Visuais: return "Visuals";
        case Tab::Diversos: return "Extras";
        case Tab::Mundo: return "Mundo";
        case Tab::Perfis: return "Perfis";
        default: return "Config";
        }
    }
    const char* PageTitle() const {
        switch (tab) {
        case Tab::Assistencia: return "Aim";
        case Tab::Visuais: return "Visuals";
        case Tab::Diversos: return "Extras";
        case Tab::Mundo: return "Mundo";
        case Tab::Perfis: return "Perfis";
        default: return "Config";
        }
    }
    const char* PageSub() const {
        switch (tab) {
        case Tab::Assistencia: return "Target selection, response and recoil control.";
        case Tab::Visuais: return "Player rendering, boxes and world overlays.";
        case Tab::Diversos: return "Triggerbot and input helpers.";
        case Tab::Mundo: return "Match rules used by the visuals.";
        case Tab::Perfis: return "One-click setups for the aimbot.";
        default: return "Overlay, theme and hotkeys.";
        }
    }

    void ApplyPreset(bool rage) {
        if (rage) {
            Settings::Aimbot::fov = 120; Settings::Aimbot::smooth = 1; Settings::Aimbot::smoothY = 1;
            Settings::Aimbot::maxDistance = 2000; Settings::Aimbot::sticky = false;
            Settings::Aimbot::predict = true; Settings::Aimbot::reactionMs = 0; Settings::Aimbot::visibleMode = 0;
            Settings::Trigger::enabled = true; Settings::Trigger::delayMs = 80; Settings::Aimbot::mouseMode = false;
        } else {
            Settings::Aimbot::fov = 25; Settings::Aimbot::smooth = 8; Settings::Aimbot::smoothY = 8;
            Settings::Aimbot::maxDistance = 800; Settings::Aimbot::sticky = true;
            Settings::Aimbot::predict = false; Settings::Aimbot::reactionMs = 120; Settings::Aimbot::visibleMode = 0;
            Settings::Trigger::enabled = false; Settings::Aimbot::mouseMode = false;
        }
        Settings::Save();
    }

    void CycleHitbox() {
        if (Settings::Aimbot::hitbox == 0) Settings::Aimbot::hitbox = 3;
        else if (Settings::Aimbot::hitbox == 3) Settings::Aimbot::hitbox = 1;
        else Settings::Aimbot::hitbox = 0;
    }

    void BuildRows() {
        rows.clear();
        valPtr = valBuf;
        if (tab == Tab::Assistencia) {
            Tit("TARGETING");
            Tgl("Aimbot", [] { return Settings::Aimbot::enabled; }, [](bool v) { Settings::Aimbot::enabled = v; });
            Key("Aim key", [&] { return KeyName(Settings::Aimbot::key); }, CaptureTarget::AimbotKey);
            Drp("Hitbox", [&] { return HitboxName(); }, [&] { CycleHitbox(); });
            Sld("FOV", [] { return (Settings::Aimbot::fov - 5) / 175.f; }, [](float n) { Settings::Aimbot::fov = 5 + (int)std::lround(n * 175.f); }, [&] { return Num(Settings::Aimbot::fov, "\xC2\xB0"); });
            Sld("Range", [] { return (Settings::Aimbot::maxDistance - 100) / 1900.f; }, [](float n) { Settings::Aimbot::maxDistance = 100 + (int)std::lround(n * 1900.f); }, [&] { return Num(Settings::Aimbot::maxDistance, "u"); });

            Tit("BEHAVIOR");
            Tgl("Sticky target", [] { return Settings::Aimbot::sticky; }, [](bool v) { Settings::Aimbot::sticky = v; });
            Tgl("Predict movement", [] { return Settings::Aimbot::predict; }, [](bool v) { Settings::Aimbot::predict = v; });
            Tgl("Ignore still", [] { return Settings::Aimbot::ignoreStill; }, [](bool v) { Settings::Aimbot::ignoreStill = v; });
            Tgl("Ignore NPCs", [] { return Settings::Aimbot::ignoreNpcs; }, [](bool v) { Settings::Aimbot::ignoreNpcs = v; });
            Drp("Visibility", [&] { return VisName(); }, [] { Settings::Aimbot::visibleMode = (Settings::Aimbot::visibleMode + 1) % 3; });
            Sld("Reaction", [] { return Settings::Aimbot::reactionMs / 500.f; }, [](float n) { Settings::Aimbot::reactionMs = (int)std::lround(n * 500.f); }, [&] { return Settings::Aimbot::reactionMs == 0 ? (const char*)"Off" : Num(Settings::Aimbot::reactionMs, "ms"); });

            Tit("RESPONSE");
            Sld("Smooth X", [] { return (Settings::Aimbot::smooth - 1) / 29.f; }, [](float n) { Settings::Aimbot::smooth = 1 + (int)std::lround(n * 29.f); }, [&] { return Num(Settings::Aimbot::smooth); });
            Sld("Smooth Y", [] { return (Settings::Aimbot::smoothY - 1) / 29.f; }, [](float n) { Settings::Aimbot::smoothY = 1 + (int)std::lround(n * 29.f); }, [&] { return Num(Settings::Aimbot::smoothY); });
            Tgl("Humanizer", [] { return Settings::Aimbot::humanize; }, [](bool v) { Settings::Aimbot::humanize = v; });
            Tgl("Mouse mode", [] { return Settings::Aimbot::mouseMode; }, [](bool v) { Settings::Aimbot::mouseMode = v; });
            Sld("Mouse force", [] { return (Settings::Aimbot::mfactor - 20) / 180.f; }, [](float n) { Settings::Aimbot::mfactor = 20 + (int)std::lround(n * 180.f); }, [&] { return Num(Settings::Aimbot::mfactor, "%"); });

            Tit("INDICATOR");
            Tgl("FOV circle", [] { return Settings::Aimbot::showFovCircle; }, [](bool v) { Settings::Aimbot::showFovCircle = v; });
            Col("Circle color", [] { return Settings::Aimbot::fovCircleColor; }, ColorTarget::AimbotFovCircle);
        } else if (tab == Tab::Visuais) {
            Tit("BOX");
            Tgl("Enabled", [] { return Settings::Box::enabled; }, [](bool v) { Settings::Box::enabled = v; });
            Drp("Style", [&] { return BoxStyleName(); }, [] { Settings::Box::style = (Settings::Box::style + 1) % 3; Settings::Box::corner = (Settings::Box::style == 1); });
            Tgl("Outline", [] { return Settings::Box::outline; }, [](bool v) { Settings::Box::outline = v; });
            Sld("Thickness", [] { return (Settings::Box::thickness - 1) / 3.f; }, [](float n) { Settings::Box::thickness = 1 + (int)std::lround(n * 3.f); }, [&] { return Num(Settings::Box::thickness); });
            Col("Box color", [] { return Settings::Box::color; }, ColorTarget::Box);
            Col("Outline color", [] { return Settings::Box::outlineColor; }, ColorTarget::Outline);

            Tit("FILL");
            Tgl("Enabled", [] { return Settings::Fill::enabled; }, [](bool v) { Settings::Fill::enabled = v; });
            Tgl("Silhouette", [] { return Settings::Fill::body; }, [](bool v) { Settings::Fill::body = v; });
            Col("Body color", [] { return Settings::Fill::bodyColor; }, ColorTarget::FillBody);
            Drp("Style", [] { return Settings::Fill::gradient ? "Gradient" : "Solid"; }, [] { Settings::Fill::gradient = !Settings::Fill::gradient; });
            Sld("Opacity", [] { return (Settings::Fill::alpha - 25) / 230.f; }, [](float n) { Settings::Fill::alpha = 25 + (int)std::lround(n * 230.f); }, [&] { return Num(Settings::Fill::alpha); });

            Tit("HEALTH");
            Tgl("Enabled", [] { return Settings::Health::enabled; }, [](bool v) { Settings::Health::enabled = v; });
            Tgl("Number", [] { return Settings::Health::text; }, [](bool v) { Settings::Health::text = v; });

            Tit("SKELETON");
            Tgl("Enabled", [] { return Settings::Visuals::skeleton; }, [](bool v) { Settings::Visuals::skeleton = v; });
            Col("Skeleton color", [] { return Settings::Visuals::skeletonColor; }, ColorTarget::Skeleton);
            Drp("Style", [&] { return SkeletonStyleName(); }, [] { Settings::Visuals::skeletonStyle = (Settings::Visuals::skeletonStyle + 1) % 4; });

            Tit("SNAPLINE");
            Tgl("Enabled", [] { return Settings::Visuals::snapline; }, [](bool v) { Settings::Visuals::snapline = v; });
            Drp("Position", [&] { return SnapPosName(); }, [] { Settings::Visuals::snaplinePosition = (Settings::Visuals::snaplinePosition + 1) % 3; });
            Drp("Target", [&] { return SnapTargetName(); }, [] { Settings::Visuals::snaplineTarget = Settings::Visuals::snaplineTarget ? 0 : 1; });
            Drp("Style", [&] { return SnapStyleName(); }, [] { Settings::Visuals::snaplineStyle = Settings::Visuals::snaplineStyle ? 0 : 1; });

            Tit("PLAYER INFO");
            Tgl("Name", [] { return Settings::Visuals::name; }, [](bool v) { Settings::Visuals::name = v; });
            Tgl("Armor", [] { return Settings::Visuals::armor; }, [](bool v) { Settings::Visuals::armor = v; });
            Tgl("Weapon icon", [] { return Settings::Visuals::weapon; }, [](bool v) { Settings::Visuals::weapon = v; });
            Tgl("Distance", [] { return Settings::Visuals::distance; }, [](bool v) { Settings::Visuals::distance = v; });
        } else if (tab == Tab::Diversos) {
            Tit("TRIGGERBOT");
            Tgl("Enabled", [] { return Settings::Trigger::enabled; }, [](bool v) { Settings::Trigger::enabled = v; });
            Sld("Delay", [] { return (Settings::Trigger::delayMs - 50) / 350.f; }, [](float n) { Settings::Trigger::delayMs = 50 + (int)std::lround(n * 350.f); }, [&] { return Num(Settings::Trigger::delayMs, "ms"); });
        } else if (tab == Tab::Mundo) {
            Tit("MATCH");
            Tgl("Deathmatch", [] { return Settings::General::deathmatch; }, [](bool v) { Settings::General::deathmatch = v; });
            Tit("RADAR");
            Tgl("Enabled", [] { return Settings::Radar::enabled; }, [](bool v) { Settings::Radar::enabled = v; });
            Sld("Size", [] { return (Settings::Radar::size - 80) / 240.f; }, [](float n) { Settings::Radar::size = 80 + (int)std::lround(n * 240.f); }, [&] { return Num(Settings::Radar::size); });
            Sld("Range", [] { return (Settings::Radar::range - 10) / 140.f; }, [](float n) { Settings::Radar::range = 10 + (int)std::lround(n * 140.f); }, [&] { return Num(Settings::Radar::range, "m"); });
        } else if (tab == Tab::Perfis) {
            Tit("PRESETS");
            Act("Legit", [] { return "apply"; }, [this] { ApplyPreset(false); });
            Act("Rage", [] { return "apply"; }, [this] { ApplyPreset(true); });
            Tit("SESSION");
            Act("Save settings", [] { return "save"; }, [this] { Settings::Save(); savedFlash = 90; });
        } else {
            Tit("INTERFACE");
            Sld("Overlay FPS", [] { return (Settings::General::overlayFps - 20) / 124.f; }, [](float n) { Settings::General::overlayFps = 20 + (int)std::lround(n * 124.f); }, [&] { return Num(Settings::General::overlayFps, "fps"); });
            Drp("Accent", [&] { return AccName(); }, [] { Settings::MenuTheme::accent = (Settings::MenuTheme::accent + 1) & 3; });
            Drp("Language", [] { return Settings::MenuLang::lang ? "English" : "Português (BR)"; },
                [] { Settings::MenuLang::lang ^= 1; Settings::Save(); });
            Tit("HOTKEYS");
            Key("Close key", [&] { return KeyName(Settings::MenuInput::closeKey); }, CaptureTarget::CloseKey);
            Key("Panic key", [&] { return KeyName(Settings::MenuInput::panicKey); }, CaptureTarget::PanicKey);
            Act("Panic", [] { return "exit now"; }, [this] { panicRequested = true; });
        }
    }

    void LayoutRows() {
        rowTops.assign(rows.size(), ViewTop());
        const int base = ViewTop() - scrollOffset;
        int cur = base;
        size_t i = 0;
        while (i < rows.size()) {
            if (rows[i].kind != Row::Title) {
                rowTops[i] = cur;
                cur += RowHeight(i);
                ++i;
                continue;
            }
            rowTops[i] = cur;
            const size_t j = NextTitle(i);
            int ry = cur + 22 + 8;
            for (size_t k = i + 1; k < j; ++k) {
                rowTops[k] = ry;
                ry += RowHeight(k);
            }
            cur = ry + 8 + 14;
            i = j;
        }
        totalHeight = cur - base;
        scrollOffset = std::clamp(scrollOffset, 0, ScrollMax());
    }

    void Rebuild() {
        BuildRows();
        LayoutRows();
    }

    // ---------------- geometry helpers ----------------
    int ContentX() const { return x + contentX0; }
    int ContentRight() const { return x + contentX0 + contentW; }
    int PageTitleY() const { return y + topH + 16; }
    int SaveX() const { return x + windowW - 98; }
    int SaveY() const { return y + 12; }
    static constexpr int saveW = 80, saveH = 28;
    int FpsX() const { return SaveX() - 98; }
    int MasterX() const { return ContentRight() - toggleW; }
    int MasterY() const { return y + topH + 22; }
    int TabTop(int i) const { return y + topH + 20 + i * 38; }
    int PillW() const { return 140; }
    int PillX() const { return ContentRight() - PillW(); }

    void MasterRect(int& rx, int& ry) const { rx = MasterX() - 58; ry = MasterY() - 4; }
    bool HitMaster(int mx, int my) const {
        int rx, ry; MasterRect(rx, ry);
        return Hit(mx, my, rx, ry, 58 + toggleW, 28);
    }

    // ---------------- widgets ----------------
    void ToggleWidget(int px, int py, bool on) {
        RoundFill(px, py, toggleW, toggleH, toggleH / 2, on ? Accent() : RGBA(214, 215, 220));
        const int knob = 15;
        const int kx = on ? px + toggleW - knob - 2 : px + 2;
        RoundFill(kx, py + 2, knob, knob, knob / 2, RGBA(30, 30, 34, 34));
        RoundFill(kx, py + 1, knob, knob, knob / 2, Paper());
    }
    void Chevron(int px, int py, std::uint32_t c) {
        Line(px, py, px + 4, py + 4, c);
        Line(px + 4, py + 4, px + 8, py, c);
    }
    void Pill(int px, int py, int w, int h, const char* text, bool hot) {
        RoundOutline(px, py, w, h, 8, hot ? Accent() : Line(), hot ? Accent() : Wash());
        GTextCenter(px, py + (h - 20) / 2, w, text, hot ? Paper() : Ink(), 1);
    }
    void Swatch(int px, int py, std::uint32_t c) {
        RoundOutline(px, py, 30, 18, 6, Line(), Paper());
        RoundFill(px + 3, py + 3, 24, 12, 4, c);
    }

    static void RGBToHSV(int r, int g, int b, float& h, float& s, float& v) {
        float rf = r / 255.f, gf = g / 255.f, bf = b / 255.f;
        float mx = std::max(rf, std::max(gf, bf)), mn = std::min(rf, std::min(gf, bf)), d = mx - mn;
        v = mx; s = mx <= 0.0001f ? 0.f : d / mx;
        if (d <= 0.0001f) h = 0.f;
        else if (mx == rf) h = std::fmod((gf - bf) / d, 6.f) / 6.f;
        else if (mx == gf) h = ((bf - rf) / d + 2.f) / 6.f;
        else h = ((rf - gf) / d + 4.f) / 6.f;
        if (h < 0) h += 1.f;
    }
    static void HSVToRGB(float h, float s, float v, int& r, int& g, int& b) {
        h -= std::floor(h); s = std::clamp(s, 0.f, 1.f); v = std::clamp(v, 0.f, 1.f);
        const float xx = h * 6.f;
        const int i = (int)std::floor(xx) % 6;
        const float f = xx - std::floor(xx), p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s);
        float rf = v, gf = p, bf = q;
        switch (i) {
        case 0: rf = v; gf = t; bf = p; break;
        case 1: rf = q; gf = v; bf = p; break;
        case 2: rf = p; gf = v; bf = t; break;
        case 3: rf = p; gf = q; bf = v; break;
        case 4: rf = t; gf = p; bf = v; break;
        default: rf = v; gf = p; bf = q; break;
        }
        r = (int)(rf * 255 + .5f); g = (int)(gf * 255 + .5f); b = (int)(bf * 255 + .5f);
    }
    void PickerRect(int& px, int& py) const {
        px = x + (windowW - pickerW) / 2;
        py = y + windowH - pickerH - 14;
    }
    void PickerLayout(int& svX, int& svY, int& svW, int& svH, int& hueX, int& hueY, int& hueW, int& hueH,
                      int& aX, int& aY, int& aW, int& aH) const {
        int px, py; PickerRect(px, py);
        svX = px + 12; svY = py + 30; svW = 176; svH = 84;
        hueX = svX + svW + 10; hueY = svY; hueW = 14; hueH = svH;
        aX = svX; aY = svY + svH + 12; aW = 200; aH = 8;
    }

    void GetTargetRGBA(int& r, int& g, int& b, int& a) {
        switch (colorTarget) {
        case ColorTarget::Box: Settings::Unpack(Settings::Box::color, r, g, b, a); break;
        case ColorTarget::Outline: Settings::Unpack(Settings::Box::outlineColor, r, g, b, a); break;
        case ColorTarget::Tracer: Settings::Unpack(Settings::Box::tracerColor, r, g, b, a); break;
        case ColorTarget::FillTop: r = Settings::Fill::topR; g = Settings::Fill::topG; b = Settings::Fill::topB; a = Settings::Fill::alpha; break;
        case ColorTarget::FillBody: Settings::Unpack(Settings::Fill::bodyColor, r, g, b, a); break;
        case ColorTarget::FillBottom: r = Settings::Fill::bottomR; g = Settings::Fill::bottomG; b = Settings::Fill::bottomB; a = Settings::Fill::alpha; break;
        case ColorTarget::HealthHigh: r = Settings::Health::highR; g = Settings::Health::highG; b = Settings::Health::highB; a = Settings::Health::highA; break;
        case ColorTarget::HealthLow: r = Settings::Health::lowR; g = Settings::Health::lowG; b = Settings::Health::lowB; a = Settings::Health::lowA; break;
        case ColorTarget::Skeleton: Settings::Unpack(Settings::Visuals::skeletonColor, r, g, b, a); break;
        case ColorTarget::Snapline: Settings::Unpack(Settings::Visuals::snaplineColor, r, g, b, a); break;
        case ColorTarget::Name: Settings::Unpack(Settings::Visuals::nameColor, r, g, b, a); break;
        case ColorTarget::Armor: Settings::Unpack(Settings::Visuals::armorColor, r, g, b, a); break;
        case ColorTarget::Weapon: Settings::Unpack(Settings::Visuals::weaponColor, r, g, b, a); break;
        case ColorTarget::Distance: Settings::Unpack(Settings::Visuals::distanceColor, r, g, b, a); break;
        case ColorTarget::AimbotFovCircle: Settings::Unpack(Settings::Aimbot::fovCircleColor, r, g, b, a); break;
        default: r = g = b = a = 255; break;
        }
    }
    void SetTargetRGBA(int r, int g, int b, int a, bool persist = true) {
        r = std::clamp(r, 0, 255); g = std::clamp(g, 0, 255); b = std::clamp(b, 0, 255); a = std::clamp(a, 0, 255);
        switch (colorTarget) {
        case ColorTarget::Box: Settings::Box::color = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Outline: Settings::Box::outlineColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Tracer: Settings::Box::tracerColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::FillTop: Settings::Fill::topR = r; Settings::Fill::topG = g; Settings::Fill::topB = b; Settings::Fill::alpha = a; break;
        case ColorTarget::FillBody: Settings::Fill::bodyColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::FillBottom: Settings::Fill::bottomR = r; Settings::Fill::bottomG = g; Settings::Fill::bottomB = b; Settings::Fill::alpha = a; break;
        case ColorTarget::HealthHigh: Settings::Health::highR = r; Settings::Health::highG = g; Settings::Health::highB = b; Settings::Health::highA = a; break;
        case ColorTarget::HealthLow: Settings::Health::lowR = r; Settings::Health::lowG = g; Settings::Health::lowB = b; Settings::Health::lowA = a; break;
        case ColorTarget::Skeleton: Settings::Visuals::skeletonColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Snapline: Settings::Visuals::snaplineColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Name: Settings::Visuals::nameColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Armor: Settings::Visuals::armorColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Weapon: Settings::Visuals::weaponColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::Distance: Settings::Visuals::distanceColor = Settings::Packed(r, g, b, a); break;
        case ColorTarget::AimbotFovCircle: Settings::Aimbot::fovCircleColor = Settings::Packed(r, g, b, a); break;
        default: break;
        }
        if (persist) Settings::Save();
    }
    void UpdatePickerFromMouse(int part, int mx, int my) {
        int r, g, b, a; GetTargetRGBA(r, g, b, a);
        float h, s, v; RGBToHSV(r, g, b, h, s, v);
        int sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah;
        PickerLayout(sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah);
        if (part == 0) {
            s = std::clamp((mx - sx) / (float)std::max(1, sw - 1), 0.f, 1.f);
            v = 1.f - std::clamp((my - sy) / (float)std::max(1, sh - 1), 0.f, 1.f);
            HSVToRGB(h, s, v, r, g, b);
        } else if (part == 1) {
            h = std::clamp((my - hy) / (float)std::max(1, hh - 1), 0.f, 1.f);
            HSVToRGB(h, s, v, r, g, b);
        } else if (part == 2) {
            a = std::clamp((mx - ax) * 255 / std::max(1, aw - 1), 0, 255);
        }
        SetTargetRGBA(r, g, b, a, false);
    }
    bool HandlePickerClick(int mx, int my) {
        if (colorTarget == ColorTarget::None) return false;
        int px, py; PickerRect(px, py);
        int sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah;
        PickerLayout(sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah);
        if (Hit(mx, my, sx, sy, sw, sh)) { pickerDragging = true; pickerPart = 0; UpdatePickerFromMouse(0, mx, my); return true; }
        if (Hit(mx, my, hx, hy, hw, hh)) { pickerDragging = true; pickerPart = 1; UpdatePickerFromMouse(1, mx, my); return true; }
        if (Hit(mx, my, ax, ay, aw, ah)) { pickerDragging = true; pickerPart = 2; UpdatePickerFromMouse(2, mx, my); return true; }
        return Hit(mx, my, px, py, pickerW, pickerH);
    }
    void OpenColor(ColorTarget t) {
        colorTarget = colorTarget == t ? ColorTarget::None : t;
        pickerDragging = false;
        pickerPart = -1;
    }

    void StartCapture(CaptureTarget t) {
        captureTarget = t;
        captureArmed = false;
        dragging = pickerDragging = scrollDragging = sliderDragging = false;
        colorTarget = ColorTarget::None;
    }

    void AssignKey(CaptureTarget t, int vk) {
        if (t == CaptureTarget::AimbotKey) {
            Settings::Aimbot::key = vk;
            if (Settings::MenuInput::closeKey == vk)
                Settings::MenuInput::closeKey = (vk == VK_F11) ? VK_INSERT : VK_F11;
            if (Settings::MenuInput::panicKey == vk)
                Settings::MenuInput::panicKey = (vk == VK_END) ? VK_DELETE : VK_END;
        } else if (t == CaptureTarget::CloseKey) {
            Settings::MenuInput::closeKey = vk;
            if (Settings::MenuInput::panicKey == vk)
                Settings::MenuInput::panicKey = (vk == VK_END) ? VK_DELETE : VK_END;
            if (Settings::Aimbot::key == vk)
                Settings::Aimbot::key = (vk == VK_MBUTTON) ? VK_XBUTTON1 : VK_MBUTTON;
        } else if (t == CaptureTarget::PanicKey) {
            Settings::MenuInput::panicKey = vk;
            if (Settings::MenuInput::closeKey == vk)
                Settings::MenuInput::closeKey = (vk == VK_F11) ? VK_INSERT : VK_F11;
            if (Settings::Aimbot::key == vk)
                Settings::Aimbot::key = (vk == VK_MBUTTON) ? VK_XBUTTON1 : VK_MBUTTON;
        }
        Settings::Save();
    }

    // ---------------- icon glyphs ----------------
    void IconTab(Tab t, int px, int py, std::uint32_t c) {
        auto P = [&](int dx, int dy) { Blend(px + dx, py + dy, c); };
        auto H = [&](int y, int x1, int x2) { for (int xx = x1; xx <= x2; ++xx) P(xx, y); };
        auto V = [&](int xx, int y1, int y2) { for (int yy = y1; yy <= y2; ++yy) P(xx, yy); };
        switch (t) {
        case Tab::Assistencia:
            H(7, 0, 14); V(7, 0, 14);
            for (int a = 4; a <= 10; ++a) for (int b = 4; b <= 10; ++b)
                if ((a - 7) * (a - 7) + (b - 7) * (b - 7) >= 8 && (a - 7) * (a - 7) + (b - 7) * (b - 7) <= 12) P(a, b);
            break;
        case Tab::Visuais:
            for (int a = 1; a <= 13; ++a) { P(a, 7); P(a, 6); P(a, 8); }
            H(3, 4, 10); H(11, 4, 10);
            for (int a = 5; a <= 9; ++a) for (int b = 5; b <= 9; ++b)
                if ((a - 7) * (a - 7) + (b - 7) * (b - 7) <= 3) P(a, b);
            break;
        case Tab::Diversos:
            for (int a = 0; a <= 9; ++a) { P(a + 3, 12 - a); P(a + 4, 12 - a); }
            for (int a = 0; a <= 3; ++a) { P(a + 1, 3 - a + 1); P(a + 2, 3 - a + 1); }
            P(10, 2); P(11, 2); P(11, 3); P(12, 3); P(12, 4);
            break;
        case Tab::Mundo:
            H(1, 4, 10); H(13, 4, 10); V(1, 4, 10); V(13, 4, 10);
            H(7, 1, 13); V(7, 1, 13);
            for (int a = 3; a <= 11; ++a) { P(5 + (a - 7) * (a - 7) / 8, a); P(9 - (a - 7) * (a - 7) / 8, a); }
            break;
        case Tab::Perfis:
            for (int a = 4; a <= 8; ++a) for (int b = 1; b <= 4; ++b)
                if ((a - 6) * (a - 6) + (b - 3) * (b - 3) <= 5) P(a, b);
            H(8, 3, 9); H(9, 2, 10); H(10, 2, 10); H(11, 2, 10); H(12, 3, 9);
            break;
        default:
            for (int a = 3; a <= 9; ++a) for (int b = 3; b <= 9; ++b)
                if (!((a == 3 || a == 9) && (b == 3 || b == 9))) P(a, b);
            H(1, 5, 7); H(11, 5, 7); V(1, 5, 7); V(11, 5, 7);
            for (int a = 0; a <= 12; ++a) { P(6 + (a - 6) / 3, a); }
            break;
        }
    }

    void DrawHeader() {
        clipContent = false;
        // logo
        RoundFill(x + 16, y + 12, 28, 28, 9, Accent());
        RoundFill(x + 16, y + 12, 28, 14, 9, RGBA(255, 255, 255, 28));
        GTextCenter(x + 16, y + 17, 28, "R", Paper(), 1);
        GText(x + 52, y + 6, "rez ", Ink(), 2);
        GText(x + 52 + Measure("rez ", 2), y + 6, "esp", Accent(), 2);
        GText(x + 53, y + 32, "cs2 external", Muted(), 3);
        // hairline under header
        Fill(x + 8, y + topH - 1, windowW - 16, 1, LineSoft());
        // fps chip
        RoundOutline(FpsX(), y + 12, 88, 28, 9, Line(), Paper());
        const int dotX = FpsX() + 12;
        RoundFill(dotX, y + 22, 7, 7, 3, aimingShow ? Accent() : RGBA(201, 202, 208));
        char fpsb[24]{};
        std::snprintf(fpsb, sizeof(fpsb), "%d fps", (int)(fpsShow + 0.5f));
        GText(FpsX() + 25, y + 17, fpsb, Muted(), 1);
        // save
        const bool flash = savedFlash > 0;
        RoundFill(SaveX(), SaveY(), saveW, saveH, 9, flash ? Accent() : Slate());
        GTextCenter(SaveX(), SaveY() + 5, saveW, flash ? "Saved" : "Save", Paper(), 1);
    }

    void DrawSidebar() {
        clipContent = false;
        RoundFill(x + 6, y + topH, sideW, windowH - topH - 6, 14, Sidebar());
        Fill(x + 6 + sideW, y + topH + 12, 1, windowH - topH - 24, LineSoft());
        for (int i = 0; i < (int)Tab::Count; ++i) {
            const Tab t = (Tab)i;
            const int ty = TabTop(i);
            const bool act = t == tab;
            const bool hov = Hit(mouseX, mouseY, x + 14, ty, sideW - 20, 34);
            if (act) {
                // realce do item ativo: pill branca + barra de acento à esquerda
                RoundFill(x + 14, ty, sideW - 20, 34, 9, Paper());
                RoundOutline(x + 14, ty, sideW - 20, 34, 9, LineSoft(), Paper());
                RoundFill(x + 14, ty + 9, 3, 16, 2, Accent());
            } else if (hov) {
                RoundFill(x + 14, ty, sideW - 20, 34, 9, Wash());
            }
            IconTab(t, x + 26, ty + 10, act ? Accent() : Muted());
            GText(x + 48, ty + 8, TabName(t), act ? Ink() : Muted(), act ? 1 : 0);
        }
        GText(x + 22, y + windowH - 42, "external", Muted(), 3);
        GText(x + 22, y + windowH - 26, "rez build 2", RGBA(170, 172, 180), 3);
    }

    void DrawCardsAndRows() {
        clipContent = true;
        // cards behind every section
        for (size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].kind != Row::Title) continue;
            const int top = CardTop(i), bottom = CardBottom(i);
            const int h = bottom - top;
            if (h <= 0) continue;
            RoundOutline(ContentX() - 2, top, contentW + 4, h, 12, LineSoft(), Paper());
        }
        for (size_t i = 0; i < rows.size(); ++i) {
            const Row& r = rows[i];
            const int ry = rowTops[i];
            if (ry < ViewTop() - 70 || ry > ViewBottom() + 20) continue;
            if (r.kind == Row::Title) {
                RoundFill(ContentX() + 4, ry + 9, 6, 6, 3, Accent());
                GText(ContentX() + 16, ry + 4, r.label, Muted(), 3);
                const int lx = ContentX() + 16 + Measure(r.label, 3) + 10;
                const int lw = ContentRight() - 16 - lx;
                if (lw > 8) Fill(lx, ry + 12, lw, 1, LineSoft());
                continue;
            }
            const bool hov = RowHit(i, mouseX, mouseY);
            if (hov) RoundFill(ContentX() + 6, ry + 2, contentW - 12, 40, 9, AccentSoft(12));
            const int labelY = ry + (r.kind == Row::Slider ? 9 : 11);
            GText(ContentX() + 14, labelY, r.label, Ink(), 0);

            if (r.kind == Row::Toggle) {
                ToggleWidget(ContentRight() - toggleW - 8, ry + 12, r.getB());
            } else if (r.kind == Row::Slider) {
                const float n = std::clamp(r.getF(), 0.f, 1.f);
                const char* value = r.getS();
                GText(ContentRight() - 14 - Measure(value, 1), labelY, value, Ink(), 1);
                const int tx = ContentX() + 14, tw = contentW - 28, ty = ry + 36;
                RoundFill(tx, ty, tw, 6, 3, RGBA(231, 231, 235));
                RoundFill(tx, ty, std::max(6, (int)(n * tw)), 6, 3, Accent());
                const int kx = tx + 7 + (int)(n * (tw - 14));
                RoundFill(kx - 7, ty - 4, 14, 14, 7, RGBA(30, 30, 34, 28));
                RoundFill(kx - 6, ty - 4, 12, 12, 6, Paper());
                RoundOutline(kx - 7, ty - 4, 14, 14, 7, Line(), Paper());
            } else if (r.kind == Row::Drop) {
                Pill(PillX(), ry + 9, PillW(), 26, r.getS(), false);
                Chevron(PillX() + PillW() - 18, ry + 19, Chevron());
            } else if (r.kind == Row::Key) {
                const bool cap = captureTarget == r.cap;
                char buf[48]{};
                std::snprintf(buf, sizeof(buf), "%s", cap ? "press key..." : r.getS());
                Pill(PillX(), ry + 9, PillW(), 26, buf, cap);
            } else if (r.kind == Row::Action) {
                Pill(PillX(), ry + 9, PillW(), 26, r.getS(), false);
            } else if (r.kind == Row::Color) {
                int cr, cg, cb, ca;
                Settings::Unpack(r.getC(), cr, cg, cb, ca);
                char hex[16]{};
                std::snprintf(hex, sizeof(hex), "#%02X%02X%02X", cr, cg, cb);
                GText(PillX() - 10 - Measure(hex, 3), ry + 13, hex, Muted(), 3);
                Swatch(ContentRight() - 44, ry + 13, r.getC());
            }
        }
        clipContent = false;
    }

    void DrawScrollbar() {
        clipContent = false;
        const int tx = x + windowW - 12, ty = ViewTop() + 2, th = ViewHeight() - 4;
        RoundFill(tx, ty, 3, th, 1, RGBA(232, 232, 236));
        const int maxScroll = ScrollMax();
        if (maxScroll <= 0) return;
        const int thumbH = std::max(26, th * ViewHeight() / (ViewHeight() + maxScroll));
        const int travel = std::max(1, th - thumbH);
        const int thumbY = ty + scrollOffset * travel / maxScroll;
        RoundFill(tx, thumbY, 3, thumbH, 1, RGBA(198, 199, 205));
    }

    bool HandleScrollbar(int mx, int my, bool begin) {
        const int tx = x + windowW - 12, ty = ViewTop() + 2, th = ViewHeight() - 4;
        if (!Hit(mx, my, tx - 8, ty, 18, th)) return false;
        const int maxScroll = ScrollMax();
        if (maxScroll <= 0) return true;
        const int thumbH = std::max(26, th * ViewHeight() / (ViewHeight() + maxScroll));
        const int travel = std::max(1, th - thumbH);
        const int rel = std::clamp(my - ty - thumbH / 2, 0, travel);
        scrollOffset = std::clamp(rel * maxScroll / travel, 0, maxScroll);
        if (begin) scrollDragging = true;
        return true;
    }

    void DrawPicker() {
        if (colorTarget == ColorTarget::None) return;
        clipContent = false;
        int px, py; PickerRect(px, py);
        RoundFill(px - 4, py - 3, pickerW + 8, pickerH + 10, 15, RGBA(32, 33, 38, 24));
        RoundOutline(px, py, pickerW, pickerH, 14, Line(), Paper());
        GText(px + 14, py + 9, "Color", Ink(), 1);
        int r, g, b, a; GetTargetRGBA(r, g, b, a);
        float h, s, v; RGBToHSV(r, g, b, h, s, v);
        int sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah;
        PickerLayout(sx, sy, sw, sh, hx, hy, hw, hh, ax, ay, aw, ah);
        for (int yy = 0; yy < sh; ++yy) {
            const float vv = 1.f - yy / (float)std::max(1, sh - 1);
            for (int xx = 0; xx < sw; ++xx) {
                const float ss = xx / (float)std::max(1, sw - 1);
                int rr, gg, bb; HSVToRGB(h, ss, vv, rr, gg, bb);
                Block(sx + xx, sy + yy, RGBA(rr, gg, bb));
            }
        }
        RoundFrame(sx - 1, sy - 1, sw + 2, sh + 2, 7, Line());
        RoundFill(sx - 1, sy - 1, sw + 2, 2, 0, Line());
        RoundFill(sx - 1, sy + sh - 1, sw + 2, 2, 0, Line());
        const int cx = sx + (int)(s * (sw - 1)), cy = sy + (int)((1 - v) * (sh - 1));
        RoundFrame(cx - 4, cy - 4, 9, 9, 4, Paper());
        for (int yy = 0; yy < hh; ++yy) {
            int rr, gg, bb; HSVToRGB(yy / (float)std::max(1, hh - 1), 1, 1, rr, gg, bb);
            RoundFill(hx, hy + yy, hw, 1, 0, RGBA(rr, gg, bb));
        }
        RoundFrame(hx - 1, hy - 1, hw + 2, hh + 2, 4, Line());
        const int hyc = hy + (int)(h * (hh - 1));
        Fill(hx - 2, hyc - 1, hw + 4, 2, Paper());
        for (int xx = 0; xx < aw; ++xx) {
            const int aa = xx * 255 / std::max(1, aw - 1);
            Block(ax + xx, ay, RGBA(r, g, b, aa));
        }
        RoundFrame(ax - 1, ay - 1, aw + 2, ah + 2, 4, Line());
        const int ac = ax + (a * (aw - 1)) / 255;
        Fill(ac - 1, ay - 3, 3, ah + 6, Paper());
        char rgba[48]{};
        std::snprintf(rgba, sizeof(rgba), "R %d   G %d   B %d   A %d", r, g, b, a);
        GText(px + 14, py + 140, rgba, Muted(), 3);
    }
    void Block(int px, int py, std::uint32_t c) {
        if (!pixels || (unsigned)px >= (unsigned)screenW || (unsigned)py >= (unsigned)screenH) return;
        if (clipContent && !InContentView(px, py)) return;
        pixels[(size_t)py * screenW + px] = c;
    }

    void ClickContent(int mx, int my) {
        Rebuild();
        for (size_t i = 0; i < rows.size(); ++i) {
            if (!RowHit(i, mx, my)) continue;
            Row& r = rows[i];
            switch (r.kind) {
            case Row::Toggle:
                r.setB(!r.getB());
                Settings::Save();
                return;
            case Row::Slider: {
                const int tx = ContentX() + 14, tw = contentW - 28;
                sliderSet = r.setF;
                sliderTrackX = tx + 7;
                sliderTrackW = tw - 14;
                sliderDragging = true;
                const float n = std::clamp((mx - sliderTrackX) / (float)std::max(1, sliderTrackW), 0.f, 1.f);
                r.setF(n);
                return;
            }
            case Row::Drop:
                r.cycle();
                Settings::Save();
                return;
            case Row::Key:
                StartCapture(r.cap);
                return;
            case Row::Action:
                r.act();
                return;
            case Row::Color:
                if (Hit(mx, my, ContentRight() - 48, rowTops[i] + 9, 38, 26)) {
                    OpenColor(r.colt);
                    return;
                }
                break;
            default:
                return;
            }
        }
    }

public:
    void SetBuffer(std::uint32_t* buffer, int w, int h) {
        pixels = buffer;
        screenW = w;
        screenH = h;
        x = std::clamp(Settings::MenuPosition::x, 0, std::max(0, w - windowW));
        y = std::clamp(Settings::MenuPosition::y, 0, std::max(0, h - windowH));
        scrollOffset = std::clamp(scrollOffset, 0, ScrollMax());
    }
    bool IsOpen() const { return open; }
    bool ShouldPanic() const { return panicRequested; }
    void AddWheel(int delta) { wheelPending += delta; }
    void SetFps(float f) { fpsShow = f; }
    void SetAiming(bool a) { aimingShow = a; }

    void UpdateInput() {
        for (int i = 0; i < 256; ++i) nowKeys[i] = (GetAsyncKeyState(i) & 0x8000) != 0;

        if (captureTarget != CaptureTarget::None) {
            if (!captureArmed) {
                if (!nowKeys[VK_LBUTTON] && !nowKeys[VK_RBUTTON])
                    captureArmed = true;
            } else {
                if (Pressed(VK_ESCAPE)) {
                    captureTarget = CaptureTarget::None;
                    captureArmed = false;
                    lastKeys = nowKeys;
                    return;
                }
                const bool allowMouse = captureTarget == CaptureTarget::AimbotKey;
                for (int i = 1; i < 256; ++i) {
                    if (i == VK_ESCAPE) continue;
                    if (!allowMouse && (i == VK_LBUTTON || i == VK_RBUTTON)) continue;
                    if (!nowKeys[i] || lastKeys[i]) continue;
                    AssignKey(captureTarget, i);
                    captureTarget = CaptureTarget::None;
                    captureArmed = false;
                    break;
                }
            }
            lastKeys = nowKeys;
            return;
        }

        Settings::NormalizeMenuKeys();
        if (Pressed(Settings::MenuInput::panicKey)) {
            panicRequested = true;
            lastKeys = nowKeys;
            return;
        }
        if (Pressed(Settings::MenuInput::closeKey)) {
            // debounce: uma tecla não pode abrir/fechar duas vezes no mesmo tick
            static ULONGLONG lastToggleMs = 0;
            const ULONGLONG nowMs = GetTickCount64();
            if (nowMs - lastToggleMs >= 180) {
                lastToggleMs = nowMs;
                open = !open;
                if (!open) {
                    dragging = pickerDragging = scrollDragging = sliderDragging = false;
                    colorTarget = ColorTarget::None;
                    captureTarget = CaptureTarget::None;
                    Settings::MenuPosition::x = x;
                    Settings::MenuPosition::y = y;
                    Settings::Save();
                }
            }
            lastKeys = nowKeys;
            return;
        }
        if (!open) {
            wheelPending = 0;
            if (lastKeys[VK_LBUTTON] && !nowKeys[VK_LBUTTON]) {
                if (sliderDragging) Settings::Save();
                sliderDragging = false;
                sliderSet = nullptr;
            }
            lastKeys = nowKeys;
            return;
        }

        POINT p{}; GetCursorPos(&p);
        mouseX = (int)p.x;
        mouseY = (int)p.y;
        const bool mouse = nowKeys[VK_LBUTTON], lastMouse = lastKeys[VK_LBUTTON];

        if (wheelPending) {
            if (Hit(mouseX, mouseY, x, y, windowW, windowH) && colorTarget == ColorTarget::None) {
                int steps = wheelPending / WHEEL_DELTA;
                if (!steps) steps = wheelPending > 0 ? 1 : -1;
                scrollOffset = std::clamp(scrollOffset - steps * 46, 0, ScrollMax());
            }
            wheelPending = 0;
        }

        if (mouse && !lastMouse) {
            if (colorTarget != ColorTarget::None) {
                int px, py; PickerRect(px, py);
                if (!Hit(mouseX, mouseY, px, py, pickerW, pickerH)) {
                    colorTarget = ColorTarget::None;
                    pickerDragging = false;
                    pickerPart = -1;
                }
            }
            if (HandlePickerClick(mouseX, mouseY)) {
                // picker consumed the click
            } else if (HandleScrollbar(mouseX, mouseY, true)) {
                // scrollbar
            } else if (Hit(mouseX, mouseY, SaveX(), SaveY(), saveW, saveH)) {
                Settings::Save();
                savedFlash = 90;
            } else if (HitMaster(mouseX, mouseY)) {
                SetMaster(!MasterOn());
            } else if (Hit(mouseX, mouseY, x, y, windowW, topH)) {
                dragging = true;
                dragX = mouseX - x;
                dragY = mouseY - y;
            } else if (Hit(mouseX, mouseY, x + 6, y + topH, sideW, windowH - topH - 6)) {
                for (int t = 0; t < (int)Tab::Count; ++t) {
                    if (Hit(mouseX, mouseY, x + 14, TabTop(t), sideW - 20, 34)) {
                        tab = (Tab)t;
                        scrollOffset = 0;
                        break;
                    }
                }
            } else if (Hit(mouseX, mouseY, x + contentX0 - 2, ViewTop(), contentW + 4, ViewHeight())) {
                ClickContent(mouseX, mouseY);
            }
        }

        if (savedFlash > 0) --savedFlash;
        if (mouse && pickerDragging && pickerPart >= 0) UpdatePickerFromMouse(pickerPart, mouseX, mouseY);
        if (mouse && scrollDragging) HandleScrollbar(mouseX, mouseY, false);
        if (mouse && sliderDragging && sliderSet) {
            const float n = std::clamp((mouseX - sliderTrackX) / (float)std::max(1, sliderTrackW), 0.f, 1.f);
            sliderSet(n);
        }
        if (mouse && dragging) {
            x = std::clamp(mouseX - dragX, 0, std::max(0, screenW - windowW));
            y = std::clamp(mouseY - dragY, 0, std::max(0, screenH - windowH));
        }
        if (!mouse && lastMouse) {
            if (dragging) {
                Settings::MenuPosition::x = x;
                Settings::MenuPosition::y = y;
                Settings::Save();
            }
            if (sliderDragging) Settings::Save();
            if (pickerDragging) Settings::Save();
            dragging = false;
            pickerDragging = false;
            scrollDragging = false;
            sliderDragging = false;
            pickerPart = -1;
            sliderSet = nullptr;
        }
        lastKeys = nowKeys;
    }

    bool MasterOn() const {
        return Settings::Box::enabled || Settings::Fill::enabled || Settings::Health::enabled || Settings::Visuals::name;
    }
    void SetMaster(bool on) {
        Settings::Box::enabled = on;
        Settings::Fill::enabled = on;
        Settings::Health::enabled = on;
        Settings::Visuals::skeleton = on;
        Settings::Visuals::snapline = on;
        Settings::Visuals::name = on;
        Settings::Visuals::weapon = on;
        Settings::Visuals::distance = on;
        Settings::Save();
    }

    void Draw() {
        if (!open || !pixels) return;
        Rebuild();
        clipContent = false;

        // shadow + shell + body
        Shadow(x, y, windowW, windowH, 18, 7, 22);
        RoundFill(x, y, windowW, windowH, 18, Shell());
        RoundOutline(x, y, windowW, windowH, 18, RGBA(245, 245, 247), Shell());
        RoundFill(x + 6, y + topH, windowW - 12, windowH - topH - 6, 14, Panel());

        DrawSidebar();
        DrawHeader();

        // page header
        RoundFill(ContentX(), PageTitleY() + 2, 4, 20, 2, Accent());
        GText(ContentX() + 14, PageTitleY(), PageTitle(), Ink(), 2);
        GText(ContentX() + 15, PageTitleY() + 33, PageSub(), Muted(), 3);
        GText(MasterX() - 12 - Measure("master", 3), MasterY() + 3, "master", Muted(), 3);
        ToggleWidget(MasterX(), MasterY(), MasterOn());

        DrawCardsAndRows();
        DrawScrollbar();
        DrawPicker();

        if (mouseX >= 0 && mouseY >= 0 && Hit(mouseX, mouseY, x, y, windowW, topH)) {
            // header hover does nothing beyond the cursor hit test
        }
    }
};
