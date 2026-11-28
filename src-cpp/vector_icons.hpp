#pragma once

#include "imgui/imgui.h"
#include "animation_system.hpp"
#include <cmath>

namespace Icons {

enum class Type {
    Home,
    Plus,
    PlusCircle,
    PlusFolder,
    PlusFile,
    Folder,
    FolderSearch,
    FolderOpen,
    FileText,
    File,
    Edit,
    Trash,
    Settings,
    Search,
    LayoutGrid,
    List,
    Clock,
    Check,
    CheckCircle,
    X,
    XCircle,
    ChevronDown,
    ChevronRight,
    ArrowLeft,
    Save,
    Export,
    Import,
    Palette,
    SortAsc,
    SortDesc,
    Heart,
    ExternalLink
};

inline void Draw(Type type, ImDrawList* drawList, ImVec2 pos, float size, ImU32 color, float thickness = 2.0f) {
    if (!drawList || size <= 0.0f) return;

    // Helper lambda to map 0..24 viewBox coordinates to target screen rectangle
    auto pt = [pos, size](float x, float y) -> ImVec2 {
        return ImVec2(pos.x + (x / 24.0f) * size, pos.y + (y / 24.0f) * size);
    };

    float actualThickness = (size / 24.0f) * thickness;
    if (actualThickness < 1.0f) actualThickness = 1.0f;

    switch (type) {
        case Type::Home: {
            // House roof + body
            drawList->PathLineTo(pt(3.0f, 9.5f));
            drawList->PathLineTo(pt(12.0f, 2.5f));
            drawList->PathLineTo(pt(21.0f, 9.5f));
            drawList->PathLineTo(pt(21.0f, 20.0f));
            drawList->PathLineTo(pt(15.0f, 20.0f));
            drawList->PathLineTo(pt(15.0f, 13.0f));
            drawList->PathLineTo(pt(9.0f, 13.0f));
            drawList->PathLineTo(pt(9.0f, 20.0f));
            drawList->PathLineTo(pt(3.0f, 20.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);
            break;
        }

                                case Type::Plus: {
            ImVec2 c = pt(12.0f, 12.0f);
            c.x = std::round(c.x);
            c.y = std::round(c.y);
            float len = std::round((size / 24.0f) * 7.0f);
            float t = std::round(actualThickness * 0.5f);
            if (t < 1.0f) t = 1.0f;
            drawList->AddRectFilled(ImVec2(c.x - t, c.y - len), ImVec2(c.x + t, c.y + len), color);
            drawList->AddRectFilled(ImVec2(c.x - len, c.y - t), ImVec2(c.x + len, c.y + t), color);
            break;
        }

        case Type::PlusCircle: {
            ImVec2 c = pt(12.0f, 12.0f);
            c.x = std::round(c.x);
            c.y = std::round(c.y);
            float r = std::round((size / 24.0f) * 9.5f);
            drawList->AddCircle(c, r, color, 32, actualThickness);
            
            float len = std::round((size / 24.0f) * 4.0f);
            float t = std::round(actualThickness * 0.5f);
            if (t < 1.0f) t = 1.0f;
            drawList->AddRectFilled(ImVec2(c.x - t, c.y - len), ImVec2(c.x + t, c.y + len), color);
            drawList->AddRectFilled(ImVec2(c.x - len, c.y - t), ImVec2(c.x + len, c.y + t), color);
            break;
        }

        case Type::PlusFolder:
        case Type::Folder: {
            drawList->PathLineTo(pt(3.0f, 6.0f));
            drawList->PathLineTo(pt(8.5f, 6.0f));
            drawList->PathLineTo(pt(10.5f, 8.5f));
            drawList->PathLineTo(pt(21.0f, 8.5f));
            drawList->PathLineTo(pt(21.0f, 19.0f));
            drawList->PathLineTo(pt(3.0f, 19.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);
            break;
        }

        case Type::FolderOpen: {
            // Back folder tab
            drawList->PathLineTo(pt(3.0f, 17.0f));
            drawList->PathLineTo(pt(3.0f, 6.0f));
            drawList->PathLineTo(pt(8.5f, 6.0f));
            drawList->PathLineTo(pt(10.5f, 8.5f));
            drawList->PathLineTo(pt(20.0f, 8.5f));
            drawList->PathLineTo(pt(20.0f, 12.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Open front flap
            drawList->PathLineTo(pt(3.0f, 19.0f));
            drawList->PathLineTo(pt(6.0f, 12.0f));
            drawList->PathLineTo(pt(22.0f, 12.0f));
            drawList->PathLineTo(pt(19.0f, 19.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);
            break;
        }

        case Type::FolderSearch: {
            // Folder outline
            drawList->PathLineTo(pt(3.0f, 6.0f));
            drawList->PathLineTo(pt(8.5f, 6.0f));
            drawList->PathLineTo(pt(10.5f, 8.5f));
            drawList->PathLineTo(pt(21.0f, 8.5f));
            drawList->PathLineTo(pt(21.0f, 13.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            drawList->PathLineTo(pt(11.0f, 19.0f));
            drawList->PathLineTo(pt(3.0f, 19.0f));
            drawList->PathLineTo(pt(3.0f, 6.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Magnifying glass at bottom-right
            drawList->AddCircle(pt(16.5f, 16.5f), (size / 24.0f) * 3.5f, color, 16, actualThickness);
            drawList->AddLine(pt(19.0f, 19.0f), pt(22.0f, 22.0f), color, actualThickness);
            break;
        }

        case Type::FileText: {
            // Page outline
            drawList->PathLineTo(pt(5.0f, 3.0f));
            drawList->PathLineTo(pt(14.0f, 3.0f));
            drawList->PathLineTo(pt(19.0f, 8.0f));
            drawList->PathLineTo(pt(19.0f, 21.0f));
            drawList->PathLineTo(pt(5.0f, 21.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);

            // Fold
            drawList->AddLine(pt(14.0f, 3.0f), pt(14.0f, 8.0f), color, actualThickness);
            drawList->AddLine(pt(14.0f, 8.0f), pt(19.0f, 8.0f), color, actualThickness);

            // Text lines
            drawList->AddLine(pt(8.0f, 12.0f), pt(16.0f, 12.0f), color, actualThickness);
            drawList->AddLine(pt(8.0f, 16.0f), pt(14.0f, 16.0f), color, actualThickness);
            break;
        }

        case Type::PlusFile:
        case Type::File: {
            drawList->PathLineTo(pt(5.0f, 3.0f));
            drawList->PathLineTo(pt(14.0f, 3.0f));
            drawList->PathLineTo(pt(19.0f, 8.0f));
            drawList->PathLineTo(pt(19.0f, 21.0f));
            drawList->PathLineTo(pt(5.0f, 21.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);

            drawList->AddLine(pt(14.0f, 3.0f), pt(14.0f, 8.0f), color, actualThickness);
            drawList->AddLine(pt(14.0f, 8.0f), pt(19.0f, 8.0f), color, actualThickness);
            break;
        }

        case Type::Trash: {
            // Lid
            drawList->AddLine(pt(3.0f, 6.0f), pt(21.0f, 6.0f), color, actualThickness);
            drawList->AddLine(pt(9.0f, 6.0f), pt(9.0f, 3.5f), color, actualThickness);
            drawList->AddLine(pt(9.0f, 3.5f), pt(15.0f, 3.5f), color, actualThickness);
            drawList->AddLine(pt(15.0f, 3.5f), pt(15.0f, 6.0f), color, actualThickness);

            // Can body
            drawList->PathLineTo(pt(5.5f, 6.0f));
            drawList->PathLineTo(pt(6.5f, 20.0f));
            drawList->PathLineTo(pt(17.5f, 20.0f));
            drawList->PathLineTo(pt(18.5f, 6.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Inside vertical ribs
            drawList->AddLine(pt(10.0f, 10.0f), pt(10.0f, 16.0f), color, actualThickness);
            drawList->AddLine(pt(14.0f, 10.0f), pt(14.0f, 16.0f), color, actualThickness);
            break;
        }

        case Type::Edit: {
            // Pencil angled
            drawList->PathLineTo(pt(16.5f, 3.5f));
            drawList->PathLineTo(pt(20.5f, 7.5f));
            drawList->PathLineTo(pt(7.5f, 20.5f));
            drawList->PathLineTo(pt(3.0f, 21.0f));
            drawList->PathLineTo(pt(3.5f, 16.5f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);

            drawList->AddLine(pt(13.5f, 6.5f), pt(17.5f, 10.5f), color, actualThickness);
            break;
        }

        case Type::Settings: {
            // Cogwheel / Gear
            ImVec2 center = pt(12.0f, 12.0f);
            float rInner = (size / 24.0f) * 3.5f;
            drawList->AddCircle(center, rInner, color, 16, actualThickness);

            // 8 outer teeth
            int numTeeth = 8;
            for (int i = 0; i < numTeeth; ++i) {
                float angle = i * (6.2831853f / numTeeth);
                float cosA = cosf(angle);
                float sinA = sinf(angle);
                ImVec2 p1 = ImVec2(center.x + cosA * (size / 24.0f) * 6.5f, center.y + sinA * (size / 24.0f) * 6.5f);
                ImVec2 p2 = ImVec2(center.x + cosA * (size / 24.0f) * 9.5f, center.y + sinA * (size / 24.0f) * 9.5f);
                drawList->AddLine(p1, p2, color, actualThickness * 1.5f);
            }
            drawList->AddCircle(center, (size / 24.0f) * 6.5f, color, 24, actualThickness);
            break;
        }

        case Type::Search: {
            drawList->AddCircle(pt(10.5f, 10.5f), (size / 24.0f) * 6.5f, color, 24, actualThickness);
            drawList->AddLine(pt(15.5f, 15.5f), pt(21.0f, 21.0f), color, actualThickness);
            break;
        }

        case Type::LayoutGrid: {
            // 4 mini square tiles
            drawList->AddRect(pt(3.0f, 3.0f), pt(10.0f, 10.0f), color, (size / 24.0f) * 1.5f, 0, actualThickness);
            drawList->AddRect(pt(14.0f, 3.0f), pt(21.0f, 10.0f), color, (size / 24.0f) * 1.5f, 0, actualThickness);
            drawList->AddRect(pt(3.0f, 14.0f), pt(10.0f, 21.0f), color, (size / 24.0f) * 1.5f, 0, actualThickness);
            drawList->AddRect(pt(14.0f, 14.0f), pt(21.0f, 21.0f), color, (size / 24.0f) * 1.5f, 0, actualThickness);
            break;
        }

        case Type::List: {
            // 3 lines + 3 dots
            drawList->AddCircleFilled(pt(4.0f, 6.0f), (size / 24.0f) * 1.5f, color);
            drawList->AddCircleFilled(pt(4.0f, 12.0f), (size / 24.0f) * 1.5f, color);
            drawList->AddCircleFilled(pt(4.0f, 18.0f), (size / 24.0f) * 1.5f, color);

            drawList->AddLine(pt(9.0f, 6.0f), pt(21.0f, 6.0f), color, actualThickness);
            drawList->AddLine(pt(9.0f, 12.0f), pt(21.0f, 12.0f), color, actualThickness);
            drawList->AddLine(pt(9.0f, 18.0f), pt(21.0f, 18.0f), color, actualThickness);
            break;
        }

        case Type::Clock: {
            drawList->AddCircle(pt(12.0f, 12.0f), (size / 24.0f) * 9.5f, color, 32, actualThickness);
            drawList->AddLine(pt(12.0f, 6.5f), pt(12.0f, 12.0f), color, actualThickness);
            drawList->AddLine(pt(12.0f, 12.0f), pt(16.0f, 14.0f), color, actualThickness);
            break;
        }

        case Type::Check: {
            drawList->PathLineTo(pt(4.0f, 12.5f));
            drawList->PathLineTo(pt(9.5f, 17.5f));
            drawList->PathLineTo(pt(20.0f, 6.5f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::CheckCircle: {
            drawList->AddCircle(pt(12.0f, 12.0f), (size / 24.0f) * 9.5f, color, 32, actualThickness);
            drawList->PathLineTo(pt(7.5f, 12.5f));
            drawList->PathLineTo(pt(10.5f, 15.5f));
            drawList->PathLineTo(pt(16.5f, 9.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::X: {
            ImVec2 c = pt(12.0f, 12.0f);
            c.x = std::round(c.x);
            c.y = std::round(c.y);
            
            float th = std::round(actualThickness);
            if (th < 1.0f) th = 1.0f;
            float cr = std::round((size / 24.0f) * 6.5f);
            
            float n = th * 0.5f * 0.707106f;

            // Bar 1: \ (top-left to bottom-right)
            drawList->AddQuadFilled(
                ImVec2(c.x - cr + n, c.y - cr - n),
                ImVec2(c.x + cr + n, c.y + cr - n),
                ImVec2(c.x + cr - n, c.y + cr + n),
                ImVec2(c.x - cr - n, c.y - cr + n),
                color
            );

            // Bar 2: / (bottom-left to top-right)
            drawList->AddQuadFilled(
                ImVec2(c.x - cr - n, c.y + cr - n),
                ImVec2(c.x + cr - n, c.y - cr - n),
                ImVec2(c.x + cr + n, c.y - cr + n),
                ImVec2(c.x - cr + n, c.y + cr + n),
                color
            );
            break;
        }

        case Type::XCircle: {
            ImVec2 c = pt(12.0f, 12.0f);
            c.x = std::round(c.x);
            c.y = std::round(c.y);
            float r = std::round((size / 24.0f) * 9.5f);
            drawList->AddCircle(c, r, color, 32, actualThickness);

            float th = std::round(actualThickness);
            if (th < 1.0f) th = 1.0f;
            float cr = std::round((size / 24.0f) * 3.5f);

            float n = th * 0.5f * 0.707106f;

            // Bar 1: \ (top-left to bottom-right)
            drawList->AddQuadFilled(
                ImVec2(c.x - cr + n, c.y - cr - n),
                ImVec2(c.x + cr + n, c.y + cr - n),
                ImVec2(c.x + cr - n, c.y + cr + n),
                ImVec2(c.x - cr - n, c.y - cr + n),
                color
            );

            // Bar 2: / (bottom-left to top-right)
            drawList->AddQuadFilled(
                ImVec2(c.x - cr - n, c.y + cr - n),
                ImVec2(c.x + cr - n, c.y - cr - n),
                ImVec2(c.x + cr + n, c.y - cr + n),
                ImVec2(c.x - cr + n, c.y + cr + n),
                color
            );
            break;
        }

        case Type::ChevronDown: {
            drawList->PathLineTo(pt(6.0f, 9.0f));
            drawList->PathLineTo(pt(12.0f, 15.0f));
            drawList->PathLineTo(pt(18.0f, 9.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::ChevronRight: {
            drawList->PathLineTo(pt(9.0f, 6.0f));
            drawList->PathLineTo(pt(15.0f, 12.0f));
            drawList->PathLineTo(pt(9.0f, 18.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::ArrowLeft: {
            drawList->AddLine(pt(19.0f, 12.0f), pt(5.0f, 12.0f), color, actualThickness);
            drawList->PathLineTo(pt(11.0f, 6.0f));
            drawList->PathLineTo(pt(5.0f, 12.0f));
            drawList->PathLineTo(pt(11.0f, 18.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::Save: {
            drawList->PathLineTo(pt(5.0f, 3.0f));
            drawList->PathLineTo(pt(16.0f, 3.0f));
            drawList->PathLineTo(pt(21.0f, 8.0f));
            drawList->PathLineTo(pt(21.0f, 21.0f));
            drawList->PathLineTo(pt(5.0f, 21.0f));
            drawList->PathStroke(color, ImDrawFlags_Closed, actualThickness);

            // Shutter
            drawList->AddRect(pt(7.0f, 3.0f), pt(15.0f, 8.0f), color, 0, 0, actualThickness);
            // Label
            drawList->AddRect(pt(7.0f, 13.0f), pt(17.0f, 21.0f), color, 0, 0, actualThickness);
            break;
        }

        case Type::Export: {
            // Tray
            drawList->PathLineTo(pt(4.0f, 14.0f));
            drawList->PathLineTo(pt(4.0f, 20.0f));
            drawList->PathLineTo(pt(20.0f, 20.0f));
            drawList->PathLineTo(pt(20.0f, 14.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Down arrow
            drawList->AddLine(pt(12.0f, 3.0f), pt(12.0f, 14.0f), color, actualThickness);
            drawList->PathLineTo(pt(7.5f, 9.5f));
            drawList->PathLineTo(pt(12.0f, 14.0f));
            drawList->PathLineTo(pt(16.5f, 9.5f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::Import: {
            // Tray
            drawList->PathLineTo(pt(4.0f, 14.0f));
            drawList->PathLineTo(pt(4.0f, 20.0f));
            drawList->PathLineTo(pt(20.0f, 20.0f));
            drawList->PathLineTo(pt(20.0f, 14.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Up arrow
            drawList->AddLine(pt(12.0f, 14.0f), pt(12.0f, 3.0f), color, actualThickness);
            drawList->PathLineTo(pt(7.5f, 7.5f));
            drawList->PathLineTo(pt(12.0f, 3.0f));
            drawList->PathLineTo(pt(16.5f, 7.5f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }

        case Type::Palette: {
            // Artist palette
            drawList->AddCircle(pt(12.0f, 12.0f), (size / 24.0f) * 9.0f, color, 24, actualThickness);
            drawList->AddCircleFilled(pt(8.5f, 9.0f), (size / 24.0f) * 1.5f, color);
            drawList->AddCircleFilled(pt(13.5f, 7.5f), (size / 24.0f) * 1.5f, color);
            drawList->AddCircleFilled(pt(16.5f, 11.5f), (size / 24.0f) * 1.5f, color);
            break;
        }

        case Type::SortAsc: {
            // Arrow down + 0..1
            drawList->AddLine(pt(6.0f, 5.0f), pt(6.0f, 19.0f), color, actualThickness);
            drawList->PathLineTo(pt(2.5f, 14.5f));
            drawList->PathLineTo(pt(6.0f, 19.0f));
            drawList->PathLineTo(pt(9.5f, 14.5f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Bars
            drawList->AddLine(pt(13.0f, 7.0f), pt(16.0f, 7.0f), color, actualThickness);
            drawList->AddLine(pt(13.0f, 12.0f), pt(19.0f, 12.0f), color, actualThickness);
            drawList->AddLine(pt(13.0f, 17.0f), pt(22.0f, 17.0f), color, actualThickness);
            break;
        }

        case Type::SortDesc: {
            // Arrow up + 1..0
            drawList->AddLine(pt(6.0f, 19.0f), pt(6.0f, 5.0f), color, actualThickness);
            drawList->PathLineTo(pt(2.5f, 9.5f));
            drawList->PathLineTo(pt(6.0f, 5.0f));
            drawList->PathLineTo(pt(9.5f, 9.5f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);

            // Bars
            drawList->AddLine(pt(13.0f, 7.0f), pt(22.0f, 7.0f), color, actualThickness);
            drawList->AddLine(pt(13.0f, 12.0f), pt(19.0f, 12.0f), color, actualThickness);
            drawList->AddLine(pt(13.0f, 17.0f), pt(16.0f, 17.0f), color, actualThickness);
            break;
        }

        case Type::Heart: {
            // Smooth filled symmetric heart
            ImVec2 c1 = pt(8.2f, 8.5f);
            ImVec2 c2 = pt(15.8f, 8.5f);
            float r = (size / 24.0f) * 4.4f;
            drawList->AddCircleFilled(c1, r, color, 20);
            drawList->AddCircleFilled(c2, r, color, 20);
            drawList->AddTriangleFilled(pt(4.15f, 10.3f), pt(19.85f, 10.3f), pt(12.0f, 20.5f), color);
            drawList->AddRectFilled(pt(7.8f, 8.5f), pt(16.2f, 13.0f), color);
            break;
        }

        case Type::ExternalLink: {
            // Open box
            drawList->PathLineTo(pt(18.0f, 13.0f));
            drawList->PathLineTo(pt(18.0f, 19.0f));
            drawList->PathLineTo(pt(5.0f, 19.0f));
            drawList->PathLineTo(pt(5.0f, 6.0f));
            drawList->PathLineTo(pt(11.0f, 6.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            // Arrow
            drawList->AddLine(pt(10.0f, 14.0f), pt(20.0f, 4.0f), color, actualThickness);
            drawList->PathLineTo(pt(15.0f, 4.0f));
            drawList->PathLineTo(pt(20.0f, 4.0f));
            drawList->PathLineTo(pt(20.0f, 9.0f));
            drawList->PathStroke(color, ImDrawFlags_None, actualThickness);
            break;
        }
    }
}

// Widget helper: draws icon + spacing inside ImGui current layout
inline void IconWidget(Type type, float size, ImU32 color, float thickness = 2.0f) {
    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    Draw(type, drawList, cursorPos, size, color, thickness);
    ImGui::Dummy(ImVec2(size, size));
}

// Button with Vector Icon & Text helper (with fluid 60fps animations)
inline bool IconButton(const char* id, Type type, const char* label, const ImVec2& size = ImVec2(0, 0), ImU32 iconColor = 0xFFFFFFFF) {
    ImGui::PushID(id);
    ImGuiStyle& style = ImGui::GetStyle();

    float iconSize = 16.0f;
    float pad = (label && label[0] != '\0') ? 8.0f : 0.0f;
    ImVec2 textSize = (label && label[0] != '\0') ? ImGui::CalcTextSize(label) : ImVec2(0, 0);
    ImVec2 btnSize = size;
    if (btnSize.x <= 0) btnSize.x = iconSize + pad + textSize.x + style.FramePadding.x * 2.0f;
    if (btnSize.y <= 0) btnSize.y = std::max(iconSize, textSize.y) + style.FramePadding.y * 2.0f;

    ImVec2 p = ImGui::GetCursorScreenPos();
    bool isHovered = ImGui::IsMouseHoveringRect(p, ImVec2(p.x + btnSize.x, p.y + btnSize.y));
    float dt = ImGui::GetIO().DeltaTime;

    // Fluid hover + press animation keyed by unique ImGuiID
    ImGuiID animId = ImGui::GetID("##hidden_btn");
    float hoverFactor = Animation::StateTracker::Instance().GetHoverById(animId, isHovered, dt, 15.0f);

    ImVec4 baseBg = style.Colors[ImGuiCol_Button];
    ImVec4 hoverBg = style.Colors[ImGuiCol_ButtonHovered];
    ImVec4 activeBg = style.Colors[ImGuiCol_ButtonActive];
    ImVec4 animBg = Animation::LerpColor(baseBg, hoverBg, hoverFactor);

    ImGui::PushStyleColor(ImGuiCol_Button, animBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, animBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeBg);

    bool clicked = ImGui::Button("##hidden_btn", btnSize);
    bool active = ImGui::IsItemActive();
    float pressFactor = Animation::StateTracker::Instance().GetPressById(animId, active, dt, 24.0f);

    ImGui::PopStyleColor(3);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 currentIconColor = iconColor;
    if (iconColor == 0xFFFFFFFF) {
        ImVec4 baseText = style.Colors[ImGuiCol_Text];
        ImVec4 brightText(1.0f, 1.0f, 1.0f, 1.0f);
        ImVec4 lerped = Animation::LerpColor(baseText, brightText, hoverFactor);
        currentIconColor = ImGui::GetColorU32(lerped);
    }

    // Centered content
    float totalW = (label && label[0] != '\0') ? (iconSize + pad + textSize.x) : iconSize;
    float startX = p.x + (btnSize.x - totalW) * 0.5f;
    float iconY = p.y + (btnSize.y - iconSize) * 0.5f;

    // Smooth tactile press shift
    float pressShiftY = pressFactor * 1.3f;

    Draw(type, drawList, ImVec2(startX, iconY + pressShiftY), iconSize, currentIconColor, 2.0f);

    if (label && label[0] != '\0') {
        float textY = p.y + (btnSize.y - textSize.y) * 0.5f;
        ImVec4 textColor = Animation::LerpColor(style.Colors[ImGuiCol_Text], ImVec4(1.0f, 1.0f, 1.0f, 1.0f), hoverFactor * 0.7f);
        drawList->AddText(ImVec2(startX + iconSize + pad, textY + pressShiftY), ImGui::GetColorU32(textColor), label);
    }

    ImGui::PopID();
    return clicked;
}

// Double Icon Button helper
inline bool DoubleIconButton(const char* id, Type type1, Type type2, const ImVec2& size = ImVec2(0, 0), ImU32 iconColor = 0xFFFFFFFF) {
    ImGui::PushID(id);
    ImGuiStyle& style = ImGui::GetStyle();

    float iconSize = 14.0f;
    float gap = 2.0f;
    ImVec2 btnSize = size;
    if (btnSize.x <= 0) btnSize.x = iconSize * 2.0f + gap + style.FramePadding.x * 2.0f;
    if (btnSize.y <= 0) btnSize.y = iconSize + style.FramePadding.y * 2.0f;

    ImVec2 p = ImGui::GetCursorScreenPos();
    bool isHovered = ImGui::IsMouseHoveringRect(p, ImVec2(p.x + btnSize.x, p.y + btnSize.y));
    float dt = ImGui::GetIO().DeltaTime;

    ImGuiID animId = ImGui::GetID("##hidden_btn");
    float hoverFactor = Animation::StateTracker::Instance().GetHoverById(animId, isHovered, dt, 15.0f);

    ImVec4 baseBg = style.Colors[ImGuiCol_Button];
    ImVec4 hoverBg = style.Colors[ImGuiCol_ButtonHovered];
    ImVec4 activeBg = style.Colors[ImGuiCol_ButtonActive];
    ImVec4 animBg = Animation::LerpColor(baseBg, hoverBg, hoverFactor);

    ImGui::PushStyleColor(ImGuiCol_Button, animBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, animBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, activeBg);

    bool clicked = ImGui::Button("##hidden_btn", btnSize);
    bool active = ImGui::IsItemActive();
    float pressFactor = Animation::StateTracker::Instance().GetPressById(animId, active, dt, 24.0f);

    ImGui::PopStyleColor(3);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImU32 currentIconColor = iconColor;
    if (iconColor == 0xFFFFFFFF) {
        ImVec4 baseText = style.Colors[ImGuiCol_Text];
        ImVec4 brightText(1.0f, 1.0f, 1.0f, 1.0f);
        ImVec4 lerped = Animation::LerpColor(baseText, brightText, hoverFactor);
        currentIconColor = ImGui::GetColorU32(lerped);
    }

    float totalW = iconSize * 2.0f + gap;
    float startX = p.x + (btnSize.x - totalW) * 0.5f;
    float iconY = p.y + (btnSize.y - iconSize) * 0.5f;
    float pressShiftY = pressFactor * 1.3f;

    Draw(type1, drawList, ImVec2(startX, iconY + pressShiftY), iconSize, currentIconColor, 1.8f);
    Draw(type2, drawList, ImVec2(startX + iconSize + gap, iconY + pressShiftY), iconSize, currentIconColor, 1.8f);

    ImGui::PopID();
    return clicked;
}

} // namespace Icons





