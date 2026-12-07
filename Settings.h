#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>

namespace Settings
{
    struct PaletteColor
    {
        const char *name;
        int r, g, b;
    };
    inline constexpr std::array<PaletteColor, 12> palette{{{"WHITE", 255, 255, 255}, {"BLACK", 0, 0, 0}, {"RED", 255, 65, 65}, {"GREEN", 65, 255, 105}, {"BLUE", 65, 125, 255}, {"CYAN", 65, 235, 255}, {"YELLOW", 255, 210, 65}, {"ORANGE", 255, 135, 45}, {"PURPLE", 185, 95, 255}, {"PINK", 255, 75, 180}, {"LIME", 155, 255, 55}, {"GRAY", 145, 150, 160}}};

    inline std::uint32_t Packed(int r, int g, int b, int a = 255)
    {
        a = std::clamp(a, 0, 255);
        r = std::clamp(r, 0, 255) * a / 255;
        g = std::clamp(g, 0, 255) * a / 255;
        b = std::clamp(b, 0, 255) * a / 255;
        return (static_cast<std::uint32_t>(a) << 24) |
               (static_cast<std::uint32_t>(r) << 16) |
               (static_cast<std::uint32_t>(g) << 8) |
               static_cast<std::uint32_t>(b);
    }

    inline void Unpack(std::uint32_t c, int &r, int &g, int &b, int &a)
    {
        a = (c >> 24) & 255;
        int pr = (c >> 16) & 255, pg = (c >> 8) & 255, pb = c & 255;
        if (a <= 0)
        {
            r = g = b = 0;
            return;
        }
        r = std::clamp(pr * 255 / a, 0, 255);
        g = std::clamp(pg * 255 / a, 0, 255);
        b = std::clamp(pb * 255 / a, 0, 255);
    }

    namespace Box
    {
        inline bool enabled = true, corner = false, outline = true;
        inline int style = 0;
        inline int thickness = 1, tracerThickness = 1, tracerLength = 28;
        inline float tracerSpeed = 1.0f;
        inline std::uint32_t color = Packed(83, 242, 255, 255), outlineColor = Packed(0, 0, 0, 255), tracerColor = Packed(255, 255, 255, 255);
    }
    namespace Fill
    {
        inline bool enabled = true, gradient = true, fadeMiddle = true;
        inline bool body = true; // silhueta do corpo em ouro no lugar do retângulo
        inline std::uint32_t bodyColor = Packed(255, 190, 90, 255);
        inline int alpha = 150;
        inline int topR = 45, topG = 90, topB = 255;
        inline int bottomR = 210, bottomG = 45, bottomB = 255;
    }
    namespace Health
    {
        inline bool enabled = true, text = true;
        inline int width = 2;
        inline int highR = 50, highG = 255, highB = 90, highA = 255;
        inline int lowR = 255, lowG = 45, lowB = 45, lowA = 255;
    }
    namespace Visuals
    {
        inline bool skeleton = false, snapline = false, name = true, armor = false, weapon = true, distance = true;
        inline int skeletonStyle = 0, skeletonThickness = 1;
        inline float skeletonAnimSpeed = 1.0f;
        inline int snaplinePosition = 0, snaplineTarget = 0, snaplineStyle = 0, snaplineThickness = 1;
        inline int armorWidth = 2;
        inline float nameScale = 0.65f;
        inline std::uint32_t skeletonColor = Packed(240, 240, 240, 255);
        inline std::uint32_t snaplineColor = Packed(210, 210, 210, 210);
        inline std::uint32_t nameColor = Packed(245, 245, 245, 255);
        inline std::uint32_t armorColor = Packed(80, 155, 255, 255);
        inline std::uint32_t weaponColor = Packed(240, 240, 240, 255);
        inline std::uint32_t distanceColor = Packed(175, 180, 190, 255);
    }
    namespace General
    {
        inline bool deathmatch = false;
        inline int overlayFps = 60; // desenho do overlay (aimbot roda livre)
    }
    namespace MenuTheme
    {
        inline int accent = 0; // 0=red 1=cyan 2=green 3=purple
    }
    namespace MenuLang
    {
        inline int lang = 0; // 0=pt-br 1=english
    }
    namespace Radar
    {
        inline bool enabled = true;
        inline int size = 170, range = 40, corner = 0; // 0=inf-esq 1=sup-esq 2=sup-dir 3=inf-dir
    }
    namespace MenuPosition
    {
        inline int x = 22, y = 22;
    }
    namespace MenuInput
    {
        inline int closeKey = VK_F11, panicKey = VK_END;
    }

    namespace Aimbot
    {
        inline bool enabled = true;
        inline int key = VK_RBUTTON;
        inline int fov = 30;
        inline int smooth = 5;
        inline int smoothY = 5;
        inline bool humanize = true; // deriva + passo variável: mira com mão, não com régua
        inline int maxDistance = 800;

        // ---- FOV circle ----
        inline bool showFovCircle = true;
        inline std::uint32_t fovCircleColor = Packed(255, 255, 0, 120);

        // ---- Hitbox / limite ----
        inline int hitbox = 0; // 0=head 1=chest 2=head 3=auto (menu ativa)
        inline int maxDelta = 45;

        // ---- Mouse mode (move relativo em vez de escrever ângulo) ----
        inline bool mouseMode = false;
        inline int mfactor = 80; // 20..200 (% da força)

        // ---- Seleção de alvo ----
        inline bool sticky = true;
        inline bool predict = false;
        inline int reactionMs = 0; // 0..500
        inline int visibleMode = 0; // 0=off 1=time 2=eu
        inline bool visGateMigrated = false;
        inline bool ignoreStill = false;
        inline bool ignoreNpcs = true;
    }
    namespace Trigger
    {
        inline bool enabled = false;
        inline int delayMs = 140; // 50..400
    }

    namespace Offscreen
    {
        inline bool enabled = false;
        inline int size = 15;   // 8..32
        inline float margin = 42.0f;
        inline std::uint32_t color = Packed(50, 225, 150, 255);
    }

    inline void NormalizeMenuKeys()
    {
        if (MenuInput::closeKey <= 0 || MenuInput::closeKey >= 256 || MenuInput::closeKey == VK_LBUTTON || MenuInput::closeKey == VK_RBUTTON)
            MenuInput::closeKey = VK_F11;
        if (MenuInput::panicKey <= 0 || MenuInput::panicKey >= 256 || MenuInput::panicKey == VK_LBUTTON || MenuInput::panicKey == VK_RBUTTON)
            MenuInput::panicKey = VK_END;
        if (MenuInput::panicKey == MenuInput::closeKey)
            MenuInput::panicKey = (MenuInput::closeKey == VK_END) ? VK_DELETE : VK_END;

        if (Aimbot::key <= 0 || Aimbot::key >= 256)
            Aimbot::key = VK_RBUTTON;
        if (Aimbot::key == MenuInput::closeKey || Aimbot::key == MenuInput::panicKey)
        {
            Aimbot::key = VK_MBUTTON;
            if (Aimbot::key == MenuInput::closeKey || Aimbot::key == MenuInput::panicKey)
                Aimbot::key = VK_XBUTTON1;
        }
    }

    inline std::filesystem::path ConfigPath()
    {
        wchar_t appData[MAX_PATH]{};
        DWORD len = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
        std::filesystem::path dir = len ? std::filesystem::path(appData) / L"MaotawESP" : std::filesystem::current_path() / L"MaotawESP";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir / L"settings.ini";
    }

    inline void Save()
    {
        NormalizeMenuKeys();
        std::ofstream f(ConfigPath(), std::ios::trunc);
        if (!f)
            return;
        f << "box.enabled=" << Box::enabled << '\n'
          << "box.corner=" << Box::corner << '\n'
          << "box.outline=" << Box::outline << '\n';
        f << "box.style=" << Box::style << '\n'
          << "box.thickness=" << Box::thickness << '\n'
          << "box.tracerThickness=" << Box::tracerThickness << '\n'
          << "box.tracerSpeed=" << Box::tracerSpeed << '\n'
          << "box.tracerLength=" << Box::tracerLength << '\n';
        f << "box.color=" << Box::color << '\n'
          << "box.outlineColor=" << Box::outlineColor << '\n'
          << "box.tracerColor=" << Box::tracerColor << '\n';
        f << "fill.enabled=" << Fill::enabled << '\n'
          << "fill.gradient=" << Fill::gradient << '\n'
          << "fill.fadeMiddle=" << Fill::fadeMiddle << '\n'
          << "fill.body=" << Fill::body << '\n';
        f << "fill.bodyColor=" << Fill::bodyColor << '\n';
        f << "fill.alpha=" << Fill::alpha << '\n'
          << "fill.topR=" << Fill::topR << '\n'
          << "fill.topG=" << Fill::topG << '\n'
          << "fill.topB=" << Fill::topB << '\n';
        f << "fill.bottomR=" << Fill::bottomR << '\n'
          << "fill.bottomG=" << Fill::bottomG << '\n'
          << "fill.bottomB=" << Fill::bottomB << '\n';
        f << "health.enabled=" << Health::enabled << '\n'
          << "health.text=" << Health::text << '\n'
          << "health.width=" << Health::width << '\n';
        f << "health.highR=" << Health::highR << '\n'
          << "health.highG=" << Health::highG << '\n'
          << "health.highB=" << Health::highB << '\n'
          << "health.highA=" << Health::highA << '\n';
        f << "health.lowR=" << Health::lowR << '\n'
          << "health.lowG=" << Health::lowG << '\n'
          << "health.lowB=" << Health::lowB << '\n'
          << "health.lowA=" << Health::lowA << '\n';
        f << "visual.skeleton=" << Visuals::skeleton << '\n'
          << "visual.skeletonStyle=" << Visuals::skeletonStyle << '\n'
          << "visual.skeletonThickness=" << Visuals::skeletonThickness << '\n'
          << "visual.skeletonAnimSpeed=" << (int)std::lround(Visuals::skeletonAnimSpeed * 1000.0f) << '\n';
        f << "visual.snapline=" << Visuals::snapline << '\n'
          << "visual.snaplinePosition=" << Visuals::snaplinePosition << '\n'
          << "visual.snaplineTarget=" << Visuals::snaplineTarget << '\n'
          << "visual.snaplineStyle=" << Visuals::snaplineStyle << '\n'
          << "visual.snaplineThickness=" << Visuals::snaplineThickness << '\n';
        f << "visual.name=" << Visuals::name << '\n'
          << "visual.nameScale=" << Visuals::nameScale << '\n';
        f << "visual.armor=" << Visuals::armor << '\n'
          << "visual.armorWidth=" << Visuals::armorWidth << '\n'
          << "visual.weapon=" << Visuals::weapon << '\n'
          << "visual.distance=" << Visuals::distance << '\n';
        f << "visual.skeletonColor=" << Visuals::skeletonColor << '\n'
          << "visual.snaplineColor=" << Visuals::snaplineColor << '\n'
          << "visual.nameColor=" << Visuals::nameColor << '\n';
        f << "visual.armorColor=" << Visuals::armorColor << '\n'
          << "visual.weaponColor=" << Visuals::weaponColor << '\n'
          << "visual.distanceColor=" << Visuals::distanceColor << '\n';
        f << "general.deathmatch=" << General::deathmatch << '\n';
        f << "general.overlayFps=" << General::overlayFps << '\n';
        f << "menu.theme=" << MenuTheme::accent << '\n';
        f << "menu.lang=" << MenuLang::lang << '\n';
        f << "radar.enabled=" << Radar::enabled << '\n'
          << "radar.size=" << Radar::size << '\n'
          << "radar.range=" << Radar::range << '\n'
          << "radar.corner=" << Radar::corner << '\n';
        f << "menu.x=" << MenuPosition::x << '\n'
          << "menu.y=" << MenuPosition::y << '\n';
        f << "menu.closeKey=" << MenuInput::closeKey << '\n';
        f << "menu.panicKey=" << MenuInput::panicKey << '\n';
        f << "aimbot.enabled=" << Aimbot::enabled << '\n';
        f << "aimbot.key=" << Aimbot::key << '\n';
        f << "aimbot.fov=" << Aimbot::fov << '\n';
        f << "aimbot.smooth=" << Aimbot::smooth << '\n';
        f << "aimbot.maxDistance=" << Aimbot::maxDistance << '\n';
        f << "aimbot.showFovCircle=" << Aimbot::showFovCircle << '\n'; // NOVO
        f << "aimbot.fovCircleColor=" << Aimbot::fovCircleColor << '\n';
        f << "aimbot.mouseMode=" << Aimbot::mouseMode << '\n';
        f << "aimbot.mfactor=" << Aimbot::mfactor << '\n';
        f << "aimbot.hitbox=" << Aimbot::hitbox << '\n';
        f << "aimbot.smoothY=" << Aimbot::smoothY << '\n';
        f << "aimbot.humanize=" << Aimbot::humanize << '\n';
        f << "aimbot.sticky=" << Aimbot::sticky << '\n';
        f << "aimbot.predict=" << Aimbot::predict << '\n';
        f << "aimbot.reactionMs=" << Aimbot::reactionMs << '\n';
        f << "aimbot.visibleMode=" << Aimbot::visibleMode << '\n';
        f << "aimbot.visGateMigrated=" << Aimbot::visGateMigrated << '\n';
        f << "aimbot.ignoreStill=" << Aimbot::ignoreStill << '\n';
        f << "aimbot.ignoreNpcs=" << Aimbot::ignoreNpcs << '\n';
        f << "trigger.enabled=" << Trigger::enabled << '\n';
        f << "trigger.delayMs=" << Trigger::delayMs << '\n';
        f << "offscreen.enabled=" << Offscreen::enabled << '\n';
        f << "offscreen.size=" << Offscreen::size << '\n';
        f << "offscreen.margin=" << (int)Offscreen::margin << '\n';
        f << "offscreen.color=" << Offscreen::color << '\n';
    }

    inline void Load()
    {
        std::ifstream f(ConfigPath());
        if (!f)
        {
            NormalizeMenuKeys();
            return;
        }

        std::string line;
        while (std::getline(f, line))
        {
            const auto p = line.find('=');
            if (p == std::string::npos)
                continue;

            const std::string key = line.substr(0, p);
            const std::string val = line.substr(p + 1);

            try
            {
                if (key == "box.tracerSpeed")
                {
                    Box::tracerSpeed = std::clamp(std::stof(val), 0.25f, 3.0f);
                    continue;
                }
                if (key == "visual.nameScale")
                {
                    Visuals::nameScale = std::clamp(std::stof(val), 0.50f, 1.0f);
                    continue;
                }

                const long long v = std::stoll(val);

                if (key == "box.enabled")
                {
                    Box::enabled = v != 0;
                    continue;
                }
                if (key == "box.corner")
                {
                    Box::corner = v != 0;
                    continue;
                }
                if (key == "box.outline")
                {
                    Box::outline = v != 0;
                    continue;
                }
                if (key == "box.style")
                {
                    Box::style = std::clamp((int)v, 0, 2);
                    continue;
                }
                if (key == "box.thickness")
                {
                    Box::thickness = std::clamp((int)v, 1, 4);
                    continue;
                }
                if (key == "box.tracerThickness")
                {
                    Box::tracerThickness = std::clamp((int)v, 1, 3);
                    continue;
                }
                if (key == "box.tracerLength")
                {
                    Box::tracerLength = std::clamp((int)v, 5, 65);
                    continue;
                }
                if (key == "box.color")
                {
                    Box::color = (std::uint32_t)v;
                    continue;
                }
                if (key == "box.outlineColor")
                {
                    Box::outlineColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "box.tracerColor")
                {
                    Box::tracerColor = (std::uint32_t)v;
                    continue;
                }

                if (key == "fill.enabled")
                {
                    Fill::enabled = v != 0;
                    continue;
                }
                if (key == "fill.gradient")
                {
                    Fill::gradient = v != 0;
                    continue;
                }
                if (key == "fill.fadeMiddle")
                {
                    Fill::fadeMiddle = v != 0;
                    continue;
                }
                if (key == "fill.body")
                {
                    Fill::body = v != 0;
                    continue;
                }
                if (key == "fill.bodyColor")
                {
                    Fill::bodyColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "fill.alpha")
                {
                    Fill::alpha = std::clamp((int)v, 25, 255);
                    continue;
                }
                if (key == "fill.topR")
                {
                    Fill::topR = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "fill.topG")
                {
                    Fill::topG = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "fill.topB")
                {
                    Fill::topB = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "fill.bottomR")
                {
                    Fill::bottomR = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "fill.bottomG")
                {
                    Fill::bottomG = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "fill.bottomB")
                {
                    Fill::bottomB = std::clamp((int)v, 0, 255);
                    continue;
                }

                if (key == "health.enabled")
                {
                    Health::enabled = v != 0;
                    continue;
                }
                if (key == "health.text")
                {
                    Health::text = v != 0;
                    continue;
                }
                if (key == "health.width")
                {
                    Health::width = std::clamp((int)v, 1, 5);
                    continue;
                }
                if (key == "health.highR")
                {
                    Health::highR = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.highG")
                {
                    Health::highG = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.highB")
                {
                    Health::highB = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.highA")
                {
                    Health::highA = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.lowR")
                {
                    Health::lowR = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.lowG")
                {
                    Health::lowG = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.lowB")
                {
                    Health::lowB = std::clamp((int)v, 0, 255);
                    continue;
                }
                if (key == "health.lowA")
                {
                    Health::lowA = std::clamp((int)v, 0, 255);
                    continue;
                }

                if (key == "visual.skeleton")
                {
                    Visuals::skeleton = v != 0;
                    continue;
                }
                if (key == "visual.skeletonStyle")
                {
                    Visuals::skeletonStyle = std::clamp((int)v, 0, 3);
                    continue;
                }
                if (key == "visual.skeletonThickness")
                {
                    Visuals::skeletonThickness = std::clamp((int)v, 1, 3);
                    continue;
                }
                if (key == "visual.skeletonAnimSpeed")
                {
                    Visuals::skeletonAnimSpeed = std::clamp((float)v / 1000.0f, 0.25f, 3.0f);
                    continue;
                }
                if (key == "visual.snapline")
                {
                    Visuals::snapline = v != 0;
                    continue;
                }
                if (key == "visual.snaplinePosition")
                {
                    Visuals::snaplinePosition = std::clamp((int)v, 0, 2);
                    continue;
                }
                if (key == "visual.snaplineTarget")
                {
                    Visuals::snaplineTarget = std::clamp((int)v, 0, 1);
                    continue;
                }
                if (key == "visual.snaplineStyle")
                {
                    Visuals::snaplineStyle = std::clamp((int)v, 0, 1);
                    continue;
                }
                if (key == "visual.snaplineThickness")
                {
                    Visuals::snaplineThickness = std::clamp((int)v, 1, 3);
                    continue;
                }
                if (key == "visual.name")
                {
                    Visuals::name = v != 0;
                    continue;
                }
                if (key == "visual.armor")
                {
                    Visuals::armor = v != 0;
                    continue;
                }
                if (key == "visual.armorWidth")
                {
                    Visuals::armorWidth = std::clamp((int)v, 1, 6);
                    continue;
                }
                if (key == "visual.weapon")
                {
                    Visuals::weapon = v != 0;
                    continue;
                }
                if (key == "visual.distance")
                {
                    Visuals::distance = v != 0;
                    continue;
                }
                if (key == "visual.skeletonColor")
                {
                    Visuals::skeletonColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "visual.snaplineColor")
                {
                    Visuals::snaplineColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "visual.nameColor")
                {
                    Visuals::nameColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "visual.armorColor")
                {
                    Visuals::armorColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "visual.weaponColor")
                {
                    Visuals::weaponColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "visual.distanceColor")
                {
                    Visuals::distanceColor = (std::uint32_t)v;
                    continue;
                }

                if (key == "general.deathmatch")
                {
                    General::deathmatch = v != 0;
                    continue;
                }
                if (key == "general.overlayFps")
                {
                    General::overlayFps = std::clamp((int)v, 20, 144);
                    continue;
                }
                if (key == "radar.enabled")
                {
                    Radar::enabled = v != 0;
                    continue;
                }
                if (key == "radar.size")
                {
                    Radar::size = std::clamp((int)v, 80, 320);
                    continue;
                }
                if (key == "radar.range")
                {
                    Radar::range = std::clamp((int)v, 10, 150);
                    continue;
                }
                if (key == "radar.corner")
                {
                    Radar::corner = std::clamp((int)v, 0, 3);
                    continue;
                }
                if (key == "menu.theme")
                {
                    MenuTheme::accent = std::clamp((int)v, 0, 3);
                    continue;
                }
                if (key == "menu.lang")
                {
                    MenuLang::lang = std::clamp((int)v, 0, 1);
                    continue;
                }
                if (key == "menu.x")
                {
                    MenuPosition::x = (int)v;
                    continue;
                }
                if (key == "menu.y")
                {
                    MenuPosition::y = (int)v;
                    continue;
                }
                if (key == "menu.closeKey")
                {
                    MenuInput::closeKey = std::clamp((int)v, 1, 255);
                    if (MenuInput::closeKey == VK_LBUTTON || MenuInput::closeKey == VK_RBUTTON)
                        MenuInput::closeKey = VK_F11;
                    continue;
                }
                if (key == "menu.panicKey")
                {
                    MenuInput::panicKey = std::clamp((int)v, 1, 255);
                    if (MenuInput::panicKey == VK_LBUTTON || MenuInput::panicKey == VK_RBUTTON)
                        MenuInput::panicKey = VK_END;
                    continue;
                }

                if (key == "aimbot.enabled")
                {
                    Aimbot::enabled = v != 0;
                    continue;
                }
                if (key == "aimbot.key")
                {
                    Aimbot::key = std::clamp((int)v, 1, 255);
                    continue;
                }
                if (key == "aimbot.fov")
                {
                    Aimbot::fov = std::clamp((int)v, 5, 180);
                    continue;
                }
                if (key == "aimbot.smooth")
                {
                    Aimbot::smooth = std::clamp((int)v, 1, 30);
                    continue;
                }
                if (key == "aimbot.maxDistance")
                {
                    Aimbot::maxDistance = std::clamp((int)v, 100, 2000);
                    continue;
                }
                if (key == "aimbot.showFovCircle")
                {
                    Aimbot::showFovCircle = v != 0;
                    continue;
                } // NOVO
                if (key == "aimbot.fovCircleColor")
                {
                    Aimbot::fovCircleColor = (std::uint32_t)v;
                    continue;
                }
                if (key == "aimbot.mouseMode")
                {
                    Aimbot::mouseMode = v != 0;
                    continue;
                }
                if (key == "aimbot.mfactor")
                {
                    Aimbot::mfactor = std::clamp((int)v, 20, 200);
                    continue;
                }
                if (key == "aimbot.hitbox")
                {
                    Aimbot::hitbox = std::clamp((int)v, 0, 3);
                    continue;
                }
                if (key == "aimbot.smoothY")
                {
                    Aimbot::smoothY = std::clamp((int)v, 1, 30);
                    continue;
                }
                if (key == "aimbot.humanize")
                {
                    Aimbot::humanize = v != 0;
                    continue;
                }
                if (key == "aimbot.sticky")
                {
                    Aimbot::sticky = v != 0;
                    continue;
                }
                if (key == "aimbot.predict")
                {
                    Aimbot::predict = v != 0;
                    continue;
                }
                if (key == "aimbot.reactionMs")
                {
                    Aimbot::reactionMs = std::clamp((int)v, 0, 500);
                    continue;
                }
                if (key == "aimbot.visibleMode")
                {
                    Aimbot::visibleMode = std::clamp((int)v, 0, 2);
                    continue;
                }
                if (key == "aimbot.visGateMigrated")
                {
                    Aimbot::visGateMigrated = v != 0;
                    continue;
                }
                if (key == "aimbot.visibleOnly") // compat: config antiga
                {
                    Aimbot::visibleMode = (v != 0) ? 2 : 0;
                    continue;
                }
                if (key == "aimbot.ignoreStill")
                {
                    Aimbot::ignoreStill = v != 0;
                    continue;
                }
                if (key == "aimbot.ignoreNpcs")
                {
                    Aimbot::ignoreNpcs = v != 0;
                    continue;
                }
                if (key == "trigger.enabled")
                {
                    Trigger::enabled = v != 0;
                    continue;
                }
                if (key == "trigger.delayMs")
                {
                    Trigger::delayMs = std::clamp((int)v, 50, 400);
                    continue;
                }
                if (key == "offscreen.enabled")
                {
                    Offscreen::enabled = v != 0;
                    continue;
                }
                if (key == "offscreen.size")
                {
                    Offscreen::size = std::clamp((int)v, 8, 32);
                    continue;
                }
                if (key == "offscreen.margin")
                {
                    Offscreen::margin = std::clamp((float)v, 8.0f, 160.0f);
                    continue;
                }
                if (key == "offscreen.color")
                {
                    Offscreen::color = static_cast<std::uint32_t>(v);
                    continue;
                }
            }
            catch (...)
            {
            }
        }

        Box::corner = (Box::style == 1);
        // migração: o gate de visibilidade era ligado por padrão e fazia a mira
        // "puxar só às vezes". Desliga uma vez; depois a escolha do menu vale.
        if (!Aimbot::visGateMigrated)
        {
            if (Aimbot::visibleMode == 2)
                Aimbot::visibleMode = 0;
            Aimbot::visGateMigrated = true;
        }
        NormalizeMenuKeys();
    }

    inline int FindPalette(std::uint32_t c)
    {
        int r, g, b, a;
        Unpack(c, r, g, b, a);
        for (int i = 0; i < (int)palette.size(); ++i)
            if (palette[i].r == r && palette[i].g == g && palette[i].b == b)
                return i;
        return -1;
    }
    inline int FindPalette(int r, int g, int b)
    {
        for (int i = 0; i < (int)palette.size(); ++i)
            if (palette[i].r == r && palette[i].g == g && palette[i].b == b)
                return i;
        return -1;
    }
    inline const char *ColorName(std::uint32_t c)
    {
        int i = FindPalette(c);
        return i >= 0 ? palette[i].name : "CUSTOM";
    }
    inline const char *ColorName(int r, int g, int b)
    {
        int i = FindPalette(r, g, b);
        return i >= 0 ? palette[i].name : "CUSTOM";
    }
    inline void NextColor(std::uint32_t &c)
    {
        int i = FindPalette(c);
        i = (i + 1) % (int)palette.size();
        int a = 255, r, g, b;
        Unpack(c, r, g, b, a);
        c = Packed(palette[i].r, palette[i].g, palette[i].b, a);
    }
    inline void NextColor(int &r, int &g, int &b)
    {
        int i = FindPalette(r, g, b);
        i = (i + 1) % (int)palette.size();
        r = palette[i].r;
        g = palette[i].g;
        b = palette[i].b;
    }
}