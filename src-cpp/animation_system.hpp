#pragma once

#include "imgui/imgui.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <string>

namespace Animation {

// ─── Core Interpolation ──────────────────────────────────────────────────────

inline float SmoothDamp(float current, float target, float speed, float dt) {
    float diff = target - current;
    if (std::abs(diff) < 0.001f) return target;
    float t = std::clamp(speed * dt, 0.0f, 1.0f);
    return current + diff * t;
}

inline float Lerp(float a, float b, float t) {
    return a + (b - a) * std::clamp(t, 0.0f, 1.0f);
}

inline ImVec4 LerpColor(const ImVec4& a, const ImVec4& b, float t) {
    float ct = std::clamp(t, 0.0f, 1.0f);
    return ImVec4(
        a.x + (b.x - a.x) * ct,
        a.y + (b.y - a.y) * ct,
        a.z + (b.z - a.z) * ct,
        a.w + (b.w - a.w) * ct
    );
}

inline ImU32 LerpColorU32(ImU32 a, ImU32 b, float t) {
    ImVec4 ca = ImGui::ColorConvertU32ToFloat4(a);
    ImVec4 cb = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::GetColorU32(LerpColor(ca, cb, t));
}

// ─── Easing Functions ────────────────────────────────────────────────────────

inline float EaseOutCubic(float t) {
    float f = 1.0f - t;
    return 1.0f - (f * f * f);
}

inline float EaseOutQuart(float t) {
    float f = 1.0f - t;
    return 1.0f - (f * f * f * f);
}

inline float EaseOutBack(float t) {
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float f = t - 1.0f;
    return 1.0f + c3 * (f * f * f) + c1 * (f * f);
}

inline float EaseInOutCubic(float t) {
    return t < 0.5f
        ? 4.0f * t * t * t
        : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
}

// ─── View Transition ─────────────────────────────────────────────────────────

struct ViewTransitionState {
    float alpha = 1.0f;
    float offsetY = 0.0f;
    bool isTransitioning = false;

    void Trigger() {
        alpha = 0.0f;
        offsetY = 18.0f;
        isTransitioning = true;
    }

    void Update(float dt) {
        if (alpha < 1.0f || offsetY > 0.01f) {
            alpha = SmoothDamp(alpha, 1.0f, 12.0f, dt);
            offsetY = SmoothDamp(offsetY, 0.0f, 14.0f, dt);
            if (alpha >= 0.999f && offsetY <= 0.05f) {
                alpha = 1.0f;
                offsetY = 0.0f;
                isTransitioning = false;
            }
        }
    }
};

// ─── Toast Animation ─────────────────────────────────────────────────────────

struct ToastAnimState {
    float slideIn = 0.0f;  // 0 = off-screen right, 1 = final position
    float opacity = 0.0f;
};

// ─── Centralized State Tracker ───────────────────────────────────────────────

class StateTracker {
public:
    static StateTracker& Instance() {
        static StateTracker tracker;
        return tracker;
    }

    // Generic hover animation (buttons, cards, anything)
    float GetHover(const std::string& key, bool isHovered, float dt, float speed = 12.0f) {
        float& val = m_hoverStates[key];
        val = SmoothDamp(val, isHovered ? 1.0f : 0.0f, speed, dt);
        return val;
    }

    // ID-keyed hover animation (zero string allocation, collision-free inside loops)
    float GetHoverById(ImGuiID id, bool isHovered, float dt, float speed = 14.0f) {
        float& val = m_idHoverStates[id];
        val = SmoothDamp(val, isHovered ? 1.0f : 0.0f, speed, dt);
        return val;
    }

    // ID-keyed tactile press animation
    float GetPressById(ImGuiID id, bool isActive, float dt, float speed = 22.0f) {
        float& val = m_idPressStates[id];
        val = SmoothDamp(val, isActive ? 1.0f : 0.0f, speed, dt);
        return val;
    }

    // ID-keyed toggle switch animation (initialized cleanly to current boolean state)
    float GetToggle(ImGuiID id, bool value, float dt, float speed = 16.0f) {
        auto it = m_idToggleStates.find(id);
        if (it == m_idToggleStates.end()) {
            float init = value ? 1.0f : 0.0f;
            m_idToggleStates[id] = init;
            return init;
        }
        it->second = SmoothDamp(it->second, value ? 1.0f : 0.0f, speed, dt);
        return it->second;
    }

    // Sidebar navigation button hover
    float GetSidebarHover(int index, bool isHovered, float dt) {
        if (index < 0 || index >= 8) return 0.0f;
        m_sidebarHovers[index] = SmoothDamp(m_sidebarHovers[index], isHovered ? 1.0f : 0.0f, 14.0f, dt);
        return m_sidebarHovers[index];
    }

    // Gliding sidebar active indicator
    float GetSidebarIndicatorY(float targetY, float dt) {
        if (m_indicatorFirstRun) {
            m_indicatorY = targetY;
            m_indicatorFirstRun = false;
        } else {
            m_indicatorY = SmoothDamp(m_indicatorY, targetY, 16.0f, dt);
        }
        return m_indicatorY;
    }

    // Modal scale animation
    float GetModalScale(bool isOpen, float dt) {
        m_modalScale = SmoothDamp(m_modalScale, isOpen ? 1.0f : 0.0f, 18.0f, dt);
        return m_modalScale;
    }

    // Table row hover
    float GetRowHover(int rowIndex, bool isHovered, float dt) {
        std::string key = "row_" + std::to_string(rowIndex);
        float& val = m_hoverStates[key];
        val = SmoothDamp(val, isHovered ? 1.0f : 0.0f, 14.0f, dt);
        return val;
    }

    // Toast slide-in animations
    ToastAnimState& GetToastAnim(uint32_t id) {
        return m_toastAnims[id];
    }

    void ClearToastAnim(uint32_t id) {
        m_toastAnims.erase(id);
    }

private:
    StateTracker() = default;
    std::unordered_map<std::string, float> m_hoverStates;
    std::unordered_map<ImGuiID, float> m_idHoverStates;
    std::unordered_map<ImGuiID, float> m_idPressStates;
    std::unordered_map<ImGuiID, float> m_idToggleStates;
    std::unordered_map<uint32_t, ToastAnimState> m_toastAnims;
    float m_sidebarHovers[8] = { 0 };
    float m_indicatorY = 0.0f;
    bool m_indicatorFirstRun = true;
    float m_modalScale = 0.0f;
};

} // namespace Animation
