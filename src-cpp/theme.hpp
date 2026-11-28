#pragma once

#include "imgui/imgui.h"
#include "models.hpp"
#include <algorithm>
#include <cmath>

namespace AppTheme {

// ─── Material 3 Dynamic Color Tokens ─────────────────────────────────────────

struct Palette {
    const char* name;
    const char* subtitle;

    ImVec4 Surface;
    ImVec4 SurfaceContLow;
    ImVec4 SurfaceCont;
    ImVec4 SurfaceContHigh;
    ImVec4 SurfaceContMax;

    ImVec4 OnSurface;
    ImVec4 OnSurfaceVar;
    ImVec4 Outline;

    ImVec4 Primary;
    ImVec4 PrimaryDark;
    ImVec4 PrimaryHover;
    ImVec4 PrimaryActive;
    ImVec4 PrimarySoft;
    ImVec4 OnPrimary;

    ImVec4 TonalBg;
    ImVec4 TonalHover;
    ImVec4 TonalActive;

    ImVec4 CardHoverBg;
    ImVec4 CardHoverBorder;

    ImVec4 RowBgEven;
    ImVec4 RowBgOdd;
    ImVec4 RowBgHover;
};

inline Palette GetPalette(ThemeMode mode) {
    switch (mode) {
        case ThemeMode::Amethyst:
            return {
                "Amatista", "Violeta profundo",
                ImVec4(0.063f, 0.055f, 0.090f, 1.00f), // #100e17
                ImVec4(0.086f, 0.075f, 0.122f, 1.00f), // #16131f
                ImVec4(0.110f, 0.096f, 0.153f, 1.00f), // #1c1827
                ImVec4(0.149f, 0.130f, 0.204f, 1.00f), // #262134
                ImVec4(0.195f, 0.172f, 0.262f, 0.92f), // #322c43
                ImVec4(0.95f, 0.93f, 0.98f, 1.00f),
                ImVec4(0.64f, 0.60f, 0.74f, 1.00f),
                ImVec4(0.38f, 0.32f, 0.50f, 0.34f),
                ImVec4(0.753f, 0.518f, 0.988f, 1.00f), // #C084FC
                ImVec4(0.486f, 0.227f, 0.929f, 1.00f), // #7C3AED
                ImVec4(0.545f, 0.294f, 0.969f, 1.00f),
                ImVec4(0.400f, 0.165f, 0.820f, 1.00f),
                ImVec4(0.340f, 0.160f, 0.620f, 0.45f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.155f, 0.135f, 0.215f, 0.88f),
                ImVec4(0.215f, 0.190f, 0.290f, 0.96f),
                ImVec4(0.265f, 0.235f, 0.350f, 1.00f),
                ImVec4(0.145f, 0.125f, 0.202f, 1.00f),
                ImVec4(0.66f, 0.44f, 0.96f, 0.60f),
                ImVec4(0.075f, 0.065f, 0.106f, 0.48f),
                ImVec4(0.095f, 0.082f, 0.132f, 0.48f),
                ImVec4(0.180f, 0.150f, 0.255f, 0.78f)
            };

        case ThemeMode::Emerald:
            return {
                "Esmeralda", "Menta y bosque",
                ImVec4(0.047f, 0.078f, 0.071f, 1.00f), // #0c1412
                ImVec4(0.067f, 0.106f, 0.096f, 1.00f), // #111b18
                ImVec4(0.086f, 0.133f, 0.120f, 1.00f), // #16221f
                ImVec4(0.118f, 0.176f, 0.158f, 1.00f), // #1e2d28
                ImVec4(0.155f, 0.228f, 0.204f, 0.92f), // #273a34
                ImVec4(0.93f, 0.97f, 0.95f, 1.00f),
                ImVec4(0.56f, 0.68f, 0.64f, 1.00f),
                ImVec4(0.24f, 0.42f, 0.36f, 0.34f),
                ImVec4(0.204f, 0.827f, 0.600f, 1.00f), // #34D399
                ImVec4(0.020f, 0.588f, 0.412f, 1.00f), // #059669
                ImVec4(0.063f, 0.678f, 0.486f, 1.00f),
                ImVec4(0.015f, 0.470f, 0.325f, 1.00f),
                ImVec4(0.020f, 0.350f, 0.250f, 0.45f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.118f, 0.178f, 0.158f, 0.88f),
                ImVec4(0.165f, 0.245f, 0.218f, 0.96f),
                ImVec4(0.210f, 0.300f, 0.268f, 1.00f),
                ImVec4(0.112f, 0.170f, 0.152f, 1.00f),
                ImVec4(0.20f, 0.78f, 0.56f, 0.55f),
                ImVec4(0.055f, 0.090f, 0.082f, 0.48f),
                ImVec4(0.072f, 0.114f, 0.104f, 0.48f),
                ImVec4(0.125f, 0.210f, 0.185f, 0.78f)
            };

        case ThemeMode::Sunset:
            return {
                "Atardecer", "Obsidiana y ámbar",
                ImVec4(0.082f, 0.063f, 0.051f, 1.00f), // #15100d
                ImVec4(0.110f, 0.082f, 0.067f, 1.00f), // #1c1511
                ImVec4(0.137f, 0.102f, 0.082f, 1.00f), // #231a15
                ImVec4(0.180f, 0.135f, 0.108f, 1.00f), // #2e221b
                ImVec4(0.235f, 0.178f, 0.142f, 0.92f), // #3c2d24
                ImVec4(0.97f, 0.94f, 0.92f, 1.00f),
                ImVec4(0.70f, 0.62f, 0.57f, 1.00f),
                ImVec4(0.48f, 0.34f, 0.25f, 0.34f),
                ImVec4(0.984f, 0.573f, 0.235f, 1.00f), // #FB923C
                ImVec4(0.918f, 0.345f, 0.047f, 1.00f), // #EA580C
                ImVec4(0.976f, 0.451f, 0.086f, 1.00f),
                ImVec4(0.760f, 0.255f, 0.035f, 1.00f),
                ImVec4(0.480f, 0.200f, 0.040f, 0.45f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.185f, 0.138f, 0.110f, 0.88f),
                ImVec4(0.250f, 0.188f, 0.150f, 0.96f),
                ImVec4(0.305f, 0.230f, 0.185f, 1.00f),
                ImVec4(0.172f, 0.128f, 0.102f, 1.00f),
                ImVec4(0.96f, 0.52f, 0.20f, 0.58f),
                ImVec4(0.095f, 0.072f, 0.058f, 0.48f),
                ImVec4(0.118f, 0.088f, 0.072f, 0.48f),
                ImVec4(0.230f, 0.160f, 0.120f, 0.78f)
            };

        case ThemeMode::Rose:
            return {
                "Rosa Neón", "Ciruela y magenta",
                ImVec4(0.086f, 0.059f, 0.078f, 1.00f), // #160f14
                ImVec4(0.114f, 0.078f, 0.102f, 1.00f), // #1d141a
                ImVec4(0.141f, 0.098f, 0.125f, 1.00f), // #241920
                ImVec4(0.184f, 0.129f, 0.165f, 1.00f), // #2f212a
                ImVec4(0.238f, 0.170f, 0.214f, 0.92f), // #3d2b37
                ImVec4(0.97f, 0.93f, 0.96f, 1.00f),
                ImVec4(0.70f, 0.59f, 0.66f, 1.00f),
                ImVec4(0.48f, 0.29f, 0.41f, 0.34f),
                ImVec4(0.957f, 0.447f, 0.714f, 1.00f), // #F472B6
                ImVec4(0.859f, 0.153f, 0.467f, 1.00f), // #DB2777
                ImVec4(0.925f, 0.235f, 0.545f, 1.00f),
                ImVec4(0.720f, 0.110f, 0.380f, 1.00f),
                ImVec4(0.450f, 0.100f, 0.280f, 0.45f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.188f, 0.132f, 0.168f, 0.88f),
                ImVec4(0.255f, 0.180f, 0.228f, 0.96f),
                ImVec4(0.310f, 0.220f, 0.278f, 1.00f),
                ImVec4(0.175f, 0.122f, 0.156f, 1.00f),
                ImVec4(0.92f, 0.40f, 0.68f, 0.58f),
                ImVec4(0.100f, 0.068f, 0.090f, 0.48f),
                ImVec4(0.122f, 0.084f, 0.110f, 0.48f),
                ImVec4(0.240f, 0.145f, 0.205f, 0.78f)
            };

        case ThemeMode::MinimalMono:
            return {
                "Monocromo", "Zinc oscuro minimalista",
                ImVec4(0.035f, 0.035f, 0.043f, 1.00f), // #09090b
                ImVec4(0.059f, 0.059f, 0.071f, 1.00f), // #0f0f12
                ImVec4(0.082f, 0.082f, 0.096f, 1.00f), // #151518
                ImVec4(0.118f, 0.118f, 0.135f, 1.00f), // #1e1e22
                ImVec4(0.165f, 0.165f, 0.188f, 0.92f), // #2a2a30
                ImVec4(0.96f, 0.96f, 0.98f, 1.00f),
                ImVec4(0.60f, 0.60f, 0.65f, 1.00f),
                ImVec4(0.32f, 0.32f, 0.36f, 0.34f),
                ImVec4(0.894f, 0.894f, 0.906f, 1.00f), // #E4E4E7
                ImVec4(0.260f, 0.260f, 0.295f, 1.00f), // #42424B
                ImVec4(0.340f, 0.340f, 0.385f, 1.00f),
                ImVec4(0.200f, 0.200f, 0.230f, 1.00f),
                ImVec4(0.240f, 0.240f, 0.275f, 0.50f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.125f, 0.125f, 0.145f, 0.88f),
                ImVec4(0.175f, 0.175f, 0.202f, 0.96f),
                ImVec4(0.220f, 0.220f, 0.252f, 1.00f),
                ImVec4(0.115f, 0.115f, 0.135f, 1.00f),
                ImVec4(0.75f, 0.75f, 0.82f, 0.50f),
                ImVec4(0.055f, 0.055f, 0.065f, 0.48f),
                ImVec4(0.072f, 0.072f, 0.084f, 0.48f),
                ImVec4(0.155f, 0.155f, 0.180f, 0.78f)
            };

        case ThemeMode::OceanBlue:
        default:
            return {
                "Océano Azul", "Material You clásico",
                ImVec4(0.067f, 0.071f, 0.082f, 1.00f), // #111215
                ImVec4(0.090f, 0.094f, 0.110f, 1.00f), // #17181c
                ImVec4(0.110f, 0.114f, 0.133f, 1.00f), // #1c1d22
                ImVec4(0.145f, 0.150f, 0.173f, 1.00f), // #252630
                ImVec4(0.192f, 0.200f, 0.227f, 0.90f), // #31333a
                ImVec4(0.94f, 0.94f, 0.96f, 1.00f),
                ImVec4(0.60f, 0.63f, 0.70f, 1.00f),
                ImVec4(0.30f, 0.31f, 0.35f, 0.32f),
                ImVec4(0.541f, 0.706f, 0.980f, 1.00f), // #8AB4FA
                ImVec4(0.102f, 0.451f, 0.910f, 1.00f), // #1A73E8
                ImVec4(0.165f, 0.525f, 0.988f, 1.00f),
                ImVec4(0.082f, 0.380f, 0.800f, 1.00f),
                ImVec4(0.000f, 0.250f, 0.420f, 0.45f),
                ImVec4(1.0f, 1.0f, 1.0f, 1.0f),
                ImVec4(0.155f, 0.160f, 0.188f, 0.85f),
                ImVec4(0.210f, 0.218f, 0.255f, 0.95f),
                ImVec4(0.255f, 0.265f, 0.310f, 1.00f),
                ImVec4(0.140f, 0.145f, 0.172f, 1.00f),
                ImVec4(0.45f, 0.60f, 0.88f, 0.55f),
                ImVec4(0.078f, 0.082f, 0.094f, 0.45f),
                ImVec4(0.095f, 0.099f, 0.113f, 0.45f),
                ImVec4(0.155f, 0.175f, 0.220f, 0.75f)
            };
    }
}

// Live active theme tokens (smoothly interpolated during theme switches)
inline ImVec4 Surface         = GetPalette(ThemeMode::OceanBlue).Surface;
inline ImVec4 SurfaceContLow  = GetPalette(ThemeMode::OceanBlue).SurfaceContLow;
inline ImVec4 SurfaceCont     = GetPalette(ThemeMode::OceanBlue).SurfaceCont;
inline ImVec4 SurfaceContHigh = GetPalette(ThemeMode::OceanBlue).SurfaceContHigh;
inline ImVec4 SurfaceContMax  = GetPalette(ThemeMode::OceanBlue).SurfaceContMax;

inline ImVec4 OnSurface       = GetPalette(ThemeMode::OceanBlue).OnSurface;
inline ImVec4 OnSurfaceVar    = GetPalette(ThemeMode::OceanBlue).OnSurfaceVar;
inline ImVec4 Outline         = GetPalette(ThemeMode::OceanBlue).Outline;

inline ImVec4 Primary         = GetPalette(ThemeMode::OceanBlue).Primary;
inline ImVec4 PrimaryDark     = GetPalette(ThemeMode::OceanBlue).PrimaryDark;
inline ImVec4 PrimaryHover    = GetPalette(ThemeMode::OceanBlue).PrimaryHover;
inline ImVec4 PrimaryActive   = GetPalette(ThemeMode::OceanBlue).PrimaryActive;
inline ImVec4 PrimarySoft     = GetPalette(ThemeMode::OceanBlue).PrimarySoft;
inline ImVec4 OnPrimary       = GetPalette(ThemeMode::OceanBlue).OnPrimary;

inline ImVec4 TonalBg         = GetPalette(ThemeMode::OceanBlue).TonalBg;
inline ImVec4 TonalHover      = GetPalette(ThemeMode::OceanBlue).TonalHover;
inline ImVec4 TonalActive     = GetPalette(ThemeMode::OceanBlue).TonalActive;

inline ImVec4 CardHoverBg     = GetPalette(ThemeMode::OceanBlue).CardHoverBg;
inline ImVec4 CardHoverBorder = GetPalette(ThemeMode::OceanBlue).CardHoverBorder;

inline ImVec4 RowBgEven       = GetPalette(ThemeMode::OceanBlue).RowBgEven;
inline ImVec4 RowBgOdd        = GetPalette(ThemeMode::OceanBlue).RowBgOdd;
inline ImVec4 RowBgHover      = GetPalette(ThemeMode::OceanBlue).RowBgHover;

inline ThemeMode CurrentMode  = ThemeMode::OceanBlue;
inline Palette TargetPalette  = GetPalette(ThemeMode::OceanBlue);
inline bool IsTransitioning   = false;

// ─── Elevation (multi-layered soft glow shadows) ─────────────────────────────

inline void DrawSoftShadow(ImDrawList* dl, ImVec2 pos, ImVec2 size, float rounding, float spread = 10.0f, float alpha = 0.22f) {
    if (!dl || alpha <= 0.001f) return;
    for (int i = 1; i <= 3; ++i) {
        float t = (float)i / 3.0f;
        float s = spread * t;
        float layerAlpha = alpha * (1.15f - t * 0.75f) * 0.45f;
        ImU32 shadowCol = IM_COL32(0, 0, 0, (int)std::clamp(layerAlpha * 255.0f, 0.0f, 255.0f));
        dl->AddRectFilled(
            ImVec2(pos.x - s * 0.45f, pos.y + s * 0.25f),
            ImVec2(pos.x + size.x + s * 0.45f, pos.y + size.y + s * 0.85f),
            shadowCol, rounding + s * 0.5f
        );
    }
}

// ─── Apply Theme to ImGui Style ──────────────────────────────────────────────

inline void ApplyMaterialDesignTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    // Geometry
    style.WindowRounding    = 14.0f;
    style.ChildRounding     = 16.0f;
    style.FrameRounding     = 12.0f;
    style.PopupRounding     = 14.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding      = 10.0f;
    style.TabRounding       = 10.0f;

    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize  = 1.0f;
    style.PopupBorderSize  = 1.0f;
    style.FrameBorderSize  = 0.0f;

    // Compact default padding — panels push their own generous padding
    style.WindowPadding    = ImVec2(12.0f, 10.0f);
    style.FramePadding     = ImVec2(14.0f, 9.0f);
    style.ItemSpacing      = ImVec2(10.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize    = 8.0f;

    // Colors
    colors[ImGuiCol_Text]                  = OnSurface;
    colors[ImGuiCol_TextDisabled]          = OnSurfaceVar;
    colors[ImGuiCol_WindowBg]              = Surface;
    colors[ImGuiCol_ChildBg]               = SurfaceCont;
    colors[ImGuiCol_PopupBg]               = SurfaceContHigh;
    colors[ImGuiCol_Border]                = Outline;
    colors[ImGuiCol_BorderShadow]          = ImVec4(0, 0, 0, 0);

    colors[ImGuiCol_FrameBg]               = SurfaceContMax;
    colors[ImGuiCol_FrameBgHovered]        = ImVec4(SurfaceContMax.x + 0.035f, SurfaceContMax.y + 0.035f, SurfaceContMax.z + 0.035f, 0.96f);
    colors[ImGuiCol_FrameBgActive]         = ImVec4(SurfaceContMax.x + 0.070f, SurfaceContMax.y + 0.070f, SurfaceContMax.z + 0.070f, 1.00f);

    colors[ImGuiCol_TitleBg]               = Surface;
    colors[ImGuiCol_TitleBgActive]         = SurfaceContLow;
    colors[ImGuiCol_TitleBgCollapsed]      = Surface;
    colors[ImGuiCol_MenuBarBg]             = SurfaceContLow;

    colors[ImGuiCol_ScrollbarBg]           = ImVec4(0, 0, 0, 0);
    colors[ImGuiCol_ScrollbarGrab]         = ImVec4(OnSurfaceVar.x, OnSurfaceVar.y, OnSurfaceVar.z, 0.25f);
    colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(OnSurfaceVar.x, OnSurfaceVar.y, OnSurfaceVar.z, 0.45f);
    colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(Primary.x, Primary.y, Primary.z, 0.70f);

    colors[ImGuiCol_CheckMark]             = Primary;
    colors[ImGuiCol_SliderGrab]            = Primary;
    colors[ImGuiCol_SliderGrabActive]      = PrimaryHover;

    // Tonal buttons
    colors[ImGuiCol_Button]                = TonalBg;
    colors[ImGuiCol_ButtonHovered]         = TonalHover;
    colors[ImGuiCol_ButtonActive]          = TonalActive;

    // Headers
    colors[ImGuiCol_Header]                = PrimarySoft;
    colors[ImGuiCol_HeaderHovered]         = ImVec4(PrimarySoft.x, PrimarySoft.y, PrimarySoft.z, 0.65f);
    colors[ImGuiCol_HeaderActive]          = ImVec4(PrimarySoft.x, PrimarySoft.y, PrimarySoft.z, 0.85f);

    colors[ImGuiCol_Separator]             = ImVec4(Outline.x, Outline.y, Outline.z, 0.22f);
    colors[ImGuiCol_SeparatorHovered]      = ImVec4(Primary.x, Primary.y, Primary.z, 0.45f);
    colors[ImGuiCol_SeparatorActive]       = ImVec4(Primary.x, Primary.y, Primary.z, 0.75f);

    // Tables
    colors[ImGuiCol_TableHeaderBg]         = SurfaceCont;
    colors[ImGuiCol_TableBorderStrong]     = ImVec4(Outline.x, Outline.y, Outline.z, 0.50f);
    colors[ImGuiCol_TableBorderLight]      = ImVec4(Outline.x, Outline.y, Outline.z, 0.30f);
    colors[ImGuiCol_TableRowBg]            = RowBgEven;
    colors[ImGuiCol_TableRowBgAlt]         = RowBgOdd;

    colors[ImGuiCol_ModalWindowDimBg]      = ImVec4(0.0f, 0.0f, 0.0f, 0.65f);
}

inline void SetTheme(ThemeMode mode, bool immediate = false) {
    CurrentMode = mode;
    TargetPalette = GetPalette(mode);
    if (immediate) {
        Surface         = TargetPalette.Surface;
        SurfaceContLow  = TargetPalette.SurfaceContLow;
        SurfaceCont     = TargetPalette.SurfaceCont;
        SurfaceContHigh = TargetPalette.SurfaceContHigh;
        SurfaceContMax  = TargetPalette.SurfaceContMax;
        OnSurface       = TargetPalette.OnSurface;
        OnSurfaceVar    = TargetPalette.OnSurfaceVar;
        Outline         = TargetPalette.Outline;
        Primary         = TargetPalette.Primary;
        PrimaryDark     = TargetPalette.PrimaryDark;
        PrimaryHover    = TargetPalette.PrimaryHover;
        PrimaryActive   = TargetPalette.PrimaryActive;
        PrimarySoft     = TargetPalette.PrimarySoft;
        OnPrimary       = TargetPalette.OnPrimary;
        TonalBg         = TargetPalette.TonalBg;
        TonalHover      = TargetPalette.TonalHover;
        TonalActive     = TargetPalette.TonalActive;
        CardHoverBg     = TargetPalette.CardHoverBg;
        CardHoverBorder = TargetPalette.CardHoverBorder;
        RowBgEven       = TargetPalette.RowBgEven;
        RowBgOdd        = TargetPalette.RowBgOdd;
        RowBgHover      = TargetPalette.RowBgHover;
        IsTransitioning = false;
        if (ImGui::GetCurrentContext()) {
            ApplyMaterialDesignTheme();
        }
    } else {
        IsTransitioning = true;
    }
}

inline void UpdateTransition(float dt) {
    if (!IsTransitioning) return;

    float t = std::clamp(11.0f * dt, 0.0f, 1.0f);
    bool done = true;

    auto lerpVec4 = [&](ImVec4& cur, const ImVec4& dst) {
        float diff = std::fabs(dst.x - cur.x) + std::fabs(dst.y - cur.y) +
                     std::fabs(dst.z - cur.z) + std::fabs(dst.w - cur.w);
        if (diff < 0.002f) {
            cur = dst;
        } else {
            cur.x += (dst.x - cur.x) * t;
            cur.y += (dst.y - cur.y) * t;
            cur.z += (dst.z - cur.z) * t;
            cur.w += (dst.w - cur.w) * t;
            done = false;
        }
    };

    lerpVec4(Surface,         TargetPalette.Surface);
    lerpVec4(SurfaceContLow,  TargetPalette.SurfaceContLow);
    lerpVec4(SurfaceCont,     TargetPalette.SurfaceCont);
    lerpVec4(SurfaceContHigh, TargetPalette.SurfaceContHigh);
    lerpVec4(SurfaceContMax,  TargetPalette.SurfaceContMax);
    lerpVec4(OnSurface,       TargetPalette.OnSurface);
    lerpVec4(OnSurfaceVar,    TargetPalette.OnSurfaceVar);
    lerpVec4(Outline,         TargetPalette.Outline);
    lerpVec4(Primary,         TargetPalette.Primary);
    lerpVec4(PrimaryDark,     TargetPalette.PrimaryDark);
    lerpVec4(PrimaryHover,    TargetPalette.PrimaryHover);
    lerpVec4(PrimaryActive,   TargetPalette.PrimaryActive);
    lerpVec4(PrimarySoft,     TargetPalette.PrimarySoft);
    lerpVec4(OnPrimary,       TargetPalette.OnPrimary);
    lerpVec4(TonalBg,         TargetPalette.TonalBg);
    lerpVec4(TonalHover,      TargetPalette.TonalHover);
    lerpVec4(TonalActive,     TargetPalette.TonalActive);
    lerpVec4(CardHoverBg,     TargetPalette.CardHoverBg);
    lerpVec4(CardHoverBorder, TargetPalette.CardHoverBorder);
    lerpVec4(RowBgEven,       TargetPalette.RowBgEven);
    lerpVec4(RowBgOdd,        TargetPalette.RowBgOdd);
    lerpVec4(RowBgHover,      TargetPalette.RowBgHover);

    if (done) {
        IsTransitioning = false;
    }
    if (ImGui::GetCurrentContext()) {
        ApplyMaterialDesignTheme();
    }
}

// ─── Status Chips ────────────────────────────────────────────────────────────

inline ImVec4 GetStatusTextColor(ProjectStatus s) {
    switch (s) {
        case ProjectStatus::Pending:   return ImVec4(0.99f, 0.88f, 0.28f, 1.00f);
        case ProjectStatus::Completed: return ImVec4(0.43f, 0.87f, 0.50f, 1.00f);
        case ProjectStatus::Failed:    return ImVec4(0.97f, 0.44f, 0.44f, 1.00f);
        case ProjectStatus::Document:
        default:                       return ImVec4(0.22f, 0.74f, 0.97f, 1.00f);
    }
}

inline ImVec4 GetStatusBgColor(ProjectStatus s) {
    switch (s) {
        case ProjectStatus::Pending:   return ImVec4(0.21f, 0.16f, 0.00f, 0.65f);
        case ProjectStatus::Completed: return ImVec4(0.02f, 0.18f, 0.09f, 0.65f);
        case ProjectStatus::Failed:    return ImVec4(0.23f, 0.03f, 0.05f, 0.65f);
        case ProjectStatus::Document:
        default:                       return ImVec4(0.03f, 0.18f, 0.29f, 0.65f);
    }
}

inline ImVec4 GetStatusBorderColor(ProjectStatus s) {
    switch (s) {
        case ProjectStatus::Pending:   return ImVec4(0.41f, 0.30f, 0.00f, 0.55f);
        case ProjectStatus::Completed: return ImVec4(0.09f, 0.40f, 0.20f, 0.55f);
        case ProjectStatus::Failed:    return ImVec4(0.53f, 0.07f, 0.13f, 0.55f);
        case ProjectStatus::Document:
        default:                       return ImVec4(0.01f, 0.41f, 0.63f, 0.55f);
    }
}

} // namespace AppTheme
