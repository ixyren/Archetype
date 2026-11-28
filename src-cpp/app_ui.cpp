#include "app_ui.hpp"
#include "theme.hpp"
#include "utils_win32.hpp"
#include "vector_icons.hpp"
#include "animation_system.hpp"
#include "fonts.hpp"
#include "imgui/imgui_internal.h"
#include <algorithm>
#include <cstring>
#include <cmath>

// ═══════════════════════════════════════════════════════════════════════════════
// CONSTRUCTOR / DESTRUCTOR
// ═══════════════════════════════════════════════════════════════════════════════

AppUI::AppUI(ProjectManager& projectManager, HWND hwnd)
    : m_projectManager(projectManager), m_hwnd(hwnd) {
    m_viewMode = m_projectManager.GetViewMode();
    std::string nextId = m_projectManager.CalculateNextId();
    strncpy_s(m_genId, nextId.c_str(), sizeof(m_genId) - 1);
    strncpy_s(m_genTargetPath, "C:/Projects", sizeof(m_genTargetPath) - 1);
    m_viewTransition.Trigger();
}

AppUI::~AppUI() {
    if (m_scanJob && m_scanJob->worker.joinable()) m_scanJob->worker.join();
}

// ═══════════════════════════════════════════════════════════════════════════════
// HELPERS
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::ShowToast(const std::string& message, const std::string& type) {
    static uint32_t s_toastIdCounter = 1;
    ToastNotification t;
    t.id = s_toastIdCounter++;
    t.message = message;
    t.type = type;
    t.timer = 3.5f;
    t.active = true;
    m_toasts.push_back(t);
}

// Material 3 compact tooltip — avoids global WindowPadding bloat
static void AppTooltip(const char* text) {
    if (!text || text[0] == '\0') return;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 6.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(AppTheme::SurfaceContHigh.x, AppTheme::SurfaceContHigh.y, AppTheme::SurfaceContHigh.z, 0.97f));
        ImGui::PushStyleColor(ImGuiCol_Border, AppTheme::Outline);

        ImGui::BeginTooltip();
        if (Fonts::Small) ImGui::PushFont(Fonts::Small);
        ImGui::TextColored(AppTheme::OnSurface, "%s", text);
        if (Fonts::Small) ImGui::PopFont();
        ImGui::EndTooltip();

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
    }
}

// Material 3 Primary Filled Button
static bool MaterialPrimaryButton(const char* id, Icons::Type iconType, const char* label, const ImVec2& size = ImVec2(0, 0)) {
    ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::PrimaryDark);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AppTheme::PrimaryHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, AppTheme::PrimaryActive);
    ImGui::PushStyleColor(ImGuiCol_Text, AppTheme::OnPrimary);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 22.0f);

    bool clicked = Icons::IconButton(id, iconType, label, size, ImGui::GetColorU32(AppTheme::OnPrimary));

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

// Material 3 Tonal Button
static bool MaterialTonalButton(const char* id, Icons::Type iconType, const char* label, const ImVec2& size = ImVec2(0, 0), ImU32 iconColor = 0xFFFFFFFF) {
    ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::TonalBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AppTheme::TonalHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, AppTheme::TonalActive);
    ImGui::PushStyleColor(ImGuiCol_Text, AppTheme::OnSurface);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);

    bool clicked = Icons::IconButton(id, iconType, label, size, iconColor);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

static bool MaterialDoubleIconButton(const char* id, Icons::Type type1, Icons::Type type2, const ImVec2& size = ImVec2(0, 0), ImU32 iconColor = 0xFFFFFFFF) {
    ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::TonalBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AppTheme::TonalHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, AppTheme::TonalActive);
    ImGui::PushStyleColor(ImGuiCol_Text, AppTheme::OnSurface);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);

    bool clicked = Icons::DoubleIconButton(id, type1, type2, size, iconColor);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

// Material 3 Animated Toggle Switch
static bool MaterialToggle(const char* id, const char* label, bool* v) {
    ImGui::PushID(id);
    float dt = ImGui::GetIO().DeltaTime;

    float trackW = 44.0f;
    float trackH = 24.0f;
    float gap = 12.0f;
    ImVec2 textSz = (label && label[0]) ? ImGui::CalcTextSize(label) : ImVec2(0, 0);
    float totalW = trackW + (textSz.x > 0 ? gap + textSz.x : 0.0f);
    float totalH = std::max(trackH, textSz.y + 4.0f);

    ImVec2 pos = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##toggle_btn", ImVec2(totalW, totalH));
    if (clicked) *v = !(*v);

    bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiID animId = ImGui::GetID("##toggle_btn");
    float t = Animation::StateTracker::Instance().GetToggle(animId, *v, dt, 16.0f);
    float hf = Animation::StateTracker::Instance().GetHoverById(animId, hovered, dt, 14.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    float trackY = pos.y + (totalH - trackH) * 0.5f;
    ImVec2 tMin(pos.x, trackY);
    ImVec2 tMax(pos.x + trackW, trackY + trackH);

    ImVec4 trackCol = Animation::LerpColor(AppTheme::SurfaceContMax, AppTheme::PrimaryDark, t);
    if (hf > 0.01f) {
        trackCol = Animation::LerpColor(trackCol, AppTheme::PrimaryHover, hf * 0.25f);
    }
    dl->AddRectFilled(tMin, tMax, ImGui::GetColorU32(trackCol), trackH * 0.5f);

    ImVec4 borderCol = Animation::LerpColor(
        ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.55f),
        ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.75f),
        std::max(t, hf * 0.6f)
    );
    dl->AddRect(tMin, tMax, ImGui::GetColorU32(borderCol), trackH * 0.5f, 0, 1.2f);

    float thumbR = Animation::Lerp(7.2f, 9.0f, t) + hf * 0.8f;
    float thumbX = Animation::Lerp(pos.x + trackH * 0.5f, pos.x + trackW - trackH * 0.5f, t);
    float thumbY = trackY + trackH * 0.5f;

    if (t > 0.1f) {
        dl->AddCircleFilled(ImVec2(thumbX, thumbY + 1.0f), thumbR + 1.5f, IM_COL32(0, 0, 0, (int)(45 * t)), 20);
    }
    ImVec4 thumbCol = Animation::LerpColor(AppTheme::OnSurfaceVar, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), t);
    dl->AddCircleFilled(ImVec2(thumbX, thumbY), thumbR, ImGui::GetColorU32(thumbCol), 20);

    if (label && label[0]) {
        float textY = pos.y + (totalH - textSz.y) * 0.5f;
        ImVec4 lblCol = Animation::LerpColor(AppTheme::OnSurfaceVar, AppTheme::OnSurface, 0.70f + 0.30f * (*v ? 1.0f : hf));
        dl->AddText(ImVec2(pos.x + trackW + gap, textY), ImGui::GetColorU32(lblCol), label);
    }

    ImGui::PopID();
    return clicked;
}

// Section heading helper — consistent look for all views
static void SectionHeading(const char* text) {
    if (Fonts::Medium) ImGui::PushFont(Fonts::Medium);
    ImGui::TextColored(AppTheme::Primary, "%s", text);
    if (Fonts::Medium) ImGui::PopFont();
}

// Label helper — consistent muted label style
static void FieldLabel(const char* text) {
    ImGui::TextColored(ImVec4(0.65f, 0.68f, 0.74f, 1.0f), "%s", text);
    ImGui::Dummy(ImVec2(0, 3.0f));
}

void AppUI::ConsumePendingThemeReveal(ImVec2& outOrigin) {
    outOrigin = m_pendingRevealOrigin;
    m_pendingThemeReveal = false;
    AppTheme::SetTheme(m_pendingRevealTheme, true);
}

// ═══════════════════════════════════════════════════════════════════════════════
// RENDER (main frame)
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::Render() {
    ImGuiIO& io = ImGui::GetIO();
    float dt = io.DeltaTime;

    AppTheme::UpdateTransition(dt);
    m_listRevealTime += std::min(dt, 0.05f);
    m_viewTransition.Update(dt);
    UpdateScanJob(dt);
    UpdateHomeTransition(dt);

    bool useCustomTitleBar = m_projectManager.GetCustomTitleBar();
    float titleBarH = useCustomTitleBar ? 38.0f : 0.0f;
    float bodyH = std::max(100.0f, io.DisplaySize.y - titleBarH);

    // Fullscreen host window
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::Begin("MainWindow", nullptr, windowFlags);
    ImGui::PopStyleVar(3);

    float baseSidebarW = 76.0f;
    float maxSidebarW = 250.0f;
    
    // Calculate hover and expand factor
    static float s_currentSidebarW = baseSidebarW; 
    bool isHoveringSidebar = false;
    if (ImGui::IsMousePosValid(&io.MousePos)) {
        if (io.MousePos.x >= 0.0f && io.MousePos.x <= io.DisplaySize.x &&
            io.MousePos.y >= titleBarH && io.MousePos.y <= io.DisplaySize.y) {
            isHoveringSidebar = io.MousePos.x <= s_currentSidebarW + 10.0f; // 10px buffer
        }
    }
    float expandFactor = Animation::StateTracker::Instance().GetHover("sidebar_expand", isHoveringSidebar, dt, 14.0f);
    s_currentSidebarW = Animation::Lerp(baseSidebarW, maxSidebarW, expandFactor);
    
    m_currentSidebarWidth = s_currentSidebarW;
    m_sidebarExpandFactor = expandFactor;

    // ── Content Area ──
    // The content area remains fixed to baseSidebarW so it doesn't jump
    float contentW = io.DisplaySize.x - baseSidebarW;
    if (contentW < 100.0f) contentW = 100.0f;

    ImGui::SetCursorPos(ImVec2(baseSidebarW, titleBarH));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::Surface);
    ImGui::BeginChild("MainContentRegion", ImVec2(contentW, bodyH), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    // Detect section change → start stacked scroll
    if (m_activeView != m_lastView) {
        m_prevView = m_lastView;
        m_slideDir = ((int)m_activeView > (int)m_prevView) ? 1.0f : -1.0f;
        m_slideT = 0.0f;
        m_lastView = m_activeView;
    }
    if (m_slideT < 1.0f) {
        m_slideT += dt / 0.42f; // duration
        if (m_slideT > 1.0f) m_slideT = 1.0f;
    }
    // Ease-in-out cubic for a natural "scroll" feel
    float t = m_slideT;
    float eased = (t < 0.5f) ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;

    float viewH = bodyH;
    bool sliding = (m_slideT < 1.0f && m_prevView != m_activeView);

    if (sliding) {
        // Outgoing section scrolls away in the same direction
        float oldY = -m_slideDir * eased * viewH;
        ImGui::SetCursorPos(ImVec2(0, oldY));
        ImGui::PushID((int)m_prevView);
        ImGui::BeginChild("ViewSlot", ImVec2(contentW, viewH), false,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, 1.0f);
        ImGui::BeginDisabled();
        RenderViewContent(m_prevView);
        ImGui::EndDisabled();
        ImGui::PopStyleVar();
        ImGui::EndChild();
        ImGui::PopID();
    }

    // Incoming section
    float newY = sliding ? m_slideDir * (1.0f - eased) * viewH : 0.0f;
    ImGui::SetCursorPos(ImVec2(0, newY));
    ImGui::PushID((int)m_activeView);
    ImGui::BeginChild("ViewSlot", ImVec2(contentW, viewH), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    RenderViewContent(m_activeView);
    ImGui::EndChild();
    ImGui::PopID();

    // ── Scrim Overlay (30% darkening while the rail is expanded) ──
    // Must be a child created AFTER the view slots so it renders on top of them.
    if (expandFactor > 0.001f) {
        ImGui::SetCursorPos(ImVec2(0, 0));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
        ImGui::BeginChild("ScrimOverlay", ImVec2(contentW, viewH), false,
                          ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNav);
        ImVec2 sp = ImGui::GetWindowPos();
        ImGui::GetWindowDrawList()->AddRectFilled(
            sp, ImVec2(sp.x + contentW, sp.y + viewH),
            IM_COL32(0, 0, 0, (int)(expandFactor * 0.30f * 255.0f)));
        ImGui::EndChild();
        ImGui::PopStyleColor();
}



    ImGui::EndChild();
    ImGui::PopStyleColor();

    // ── Sidebar (drawn last → on top of content) ──
    ImGui::SetCursorPos(ImVec2(0, titleBarH));
    RenderSidebar(s_currentSidebarW, titleBarH, bodyH, expandFactor);

    // ── Custom Title Bar (if enabled) ──
    if (useCustomTitleBar) {
        ImGui::SetCursorPos(ImVec2(0, 0));
        RenderCustomTitleBar(titleBarH);
    }

    // ── Overlays (Modals & Toasts) ──
    RenderDeleteModal();
    RenderScanOverlay();
    RenderToasts();

    ImGui::End();
}

// ═══════════════════════════════════════════════════════════════════════════════
// ASYNC SCAN + HOME TRANSITIONS
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::StartScan(const std::string& path) {
    if (m_scanJob) return; // a scan is already running

    m_scanJob = std::make_unique<ScanJob>();
    m_scanJob->path = path;
    m_scanOverlayVisible = true;
    m_scanDisplayProgress = 0.0f;
    m_scanMerged = false;
    m_scanFinalCount = 0;
    m_scanFinalPath = path;
    m_scanLastTotal = -1;
    m_scanLastDone = 0;
    m_scanLastFinished = false;

    ScanJob* job = m_scanJob.get();
    job->worker = std::thread([job]() {
        job->ok = ProjectManager::ScanFolderWorker(job->path, job->results, &job->done, &job->total, job->error);
        job->finished.store(true);
    });
}

void AppUI::UpdateScanJob(float dt) {
    // Overlay fade
    float targetAlpha = m_scanOverlayVisible ? 1.0f : 0.0f;
    m_scanOverlayAlpha = Animation::SmoothDamp(m_scanOverlayAlpha, targetAlpha, 14.0f, dt);
    if (!m_scanOverlayVisible && m_scanOverlayAlpha < 0.01f) m_scanOverlayAlpha = 0.0f;

    if (!m_scanJob) return;
    ScanJob& job = *m_scanJob;

    // Real progress from the worker
    int total = job.total.load();
    int done = job.done.load();
    float real = (total > 0) ? (float)done / (float)total : 0.0f;
    if (job.finished.load()) real = 1.0f;

    // Smooth bar toward the real value (never backwards)
    float next = Animation::SmoothDamp(m_scanDisplayProgress, real, 9.0f, dt);
    if (next > m_scanDisplayProgress) m_scanDisplayProgress = next;
    if (real >= 1.0f && m_scanDisplayProgress > 0.995f) m_scanDisplayProgress = 1.0f;

    // Remember the last values so the overlay text doesn't change while it fades out
    m_scanLastTotal = total;
    m_scanLastDone  = done;
    m_scanLastFinished = job.finished.load();

    // Finish only once the bar visibly reached 100%
    if (job.finished.load() && !m_scanMerged && m_scanDisplayProgress >= 1.0f) {
        if (job.worker.joinable()) job.worker.join();
        m_scanMerged = true;
        m_scanOverlayVisible = false;   // overlay starts fading out now

        if (!job.ok) {
            ShowToast("Error al escanear: " + job.error, "error");
            m_scanJob.reset();
        } else {
            // Fade the current home content out first; the (heavy) merge runs while it's
            // invisible, then the project list fades in. Avoids the blink under the overlay.
            m_pendingMerge = true;
            m_homePhase = HomePhase::FadingOut;
            m_homeT = 0.0f;
            m_homeToX = -60.0f;         // forward navigation: old content leaves to the left
        }
    }
}

void AppUI::FinishPendingMerge() {
    m_pendingMerge = false;
    if (!m_scanJob) return;
    m_scanFinalCount = m_projectManager.MergeScannedProjects(m_scanJob->path, m_scanJob->results);
    if (m_scanFinalCount > 0)
        ShowToast("Se importaron " + std::to_string(m_scanFinalCount) + " proyecto(s) correctamente", "success");
    else
        ShowToast("No se encontraron proyectos con formato 00001_Nombre", "info");
    m_scanJob.reset();
}

void AppUI::BeginHomeReveal() {
    m_homePhase = HomePhase::FadingIn;
    m_homeT = 0.0f;
    m_homeFromX = 60.0f;   // new content enters from the right
    m_homeAlpha = 0.0f;
    m_homeOffsetY = m_homeFromX;
    m_homeResetScroll = true;
    m_listRevealTime = 0.0f;
}

void AppUI::UpdateHomeTransition(float dt) {
    // Time-based eased animation (no exponential tails => no "stuck" frames)
    const float kOutDur = 0.16f;
    const float kInDur  = 0.26f;
    if (dt > 0.05f) dt = 0.05f; // avoid jumps after a heavy frame (e.g. merging/clearing 200+ projects)

    if (m_homePhase == HomePhase::FadingOut) {
        m_homeT += dt / kOutDur;
        float t = std::clamp(m_homeT, 0.0f, 1.0f);
        float e = t * t * t;                         // ease-in cubic
        m_homeAlpha   = 1.0f - e;
        m_homeOffsetY = m_homeToX * e;
        if (t >= 1.0f) {
            bool forward = m_pendingMerge;
            if (m_pendingClearProjects) {
                m_projectManager.ClearProjects();
                m_pendingClearProjects = false;
                m_searchFilter[0] = '\0';
            }
            if (m_pendingMerge) FinishPendingMerge();

            BeginHomeReveal();
            m_homeFromX = forward ? 60.0f : -60.0f;  // forward: from right, back: from left
            m_homeOffsetY = m_homeFromX;
        }
    } else if (m_homePhase == HomePhase::FadingIn) {
        m_homeT += dt / kInDur;
        float t = std::clamp(m_homeT, 0.0f, 1.0f);
        float inv = 1.0f - t;
        float e = 1.0f - inv * inv * inv;            // ease-out cubic
        m_homeAlpha   = e;
        m_homeOffsetY = m_homeFromX * (1.0f - e);
        if (t >= 1.0f) {
            m_homeAlpha = 1.0f;
            m_homeOffsetY = 0.0f;
            m_homePhase = HomePhase::Idle;
        }
    }
}

void AppUI::RenderScanOverlay() {
    if (m_scanOverlayAlpha <= 0.0f) return;
    ImGuiIO& io = ImGui::GetIO();
    float a = m_scanOverlayAlpha;

    // Full-window blocking scrim
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::SetNextWindowFocus();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0.45f * a));
    ImGui::Begin("##ScanOverlay", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoScrollWithMouse);

    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Card (scales in slightly)
    float cardW = 440.0f, cardH = 168.0f;
    float scale = 0.94f + 0.06f * a;
    float w = cardW * scale, hgt = cardH * scale;
    ImVec2 c0((io.DisplaySize.x - w) * 0.5f, (io.DisplaySize.y - hgt) * 0.5f);
    ImVec2 c1(c0.x + w, c0.y + hgt);

    // Soft shadow
    for (int i = 1; i <= 6; ++i) {
        float s = (float)i * 3.0f;
        dl->AddRectFilled(ImVec2(c0.x - s, c0.y - s + 6.0f), ImVec2(c1.x + s, c1.y + s + 6.0f),
                          IM_COL32(0, 0, 0, (int)(14 * a)), 22.0f + s);
    }
    dl->AddRectFilled(c0, c1, ImGui::GetColorU32(ImVec4(AppTheme::SurfaceContHigh.x, AppTheme::SurfaceContHigh.y, AppTheme::SurfaceContHigh.z, a)), 22.0f);
    dl->AddRect(c0, c1, ImGui::GetColorU32(ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.35f * a)), 22.0f);

    float padX = 26.0f * scale;
    float y = c0.y + 24.0f * scale;

    // Icon + title
    Icons::Draw(Icons::Type::FolderSearch, dl, ImVec2(c0.x + padX, y + 2.0f), 22.0f,
                ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, a)), 2.0f);
    if (Fonts::Title) ImGui::PushFont(Fonts::Title);
    const char* title = m_scanLastFinished ? "Escaneo completado" : "Escaneando carpeta...";
    dl->AddText(ImVec2(c0.x + padX + 34.0f, y), ImGui::GetColorU32(ImVec4(AppTheme::OnSurface.x, AppTheme::OnSurface.y, AppTheme::OnSurface.z, a)), title);
    if (Fonts::Title) ImGui::PopFont();
    y += 38.0f * scale;

    // Path (ellipsized)
    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
    std::string p = m_scanFinalPath;
    float maxW = w - padX * 2.0f;
    if (ImGui::CalcTextSize(p.c_str()).x > maxW) {
        while (p.size() > 4 && ImGui::CalcTextSize(("..." + p).c_str()).x > maxW) p.erase(0, 1);
        p = "..." + p;
    }
    dl->AddText(ImVec2(c0.x + padX, y), ImGui::GetColorU32(ImVec4(AppTheme::OnSurfaceVar.x, AppTheme::OnSurfaceVar.y, AppTheme::OnSurfaceVar.z, a)), p.c_str());
    if (Fonts::Small) ImGui::PopFont();
    y += 30.0f * scale;

    // Progress bar track + fill
    float barH = 8.0f;
    ImVec2 b0(c0.x + padX, y), b1(c1.x - padX, y + barH);
    dl->AddRectFilled(b0, b1, ImGui::GetColorU32(ImVec4(AppTheme::SurfaceContMax.x, AppTheme::SurfaceContMax.y, AppTheme::SurfaceContMax.z, a)), barH * 0.5f);

    int total = m_scanLastTotal;
    int done  = m_scanLastDone;
    if (total < 0) {
        // Still enumerating: indeterminate shimmer
        float t = (float)ImGui::GetTime();
        float segW = (b1.x - b0.x) * 0.28f;
        float pos = fmodf(t * 1.2f, 1.0f) * ((b1.x - b0.x) + segW) - segW;
        float x0 = (b0.x + pos < b0.x) ? b0.x : b0.x + pos;
        float x1 = (b0.x + pos + segW > b1.x) ? b1.x : b0.x + pos + segW;
        if (x1 > x0)
            dl->AddRectFilled(ImVec2(x0, b0.y), ImVec2(x1, b1.y),
                              ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, a)), barH * 0.5f);
    } else {
        float fillX = b0.x + (b1.x - b0.x) * m_scanDisplayProgress;
        if (fillX > b0.x + 1.0f) {
            dl->AddRectFilled(b0, ImVec2(fillX, b1.y),
                              ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, a)), barH * 0.5f);
            // Glow head
            dl->AddCircleFilled(ImVec2(fillX - barH * 0.5f, b0.y + barH * 0.5f), barH * 0.9f,
                                ImGui::GetColorU32(ImVec4(0.70f, 0.85f, 1.0f, 0.25f * a)));
        }
    }
    y += barH + 14.0f * scale;

    // Counters
    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
    char left[96], right[32];
    if (total < 0) snprintf(left, sizeof(left), "Buscando carpetas de proyectos...");
    else           snprintf(left, sizeof(left), "%d de %d proyectos", done, total);
    snprintf(right, sizeof(right), "%d%%", (int)(m_scanDisplayProgress * 100.0f + 0.5f));
    dl->AddText(ImVec2(c0.x + padX, y), ImGui::GetColorU32(ImVec4(0.70f, 0.72f, 0.78f, a)), left);
    float rw = ImGui::CalcTextSize(right).x;
    dl->AddText(ImVec2(c1.x - padX - rw, y), ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, a)), right);
    if (Fonts::Small) ImGui::PopFont();

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

void AppUI::RenderViewContent(ActiveView view) {
    switch (view) {
        case ActiveView::Home:     RenderHomeView();     break;
        case ActiveView::Generate: RenderGenerateView(); break;
        case ActiveView::Editor:   RenderEditorView();   break;
        case ActiveView::Settings: RenderSettingsView(); break;
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// CUSTOM TITLE BAR
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderCustomTitleBar(float titleBarH) {
    ImGuiIO& io = ImGui::GetIO();
    float dt = io.DeltaTime;
    float winW = io.DisplaySize.x;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceContLow);

    ImGui::BeginChild("CustomTitleBar", ImVec2(winW, titleBarH), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();

    // Bottom subtle border
    dl->AddLine(ImVec2(wp.x, wp.y + titleBarH - 1.0f),
                ImVec2(wp.x + winW, wp.y + titleBarH - 1.0f),
                ImGui::GetColorU32(ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.35f)), 1.0f);

    // Left: App mini icon + title + version pill
    float iconBox = 22.0f;
    float iconX = wp.x + 14.0f;
    float iconY = wp.y + (titleBarH - iconBox) * 0.5f;
    dl->AddRectFilled(ImVec2(iconX, iconY), ImVec2(iconX + iconBox, iconY + iconBox),
                      ImGui::GetColorU32(AppTheme::PrimaryDark), 6.0f);
    Icons::Draw(Icons::Type::Folder, dl, ImVec2(iconX + 4.5f, iconY + 4.5f), 13.0f,
                ImGui::GetColorU32(AppTheme::OnPrimary), 1.8f);

    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
    float textH = ImGui::CalcTextSize("Archetype").y;
    dl->AddText(ImVec2(iconX + iconBox + 10.0f, wp.y + (titleBarH - textH) * 0.5f),
                ImGui::GetColorU32(AppTheme::OnSurface), "Archetype");
    float nameW = ImGui::CalcTextSize("Archetype").x;
    dl->AddText(ImVec2(iconX + iconBox + 10.0f + nameW + 8.0f, wp.y + (titleBarH - textH) * 0.5f),
                ImGui::GetColorU32(AppTheme::OnSurfaceVar), "v2.1");
    if (Fonts::Small) ImGui::PopFont();

    // Right: Minimize, Maximize/Restore, Close buttons (46px each = 138px total)
    const float btnW = 46.0f;
    const float btnH = titleBarH - 1.0f;
    float startX = winW - btnW * 3.0f;

    auto TitleBtn = [&](const char* id, float xOffset, int kind, bool isClose) -> bool {
        ImGui::SetCursorPos(ImVec2(xOffset, 0));
        ImVec2 bp = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton(id, ImVec2(btnW, btnH));
        bool hov = ImGui::IsItemHovered();
        float hf = Animation::StateTracker::Instance().GetHoverById(ImGui::GetID(id), hov, dt, 18.0f);

        if (hf > 0.01f) {
            ImVec4 bg = isClose
                ? ImVec4(0.88f, 0.14f, 0.20f, 0.92f * hf)
                : ImVec4(1.0f, 1.0f, 1.0f, 0.08f * hf);
            dl->AddRectFilled(bp, ImVec2(bp.x + btnW, bp.y + btnH), ImGui::GetColorU32(bg));
        }

        ImVec4 fg = isClose
            ? Animation::LerpColor(AppTheme::OnSurfaceVar, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), hf)
            : Animation::LerpColor(AppTheme::OnSurfaceVar, AppTheme::OnSurface, hf);
        ImU32 fgCol = ImGui::GetColorU32(fg);

        float cx = bp.x + btnW * 0.5f;
        float cy = bp.y + btnH * 0.5f;
        if (kind == 0) { // Minimize
            dl->AddLine(ImVec2(std::round(cx - 5.5f), std::round(cy)),
                        ImVec2(std::round(cx + 5.5f), std::round(cy)), fgCol, 1.3f);
        } else if (kind == 1) { // Maximize / Restore
            if (IsZoomed(m_hwnd)) {
                dl->AddRect(ImVec2(std::round(cx - 3.5f), std::round(cy - 5.0f)),
                            ImVec2(std::round(cx + 5.0f), std::round(cy + 3.5f)), fgCol, 0.0f, 0, 1.2f);
                dl->AddRectFilled(ImVec2(std::round(cx - 5.5f), std::round(cy - 3.0f)),
                                  ImVec2(std::round(cx + 3.0f), std::round(cy + 5.5f)),
                                  ImGui::GetColorU32(AppTheme::SurfaceContLow));
                dl->AddRect(ImVec2(std::round(cx - 5.5f), std::round(cy - 3.0f)),
                            ImVec2(std::round(cx + 3.0f), std::round(cy + 5.5f)), fgCol, 0.0f, 0, 1.2f);
            } else {
                dl->AddRect(ImVec2(std::round(cx - 5.0f), std::round(cy - 5.0f)),
                            ImVec2(std::round(cx + 5.0f), std::round(cy + 5.0f)), fgCol, 0.0f, 0, 1.2f);
            }
        } else { // Close
            Icons::Draw(Icons::Type::X, dl, ImVec2(cx - 6.0f, cy - 6.0f), 12.0f, fgCol, 1.7f);
        }
        return clicked;
    };

    if (TitleBtn("##TBMin", startX, 0, false)) {
        ShowWindow(m_hwnd, SW_MINIMIZE);
    }
    if (TitleBtn("##TBMax", startX + btnW, 1, false)) {
        ShowWindow(m_hwnd, IsZoomed(m_hwnd) ? SW_RESTORE : SW_MAXIMIZE);
    }
    if (TitleBtn("##TBClose", startX + btnW * 2.0f, 2, true)) {
        PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

// ═══════════════════════════════════════════════════════════════════════════════
// SIDEBAR
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderSidebar(float sidebarW, float bodyY, float bodyH, float expandFactor) {
    ImGuiIO& io = ImGui::GetIO();
    float dt = io.DeltaTime;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); // Custom layout inside
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f); // Keep square
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceContLow);

    ImGui::BeginChild("SidebarRegion", ImVec2(sidebarW, bodyH), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // ── App Header ──
    float paddingX = 20.0f; // Base left padding for icons
    float paddingY = 20.0f; 

    ImVec2 hp = ImGui::GetCursorScreenPos();
    hp.x += paddingX;
    hp.y += paddingY;

    // Icon container with subtle ambient accent glow
    drawList->AddRectFilled(ImVec2(hp.x - 3, hp.y - 3), ImVec2(hp.x + 39, hp.y + 39),
                            ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.14f)), 13.0f);
    drawList->AddRectFilled(hp, ImVec2(hp.x + 36, hp.y + 36),
                            ImColor(AppTheme::PrimaryDark), 10.0f);
    Icons::Draw(Icons::Type::Folder, drawList,
                ImVec2(hp.x + 8, hp.y + 8), 20.0f, ImGui::GetColorU32(AppTheme::OnPrimary), 2.0f);

    // App Title (fades in with expandFactor)
    float textAlpha = expandFactor;
    if (textAlpha > 0.01f) {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, textAlpha);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, -2.0f)); // Tighter spacing between title and subtitle
        
        ImGui::SetCursorScreenPos(ImVec2(hp.x + 48.0f, hp.y + 3.0f));
        ImGui::BeginGroup();
        if (Fonts::Title) ImGui::PushFont(Fonts::Title);
        ImGui::TextColored(AppTheme::OnSurface, "Archetype");
        if (Fonts::Title) ImGui::PopFont();

        if (Fonts::Small) ImGui::PushFont(Fonts::Small);
        ImGui::TextColored(AppTheme::OnSurfaceVar, "v2.1");
        if (Fonts::Small) ImGui::PopFont();
        ImGui::EndGroup();
        
        ImGui::PopStyleVar(2);
    }

    float winX = ImGui::GetWindowPos().x;
    ImGui::SetCursorScreenPos(ImVec2(winX + paddingX, hp.y + 48.0f));
    
    // Separator
    drawList->AddLine(
        ImVec2(winX + paddingX, hp.y + 48.0f),
        ImVec2(winX + sidebarW - paddingX, hp.y + 48.0f),
        ImColor(0.28f, 0.29f, 0.34f, 0.20f), 1.0f
    );
    
    ImGui::Dummy(ImVec2(0, 14.0f + 48.0f + paddingY)); // Move below separator

    // ── Navigation Buttons ──
    // Fixed geometry: icons never move. Only the pill width grows and the label fades in.
    auto NavButton = [this, &drawList, dt, sidebarW, textAlpha, winX](int index, const char* label, ActiveView view, Icons::Type iconType) {
        bool isActive = (m_activeView == view);
        ImVec2 p = ImGui::GetCursorScreenPos();

        const float btnMarginX = 12.0f;               // fixed left/right margin
        const float btnH = 42.0f;
        const float iconSz = 18.0f;
        const float iconX = winX + 29.0f;             // centered in collapsed rail (76px), aligned with header icon
        const float labelX = winX + 62.0f;

        p.x = winX + btnMarginX;
        float btnW = sidebarW - btnMarginX * 2.0f;

        bool isHovered = ImGui::IsMouseHoveringRect(p, ImVec2(p.x + btnW, p.y + btnH));
        float hoverFactor = Animation::StateTracker::Instance().GetSidebarHover(index, isHovered, dt);

        ImGui::SetCursorScreenPos(p);
        ImGui::PushID(index);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 21.0f);

        if (isActive) {
            ImVec4 actCol = AppTheme::PrimarySoft;
            ImGui::PushStyleColor(ImGuiCol_Button, actCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(actCol.x, actCol.y, actCol.z, std::min(1.0f, actCol.w + 0.15f)));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(actCol.x, actCol.y, actCol.z, std::min(1.0f, actCol.w + 0.25f)));
        } else {
            ImVec4 btnBg = Animation::LerpColor(ImVec4(1, 1, 1, 0.0f), ImVec4(1, 1, 1, 0.07f), hoverFactor);
            ImGui::PushStyleColor(ImGuiCol_Button, btnBg);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, btnBg);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.11f));
        }

        if (ImGui::Button("##nav_btn", ImVec2(btnW, btnH))) {
            if (view == ActiveView::Generate) {
                NavigateToGenerate();
            } else if (m_activeView != view) {
                m_activeView = view;
                m_viewTransition.Trigger();
                if (view == ActiveView::Home) m_listRevealTime = 0.0f;
            }
        }
        if (textAlpha < 0.5f) AppTooltip(label);

        // Active indicator (fixed X, glides vertically between items with soft glow)
        if (isActive) {
            float targetY = p.y + 9.0f;
            float currentY = Animation::StateTracker::Instance().GetSidebarIndicatorY(targetY, dt);
            drawList->AddRectFilled(ImVec2(winX + 1.0f, currentY - 2.0f), ImVec2(winX + 8.0f, currentY + 26.0f),
                                    ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.18f)), 4.0f);
            drawList->AddRectFilled(ImVec2(winX + 3.0f, currentY), ImVec2(winX + 6.0f, currentY + 24.0f),
                                    ImColor(AppTheme::Primary), 2.0f);
        }

        ImU32 iconCol = isActive
            ? ImColor(AppTheme::Primary)
            : ImColor(Animation::LerpColor(ImVec4(AppTheme::OnSurfaceVar.x, AppTheme::OnSurfaceVar.y, AppTheme::OnSurfaceVar.z, 0.85f),
                                           AppTheme::OnSurface, hoverFactor));
        Icons::Draw(iconType, drawList, ImVec2(iconX, p.y + (btnH - iconSz) * 0.5f), iconSz, iconCol, 2.0f);

        if (textAlpha > 0.01f) {
            if (Fonts::Regular) ImGui::PushFont(Fonts::Regular);
            float textH = ImGui::CalcTextSize(label).y;
            ImVec4 tc = isActive ? ImVec4(0.96f, 0.97f, 0.99f, 1.0f)
                                 : Animation::LerpColor(ImVec4(0.70f, 0.72f, 0.78f, 0.90f),
                                                        ImVec4(0.92f, 0.93f, 0.96f, 1.0f), hoverFactor);
            tc.w *= textAlpha;
            // Clip label to the pill so it is revealed as the rail widens
            drawList->PushClipRect(p, ImVec2(p.x + btnW - 8.0f, p.y + btnH), true);
            drawList->AddText(ImVec2(labelX, p.y + (btnH - textH) * 0.5f), ImGui::GetColorU32(tc), label);
            drawList->PopClipRect();
            if (Fonts::Regular) ImGui::PopFont();
        }

        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();
        ImGui::PopID();

        ImGui::SetCursorScreenPos(ImVec2(winX, p.y + btnH + 6.0f));
        ImGui::Dummy(ImVec2(0, 0));
    };

    NavButton(0, "Inicio",             ActiveView::Home,     Icons::Type::Home);
    NavButton(1, "Generar Proyecto",   ActiveView::Generate, Icons::Type::PlusCircle);
    NavButton(2, "Editor de Presets",  ActiveView::Editor,   Icons::Type::Edit);
    NavButton(3, "Ajustes",            ActiveView::Settings, Icons::Type::Settings);

    // Right-edge divider
    drawList->AddLine(ImVec2(winX + sidebarW - 1.0f, ImGui::GetWindowPos().y),
                      ImVec2(winX + sidebarW - 1.0f, ImGui::GetWindowPos().y + bodyH),
                      ImColor(0.25f, 0.26f, 0.30f, 0.45f), 1.0f);

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

// ═══════════════════════════════════════════════════════════════════════════════
// HOME VIEW
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderHomeView() {
    auto& projects = m_projectManager.GetProjects();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    float dt = ImGui::GetIO().DeltaTime;

    // Content area with generous padding
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.0f, 24.0f));
    // Keep the child at a fixed size and only translate it: changing its width while
    // sliding made the table/cards reflow every frame (visible jitter).
    ImVec2 homeAvail = ImGui::GetContentRegionAvail();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::round(m_homeOffsetY));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * m_homeAlpha);

    ImGuiWindowFlags mainFlags = ImGuiWindowFlags_AlwaysUseWindowPadding;
    if (!projects.empty()) {
        // Disable scrolling on the parent so the toolbar stays fixed at the top
        mainFlags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    }

    ImGui::BeginChild("HomeContentInner", homeAvail, false, mainFlags);

    // ── EMPTY STATE ──────────────────────────────────────────────────────────
    if (projects.empty()) {
        if (m_homeResetScroll) {
            ImGui::SetScrollY(0.0f);
            m_homeResetScroll = false;
        }

        float availW = ImGui::GetContentRegionAvail().x;
        float availH = ImGui::GetContentRegionAvail().y;
        float blockW = 460.0f;

        float vertOffset = (availH - 300.0f) * 0.33f;
        if (vertOffset > 20.0f) ImGui::Dummy(ImVec2(0, vertOffset));

        ImGui::SetCursorPosX((availW - blockW) * 0.5f);
        ImGui::BeginGroup();

        // Large icon container with subtle breathing glow
        ImVec2 cp = ImGui::GetCursorScreenPos();
        float boxSz = 80.0f;
        ImVec2 boxP = ImVec2(cp.x + (blockW - boxSz) * 0.5f, cp.y);
        float pulse = 0.5f + 0.5f * sinf((float)ImGui::GetTime() * 2.2f);
        for (int g = 1; g <= 3; ++g) {
            float s = (float)g * 6.0f + pulse * 3.0f;
            drawList->AddRectFilled(
                ImVec2(boxP.x - s, boxP.y - s),
                ImVec2(boxP.x + boxSz + s, boxP.y + boxSz + s),
                ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, (0.045f - g * 0.010f) * (0.7f + 0.3f * pulse))),
                22.0f + s
            );
        }
        drawList->AddRectFilled(boxP, ImVec2(boxP.x + boxSz, boxP.y + boxSz),
                                ImColor(AppTheme::SurfaceCont), 22.0f);
        drawList->AddRect(boxP, ImVec2(boxP.x + boxSz, boxP.y + boxSz),
                          ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.25f + 0.15f * pulse)), 22.0f);
        Icons::Draw(Icons::Type::FileText, drawList,
                    ImVec2(boxP.x + 20.0f, boxP.y + 20.0f), 40.0f,
                    ImColor(AppTheme::Primary), 2.2f);

        ImGui::Dummy(ImVec2(0, 96.0f));

        if (Fonts::Title) ImGui::PushFont(Fonts::Title);
        const char* emptyTitle = "No hay proyectos recientes";
        float tw1 = ImGui::CalcTextSize(emptyTitle).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (blockW - tw1) * 0.5f);
        ImGui::TextColored(AppTheme::OnSurface, "%s", emptyTitle);
        if (Fonts::Title) ImGui::PopFont();

        ImGui::Dummy(ImVec2(0, 8.0f));
        const char* emptyDesc = "Comienza generando un nuevo proyecto o escanea una carpeta existente.";
        float tw2 = ImGui::CalcTextSize(emptyDesc).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (blockW - tw2) * 0.5f);
        ImGui::TextColored(AppTheme::OnSurfaceVar, "%s", emptyDesc);

        ImGui::Dummy(ImVec2(0, 24.0f));

        float btnGroupW = 390.0f;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (blockW - btnGroupW) * 0.5f);

        if (MaterialTonalButton("##ScanBtnEmpty", Icons::Type::FolderSearch, "Escanear Carpeta",
                                ImVec2(185, 44), ImColor(AppTheme::Primary))) {
            std::string folderPath;
            if (UtilsWin32::SelectFolderDialog(m_hwnd, folderPath)) {
                StartScan(folderPath);
            }
        }
        ImGui::SameLine(0, 14.0f);

        if (MaterialPrimaryButton("##GenBtnEmpty", Icons::Type::Plus, "Generar Proyecto", ImVec2(190, 44))) {
            NavigateToGenerate();
        }

        ImGui::EndGroup();

        // Recent paths section
        const auto& recentPaths = m_projectManager.GetRecentPaths();
        if (!recentPaths.empty()) {
            ImGui::Dummy(ImVec2(0, 28.0f));
            ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.20f));
            ImGui::Separator();
            ImGui::PopStyleColor();
            ImGui::Dummy(ImVec2(0, 16.0f));

            if (Fonts::Small) ImGui::PushFont(Fonts::Small);
            ImGui::TextColored(ImVec4(0.50f, 0.53f, 0.60f, 0.80f), "CARPETAS RECIENTES");
            if (Fonts::Small) ImGui::PopFont();
            ImGui::Dummy(ImVec2(0, 10.0f));

            for (size_t i = 0; i < recentPaths.size(); ++i) {
                const auto& path = recentPaths[i];
                ImGui::PushID((int)i);

                if (MaterialTonalButton("##del_recent", Icons::Type::X, "", ImVec2(34, 34),
                                        ImColor(0.90f, 0.42f, 0.42f, 0.85f))) {
                    m_projectManager.RemoveRecentPath(path);
                    ImGui::PopID();
                    break;
                }
                ImGui::SameLine(0, 8.0f);

                if (MaterialTonalButton("##pick_recent", Icons::Type::Folder, path.c_str(),
                                        ImVec2(-1, 34), ImColor(AppTheme::Primary))) {
                    std::string pathCopy = path; // path ref may be invalidated by AddRecentPath later
                    StartScan(pathCopy);
                    ImGui::PopID();
                    break;
                }
                ImGui::PopID();
                ImGui::Dummy(ImVec2(0, 4.0f));
            }
        }

    } else {
        // ── TOOLBAR ──────────────────────────────────────────────────────────
        float availW = ImGui::GetContentRegionAvail().x;
        float btnH = 36.0f;

        // Compact icon-only buttons + responsive scan
        float backW = 36.0f;
        bool wideScan = (availW > 720.0f);
        float scanW = wideScan ? 100.0f : 36.0f;
        float sortW = 36.0f;
        float segW  = 34.0f;
        float newW  = 88.0f;
        float gap   = 6.0f;
        float gapSeg = 2.0f;
        float gapSec = 10.0f;

        float actionsW = backW + gap + scanW + gap + sortW + gap + segW * 2 + gapSeg + gapSec + newW;
        float searchW = availW - actionsW - 14.0f;
        if (searchW < 150.0f) searchW = 150.0f;

        // Search bar (Material pill)
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 18.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 8.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, AppTheme::SurfaceContLow);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, AppTheme::SurfaceContHigh);
        ImGui::SetNextItemWidth(searchW);
        ImGui::InputTextWithHint("##SearchFilter", "Buscar proyectos...", m_searchFilter, sizeof(m_searchFilter));
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);

        ImGui::SameLine(0, 14.0f);

        // Action buttons
        if (MaterialTonalButton("##BackToFolders", Icons::Type::ArrowLeft, "", ImVec2(backW, btnH))) {
            if (m_homePhase != HomePhase::FadingOut) {
                m_pendingClearProjects = true;
                m_homePhase = HomePhase::FadingOut;
                m_homeT = 0.0f;
                m_homeToX = 60.0f;   // back navigation: leaves to the right
            }
        }
        AppTooltip("Volver a carpetas recientes");
        ImGui::SameLine(0, gap);

        if (MaterialTonalButton("##ScanToolbar", Icons::Type::FolderSearch,
                                wideScan ? "Escanear" : "", ImVec2(scanW, btnH))) {
            std::string folderPath;
            if (UtilsWin32::SelectFolderDialog(m_hwnd, folderPath)) {
                StartScan(folderPath);
            }
        }
        AppTooltip("Escanear otra carpeta");
        ImGui::SameLine(0, gap);

        Icons::Type sortIcon = m_sortAscending ? Icons::Type::SortAsc : Icons::Type::SortDesc;
        if (MaterialTonalButton("##SortToolbar", sortIcon, "", ImVec2(sortW, btnH))) {
            m_sortAscending = !m_sortAscending;
        }
        AppTooltip(m_sortAscending ? "Ascendente (00001 primero)" : "Descendente (recientes primero)");
        ImGui::SameLine(0, gap);

        // View toggle (segmented control)
        auto SegmentBtn = [&](const char* id, Icons::Type icon, int mode, const char* tip) {
            bool active = (m_viewMode == mode);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::PrimarySoft);
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.80f));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            }
            ImU32 ic = active ? ImColor(AppTheme::Primary) : ImColor(AppTheme::OnSurfaceVar);
            if (MaterialTonalButton(id, icon, "", ImVec2(segW, btnH), ic)) {
                if (m_viewMode != mode) {
                    m_viewMode = mode;
                    m_projectManager.SetViewMode(mode);
                    m_listRevealTime = 0.0f;
                }
            }
            AppTooltip(tip);
            if (active) {
                ImGui::PopStyleVar();
                ImGui::PopStyleColor(2);
            }
        };

        SegmentBtn("##ViewGrid", Icons::Type::LayoutGrid, 0, "Vista cuadrícula");
        ImGui::SameLine(0, gapSeg);
        SegmentBtn("##ViewList", Icons::Type::List, 1, "Vista lista");
        ImGui::SameLine(0, gapSec);

        if (MaterialPrimaryButton("##NewToolbar", Icons::Type::Plus, "Nuevo", ImVec2(newW, btnH))) {
            NavigateToGenerate();
        }
        AppTooltip("Crear nuevo proyecto");

        // Separator below toolbar
        ImGui::Dummy(ImVec2(0, 12.0f));
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
        ImGui::Separator();
        ImGui::PopStyleColor();

        // ── Sort & Filter ──
        std::vector<Project> sortedProjects = projects;
        std::sort(sortedProjects.begin(), sortedProjects.end(), [this](const Project& a, const Project& b) {
            return m_sortAscending ? (a.id < b.id) : (a.id > b.id);
        });

        std::string filterStr = m_searchFilter;
        std::transform(filterStr.begin(), filterStr.end(), filterStr.begin(), ::tolower);
        if (!filterStr.empty()) {
            sortedProjects.erase(std::remove_if(sortedProjects.begin(), sortedProjects.end(), [&](const Project& p) {
                std::string nL = p.name, iL = p.id;
                std::transform(nL.begin(), nL.end(), nL.begin(), ::tolower);
                std::transform(iL.begin(), iL.end(), iL.begin(), ::tolower);
                return nL.find(filterStr) == std::string::npos && iL.find(filterStr) == std::string::npos;
            }), sortedProjects.end());
        }

        // Move the cursor back up to completely overlap the space after the separator
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);

        // ══════════════════════════════════════════════════════════════════════
        // PROJECTS LIST CONTAINER (Scrollable)
        // ══════════════════════════════════════════════════════════════════════
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::BeginChild("HomeProjectsList", ImVec2(0, 0), false, ImGuiWindowFlags_None);
        ImGui::PopStyleVar();

        if (m_homeResetScroll) {
            ImGui::SetScrollY(0.0f);
            m_homeResetScroll = false;
        }

        // Add the top margin INSIDE the child so it scrolls away
        ImGui::Dummy(ImVec2(0, 10.0f));

        // Project count
        if (Fonts::Small) ImGui::PushFont(Fonts::Small);
        ImGui::TextColored(ImVec4(0.50f, 0.53f, 0.60f, 0.85f), "%d proyecto%s encontrado%s",
                           (int)sortedProjects.size(),
                           sortedProjects.size() == 1 ? "" : "s",
                           sortedProjects.size() == 1 ? "" : "s");
        if (Fonts::Small) ImGui::PopFont();
        ImGui::Dummy(ImVec2(0, 10.0f));

        // ══════════════════════════════════════════════════════════════════════
        // GRID VIEW
        // ══════════════════════════════════════════════════════════════════════
        if (m_viewMode == 0) {
            float gridAvailW = ImGui::GetContentRegionAvail().x;
            float cardMinW = 300.0f;
            float cardGap = 16.0f;
            int cols = std::max(1, (int)((gridAvailW + cardGap) / (cardMinW + cardGap)));
            float cardW = (gridAvailW - (cols - 1) * cardGap) / (float)cols;
            float cardH = 200.0f;

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(cardGap, cardGap));

            if (ImGui::BeginTable("ProjectsGrid", cols, ImGuiTableFlags_None)) {
                for (size_t i = 0; i < sortedProjects.size(); ++i) {
                    ImGui::TableNextColumn();
                    const auto& p = sortedProjects[i];
                    ImGui::PushID((int)i);

                    float cw = ImGui::GetContentRegionAvail().x;

                    // Staggered entrance animation
                    float delay = std::min((int)i, 12) * 0.024f;
                    float enterT = Animation::EaseOutCubic(std::clamp((m_listRevealTime - delay) / 0.28f, 0.0f, 1.0f));
                    float enterY = (1.0f - enterT) * 16.0f;

                    // Hover animation
                    ImVec2 cardPos = ImGui::GetCursorScreenPos();
                    bool isHov = ImGui::IsMouseHoveringRect(cardPos, ImVec2(cardPos.x + cw, cardPos.y + cardH)) &&
                                 (ImGui::GetIO().MousePos.x > m_currentSidebarWidth);
                    float hf = Animation::StateTracker::Instance().GetHover("card_" + p.id, isHov, dt, 14.0f);

                    // Lift effect + entrance offset
                    float liftY = -4.0f * hf + enterY;
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + liftY);

                    if (hf > 0.02f && enterT > 0.2f) {
                        ImVec2 shadowPos = ImGui::GetCursorScreenPos();
                        AppTheme::DrawSoftShadow(ImGui::GetWindowDrawList(), shadowPos, ImVec2(cw, cardH), 16.0f, 10.0f * hf, 0.26f * hf * m_homeAlpha * enterT);
                    }

                    // Card colors
                    ImVec4 baseBg   = AppTheme::SurfaceCont;
                    ImVec4 hoverBg  = AppTheme::CardHoverBg;
                    ImVec4 curBg    = Animation::LerpColor(baseBg, hoverBg, hf);
                    ImVec4 baseBord = AppTheme::Outline;
                    ImVec4 hovBord  = AppTheme::CardHoverBorder;
                    ImVec4 curBord  = Animation::LerpColor(baseBord, hovBord, hf);

                    float cardAlpha = m_homeAlpha * enterT;
                    curBg.w *= cardAlpha;
                    curBord.w *= cardAlpha;

                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * enterT);
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, curBg);
                    ImGui::PushStyleColor(ImGuiCol_Border, curBord);
                    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f, 16.0f));

                    ImGui::BeginChild("CardChild", ImVec2(cw, cardH), true,
                                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

                    // Top accent line expanding from center on hover
                    if (hf > 0.01f) {
                        ImDrawList* cdl = ImGui::GetWindowDrawList();
                        ImVec2 wp = ImGui::GetWindowPos();
                        float barHalfW = ((cw - 48.0f) * 0.5f) * hf;
                        float cx = wp.x + cw * 0.5f;
                        cdl->AddRectFilled(
                            ImVec2(cx - barHalfW, wp.y + 1.0f),
                            ImVec2(cx + barHalfW, wp.y + 3.0f),
                            ImGui::GetColorU32(ImVec4(AppTheme::Primary.x, AppTheme::Primary.y, AppTheme::Primary.z, 0.85f * hf * cardAlpha)),
                            1.0f
                        );
                    }

                    // ── Top Row: Status Chip + ID + Trash ──
                    float innerW = cw - 36.0f; // accounting for padding

                    ImVec4 sTextCol = AppTheme::GetStatusTextColor(p.status);
                    ImVec4 sBgCol = AppTheme::GetStatusBgColor(p.status);

                    ImGui::PushStyleColor(ImGuiCol_Button, sBgCol);
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(sBgCol.x * 1.3f, sBgCol.y * 1.3f, sBgCol.z * 1.3f, 0.90f));
                    ImGui::PushStyleColor(ImGuiCol_Text, sTextCol);
                    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f);

                    Icons::Type sIcon = (p.status == ProjectStatus::Pending)   ? Icons::Type::Clock :
                                        (p.status == ProjectStatus::Completed) ? Icons::Type::CheckCircle :
                                        (p.status == ProjectStatus::Failed)    ? Icons::Type::XCircle : Icons::Type::FileText;

                    std::string badgeText = projectStatusLabel(p.status);
                    if (Icons::IconButton("##status_pill", sIcon, badgeText.c_str(),
                                          ImVec2(120, 28), ImGui::GetColorU32(sTextCol))) {
                        ImGui::OpenPopup("StatusPopup");
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor(3);

                    if (ImGui::BeginPopup("StatusPopup")) {
                        if (ImGui::MenuItem("Pendiente",  nullptr, p.status == ProjectStatus::Pending)) {
                            m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Pending);
                            ShowToast("Estado actualizado a Pendiente", "success");
                        }
                        if (ImGui::MenuItem("Completo",   nullptr, p.status == ProjectStatus::Completed)) {
                            m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Completed);
                            ShowToast("Estado actualizado a Completo", "success");
                        }
                        if (ImGui::MenuItem("Fallido",    nullptr, p.status == ProjectStatus::Failed)) {
                            m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Failed);
                            ShowToast("Estado actualizado a Fallido", "success");
                        }
                        if (ImGui::MenuItem("Documento",  nullptr, p.status == ProjectStatus::Document)) {
                            m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Document);
                            ShowToast("Estado actualizado a Documento", "success");
                        }
                        ImGui::EndPopup();
                    }

                    // ID Badge (tonal rounded pill)
                    ImGui::SameLine(0, 8.0f);
                    ImDrawList* cardDraw = ImGui::GetWindowDrawList();
                    ImVec2 idPos = ImGui::GetCursorScreenPos();
                    float idPillW = 56.0f;
                    float idPillH = 24.0f;
                    float idPillY = idPos.y + 2.0f;
                    cardDraw->AddRectFilled(
                        ImVec2(idPos.x, idPillY),
                        ImVec2(idPos.x + idPillW, idPillY + idPillH),
                        ImColor(0.160f, 0.165f, 0.192f, 0.85f), 12.0f
                    );
                    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                    ImVec2 idTs = ImGui::CalcTextSize(p.id.c_str());
                    cardDraw->AddText(
                        ImVec2(idPos.x + (idPillW - idTs.x) * 0.5f, idPillY + (idPillH - idTs.y) * 0.5f),
                        ImColor(0.62f, 0.65f, 0.72f, 0.90f), p.id.c_str()
                    );
                    if (Fonts::Small) ImGui::PopFont();
                    ImGui::Dummy(ImVec2(idPillW, idPillH));

                    // Link result button
                    float trashBtnW = 28.0f;
                    float linkBtnW = 28.0f;
                    float unlinkBtnW = p.resultFilePath.empty() ? 0.0f : 28.0f;
                    float gapLink = p.resultFilePath.empty() ? 0.0f : 4.0f;

                    if (!p.resultFilePath.empty()) {
                        ImGui::SameLine(innerW - trashBtnW - linkBtnW - unlinkBtnW - 4.0f - gapLink + 18.0f);
                        ImU32 unlinkCol = ImColor(0.85f, 0.40f, 0.40f, 0.20f + hf * 0.70f);
                        if (Icons::IconButton("##unlink_card", Icons::Type::XCircle, "", ImVec2(unlinkBtnW, 28), unlinkCol)) {
                            if (m_projectManager.UpdateProjectResultFilePath(p.path, "")) {
                                for (auto& realP : m_projectManager.GetProjects()) {
                                    if (realP.id == p.id) {
                                        realP.resultFilePath = "";
                                        break;
                                    }
                                }
                            }
                        }
                        AppTooltip("Quitar archivo vinculado");
                    }

                    ImGui::SameLine(innerW - trashBtnW - linkBtnW - 4.0f + 18.0f);
                    ImU32 linkCol = ImColor(0.55f, 0.60f, 0.68f, 0.20f + hf * 0.70f);
                    if (Icons::IconButton("##link_card", Icons::Type::PlusCircle, "", ImVec2(linkBtnW, 28), linkCol)) {
                        std::string filePath;
                        if (UtilsWin32::OpenFileDialog(m_hwnd, L"Todos los archivos", L"*.*", filePath, p.path)) {
                            if (m_projectManager.UpdateProjectResultFilePath(p.path, filePath)) {
                                for (auto& realP : m_projectManager.GetProjects()) {
                                    if (realP.id == p.id) {
                                        realP.resultFilePath = filePath;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    AppTooltip(p.resultFilePath.empty() ? "Vincular archivo resultado" : "Cambiar archivo vinculado");

                    // Trash button (right-aligned)
                    ImGui::SameLine(innerW - trashBtnW + 18.0f);
                    ImU32 trashCol = ImColor(0.90f, 0.42f, 0.42f, 0.20f + hf * 0.70f);
                    if (Icons::IconButton("##trash_card", Icons::Type::Trash, "", ImVec2(trashBtnW, 28), trashCol)) {
                        m_deleteTarget = p;
                        m_showDeleteModal = true;
                    }
                    AppTooltip("Eliminar proyecto");

                    // ── Project Name ──
                    ImGui::Dummy(ImVec2(0, 6.0f));
                    float maxTextW = cw - 40.0f;
                    if (Fonts::Medium) ImGui::PushFont(Fonts::Medium);
                    std::string dispName = p.name;
                    if (ImGui::CalcTextSize(dispName.c_str()).x > maxTextW) {
                        while (!dispName.empty() && ImGui::CalcTextSize((dispName + "...").c_str()).x > maxTextW)
                            dispName.pop_back();
                        dispName += "...";
                    }
                    ImGui::TextColored(AppTheme::OnSurface, "%s", dispName.c_str());
                    if (Fonts::Medium) ImGui::PopFont();
                    if (dispName != p.name) AppTooltip(p.name.c_str());

                    // ── Path ──
                    ImGui::Dummy(ImVec2(0, 2.0f));
                    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                    std::string dispPath = p.path;
                    if (ImGui::CalcTextSize(dispPath.c_str()).x > maxTextW) {
                        while (!dispPath.empty() && ImGui::CalcTextSize((dispPath + "...").c_str()).x > maxTextW)
                            dispPath.pop_back();
                        dispPath += "...";
                    }
                    ImGui::TextColored(ImVec4(0.48f, 0.51f, 0.58f, 0.80f), "%s", dispPath.c_str());
                    if (Fonts::Small) ImGui::PopFont();
                    if (dispPath != p.path) AppTooltip(p.path.c_str());

                    // ── Footer (separator + date + open button) ──
                    ImVec2 cardOrigin = ImGui::GetWindowPos();
                    float footerY = cardH - 16.0f - 30.0f;

                    cardDraw->AddLine(
                        ImVec2(cardOrigin.x + 18.0f, cardOrigin.y + footerY - 10.0f),
                        ImVec2(cardOrigin.x + cw - 18.0f, cardOrigin.y + footerY - 10.0f),
                        ImColor(0.25f, 0.26f, 0.30f, 0.28f), 1.0f
                    );

                    std::string dateStr = UtilsWin32::FormatEpochDate(p.createdAt);
                    ImGui::SetCursorPos(ImVec2(18.0f, footerY + 5.0f));
                    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                    ImGui::TextColored(ImVec4(0.50f, 0.53f, 0.60f, 0.80f), "%s", dateStr.c_str());
                    if (Fonts::Small) ImGui::PopFont();

                    float currentX = cw - 18.0f;
                    
                    if (!p.resultFilePath.empty()) {
                        float rBtnW = 125.0f;
                        currentX -= rBtnW;
                        ImGui::SetCursorPos(ImVec2(currentX, footerY));
                        if (MaterialPrimaryButton("##res_card", Icons::Type::File, "Resultado", ImVec2(rBtnW, 30))) {
                            std::string resolvedPath = ProjectManager::ResolveResultFilePath(p.path, p.resultFilePath);
                            ShellExecuteW(NULL, L"open", UtilsWin32::Utf8ToUtf16(resolvedPath).c_str(), NULL, NULL, SW_SHOWNORMAL);
                        }
                        AppTooltip("Abrir archivo vinculado");
                        currentX -= 6.0f; // gap
                    }
                    
                    float openBtnW = 130.0f;
                    currentX -= openBtnW;
                    ImGui::SetCursorPos(ImVec2(currentX, footerY));
                    if (MaterialTonalButton("##open_card", Icons::Type::FolderOpen, "Abrir carpeta",
                                            ImVec2(openBtnW, 30), ImColor(AppTheme::Primary))) {
                        UtilsWin32::OpenFolderInExplorer(p.path);
                    }
                    AppTooltip("Abrir en el Explorador");

                    ImGui::EndChild();
                    ImGui::PopStyleVar(3);
                    ImGui::PopStyleColor(2);
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::PopStyleVar();

        } else {
            // ══════════════════════════════════════════════════════════════════
            // LIST VIEW
            // ══════════════════════════════════════════════════════════════════
            bool showPath = m_projectManager.GetShowPathColumn();
            int numCols = showPath ? 5 : 4;

            ImGuiTableFlags tFlags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_BordersInnerH |
                                     ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable |
                                     ImGuiTableFlags_Hideable |
                                     ImGuiTableFlags_PadOuterX;

            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(14.0f, 10.0f));
            ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, AppTheme::SurfaceCont);
            ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.30f));
            ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.45f));
            ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0, 0, 0, 0));

            if (ImGui::BeginTable("ProjectsList", numCols, tFlags, ImVec2(0, 0))) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                ImGui::TableSetupColumn("Nombre", ImGuiTableColumnFlags_WidthStretch, 2.0f);
                if (showPath) ImGui::TableSetupColumn("Ruta", ImGuiTableColumnFlags_WidthStretch, 1.5f);
                ImGui::TableSetupColumn("Estado", ImGuiTableColumnFlags_WidthFixed, 140.0f);
                ImGui::TableSetupColumn("Acciones", ImGuiTableColumnFlags_WidthFixed, 340.0f);

                // Custom header
                ImGui::TableNextRow(ImGuiTableRowFlags_Headers, 34.0f);
                for (int c = 0; c < numCols; ++c) {
                    ImGui::TableSetColumnIndex(c);
                    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                    ImGui::TextColored(ImVec4(0.50f, 0.53f, 0.60f, 0.90f), "%s", ImGui::TableGetColumnName(c));
                    if (Fonts::Small) ImGui::PopFont();
                }

                ImRect tableOuter = ImGui::GetCurrentTable()->OuterRect;
                ImGuiIO& tio = ImGui::GetIO();

                for (size_t i = 0; i < sortedProjects.size(); ++i) {
                    const auto& p = sortedProjects[i];
                    float rowH = 46.0f;
                    ImGui::TableNextRow(ImGuiTableRowFlags_None, rowH);
                    ImGui::PushID((int)i);

                    // Animated row hover + staggered entrance
                    float delay = std::min((int)i, 15) * 0.018f;
                    float rowEnterT = Animation::EaseOutCubic(std::clamp((m_listRevealTime - delay) / 0.24f, 0.0f, 1.0f));

                    ImVec2 rowPos = ImGui::GetCursorScreenPos();
                    bool isRowHov = (tio.MousePos.y >= rowPos.y && tio.MousePos.y < rowPos.y + rowH &&
                                     tio.MousePos.x >= tableOuter.Min.x && tio.MousePos.x <= tableOuter.Max.x) &&
                                    (tio.MousePos.x > m_currentSidebarWidth);
                    float rhf = Animation::StateTracker::Instance().GetRowHover((int)i, isRowHov, dt);

                    ImVec4 baseRowBg = ((i % 2) == 0) ? AppTheme::RowBgEven : AppTheme::RowBgOdd;
                    ImVec4 hovRowBg  = AppTheme::RowBgHover;
                    ImVec4 curRowBg  = Animation::LerpColor(baseRowBg, hovRowBg, rhf);
                    curRowBg.w *= m_homeAlpha * rowEnterT;
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(curRowBg));

                    // ID Pill
                    ImGui::TableSetColumnIndex(0);
                    ImVec2 idCellP = ImGui::GetCursorScreenPos();
                    ImDrawList* rowDraw = ImGui::GetWindowDrawList();
                    float idBW = 56.0f, idBH = 24.0f;
                    float idBY = idCellP.y + (rowH - 20.0f - idBH) * 0.5f;
                    rowDraw->AddRectFilled(
                        ImVec2(idCellP.x, idBY), ImVec2(idCellP.x + idBW, idBY + idBH),
                        ImColor(0.160f, 0.165f, 0.192f, 0.85f), 12.0f
                    );
                    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                    ImVec2 idSz = ImGui::CalcTextSize(p.id.c_str());
                    rowDraw->AddText(
                        ImVec2(idCellP.x + (idBW - idSz.x) * 0.5f, idBY + (idBH - idSz.y) * 0.5f),
                        ImColor(0.62f, 0.65f, 0.72f, 0.90f), p.id.c_str()
                    );
                    if (Fonts::Small) ImGui::PopFont();
                    ImGui::Dummy(ImVec2(idBW, idBH));

                    // Name
                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding();
                    float aNW = ImGui::GetContentRegionAvail().x;
                    std::string nd = p.name;
                    if (ImGui::CalcTextSize(nd.c_str()).x > aNW && aNW > 30.0f) {
                        while (!nd.empty() && ImGui::CalcTextSize((nd + "...").c_str()).x > aNW)
                            nd.pop_back();
                        nd += "...";
                    }
                    if (Fonts::Regular) ImGui::PushFont(Fonts::Regular);
                    ImGui::TextColored(ImVec4(0.92f, 0.93f, 0.96f, 1.0f), "%s", nd.c_str());
                    if (Fonts::Regular) ImGui::PopFont();
                    if (nd != p.name) AppTooltip(p.name.c_str());

                    // Path (optional)
                    if (showPath) {
                        ImGui::TableNextColumn();
                        ImGui::AlignTextToFramePadding();
                        float aPW = ImGui::GetContentRegionAvail().x;
                        std::string pd = p.path;
                        if (ImGui::CalcTextSize(pd.c_str()).x > aPW && aPW > 30.0f) {
                            while (!pd.empty() && ImGui::CalcTextSize((pd + "...").c_str()).x > aPW)
                                pd.pop_back();
                            pd += "...";
                        }
                        if (Fonts::Small) ImGui::PushFont(Fonts::Small);
                        ImGui::TextColored(ImVec4(0.48f, 0.51f, 0.58f, 0.80f), "%s", pd.c_str());
                        if (Fonts::Small) ImGui::PopFont();
                        if (pd != p.path) AppTooltip(p.path.c_str());
                    }

                    // Status chip
                    ImGui::TableNextColumn();
                    ImVec4 stCol = AppTheme::GetStatusTextColor(p.status);
                    ImVec4 stBg  = AppTheme::GetStatusBgColor(p.status);
                    ImGui::PushStyleColor(ImGuiCol_Button, stBg);
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(stBg.x * 1.25f, stBg.y * 1.25f, stBg.z * 1.25f, 0.90f));
                    ImGui::PushStyleColor(ImGuiCol_Text, stCol);
                    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f);

                    Icons::Type lsIcon = (p.status == ProjectStatus::Pending)   ? Icons::Type::Clock :
                                         (p.status == ProjectStatus::Completed) ? Icons::Type::CheckCircle :
                                         (p.status == ProjectStatus::Failed)    ? Icons::Type::XCircle : Icons::Type::FileText;

                    std::string lsBadge = projectStatusLabel(p.status);
                    if (Icons::IconButton("##list_status", lsIcon, lsBadge.c_str(),
                                          ImVec2(120, 28), ImGui::GetColorU32(stCol))) {
                        ImGui::OpenPopup("ListStatusPopup");
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor(3);

                    if (ImGui::BeginPopup("ListStatusPopup")) {
                        if (ImGui::MenuItem("Pendiente",  nullptr, p.status == ProjectStatus::Pending))
                            { m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Pending); ShowToast("Estado: Pendiente", "success"); }
                        if (ImGui::MenuItem("Completo",   nullptr, p.status == ProjectStatus::Completed))
                            { m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Completed); ShowToast("Estado: Completo", "success"); }
                        if (ImGui::MenuItem("Fallido",    nullptr, p.status == ProjectStatus::Failed))
                            { m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Failed); ShowToast("Estado: Fallido", "success"); }
                        if (ImGui::MenuItem("Documento",  nullptr, p.status == ProjectStatus::Document))
                            { m_projectManager.UpdateProjectStatus(p.path, ProjectStatus::Document); ShowToast("Estado: Documento", "success"); }
                        ImGui::EndPopup();
                    }

                    // Actions
                    ImGui::TableNextColumn();
                    
                    if (!p.resultFilePath.empty()) {
                        ImU32 unlinkColL = ImColor(0.85f, 0.40f, 0.40f, 0.20f + rhf * 0.70f);
                        if (Icons::IconButton("##list_unlink", Icons::Type::XCircle, "", ImVec2(28, 28), unlinkColL)) {
                            if (m_projectManager.UpdateProjectResultFilePath(p.path, "")) {
                                for (auto& realP : m_projectManager.GetProjects()) {
                                    if (realP.id == p.id) {
                                        realP.resultFilePath = "";
                                        break;
                                    }
                                }
                            }
                        }
                        AppTooltip("Quitar archivo vinculado");
                        ImGui::SameLine(0, 8.0f);
                    }

                    // Link button
                    ImU32 linkColL = ImColor(0.55f, 0.60f, 0.68f, 0.20f + rhf * 0.70f);
                    if (Icons::IconButton("##list_link", Icons::Type::PlusCircle, "", ImVec2(28, 28), linkColL)) {
                        std::string filePath;
                        if (UtilsWin32::OpenFileDialog(m_hwnd, L"Todos los archivos", L"*.*", filePath, p.path)) {
                            if (m_projectManager.UpdateProjectResultFilePath(p.path, filePath)) {
                                for (auto& realP : m_projectManager.GetProjects()) {
                                    if (realP.id == p.id) {
                                        realP.resultFilePath = filePath;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    AppTooltip(p.resultFilePath.empty() ? "Vincular archivo resultado" : "Cambiar archivo vinculado");
                    ImGui::SameLine(0, 8.0f);

                    if (!p.resultFilePath.empty()) {
                        if (MaterialPrimaryButton("##list_res", Icons::Type::File, "Resultado", ImVec2(98, 28))) {
                            std::string resolvedPath = ProjectManager::ResolveResultFilePath(p.path, p.resultFilePath);
                            ShellExecuteW(NULL, L"open", UtilsWin32::Utf8ToUtf16(resolvedPath).c_str(), NULL, NULL, SW_SHOWNORMAL);
                        }
                        AppTooltip("Abrir archivo vinculado");
                        ImGui::SameLine(0, 8.0f);
                    }

                    if (MaterialTonalButton("##list_open", Icons::Type::FolderOpen, "Abrir",
                                            ImVec2(68, 28), ImColor(AppTheme::Primary))) {
                        UtilsWin32::OpenFolderInExplorer(p.path);
                    }
                    AppTooltip("Abrir carpeta en Explorador");
                    ImGui::SameLine(0, 8.0f);
                    
                    if (MaterialTonalButton("##list_del", Icons::Type::Trash, "Eliminar",
                                            ImVec2(78, 28), ImColor(0.90f, 0.42f, 0.42f, 0.95f))) {
                        m_deleteTarget = p;
                        m_showDeleteModal = true;
                    }
                    AppTooltip("Eliminar proyecto");

                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar();
        }

        ImGui::EndChild(); // End HomeProjectsList
    }

    ImGui::EndChild(); // End HomeContentInner
    ImGui::PopStyleVar();
    ImGui::PopStyleVar(); // home alpha
}

// ═══════════════════════════════════════════════════════════════════════════════
// GENERATE VIEW
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderGenerateView() {
    auto& presets = m_projectManager.GetPresets();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 24));
    ImGui::BeginChild("GenViewContainer", ImVec2(0, 0), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_AlwaysUseWindowPadding);

    // Header row
    if (MaterialTonalButton("##BackGen", Icons::Type::ArrowLeft, "Volver", ImVec2(95, 36))) {
        m_activeView = ActiveView::Home;
        m_viewTransition.Trigger();
    }
    ImGui::SameLine(0, 14.0f);
    ImGui::AlignTextToFramePadding();
    if (Fonts::Title) ImGui::PushFont(Fonts::Title);
    ImGui::TextColored(AppTheme::OnSurface, "Generar Nuevo Proyecto");
    if (Fonts::Title) ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 12.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 16.0f));

    if (presets.empty()) {
        ImGui::TextColored(ImVec4(0.99f, 0.88f, 0.28f, 1.0f), "No existen presets configurados.");
        ImGui::Dummy(ImVec2(0, 4.0f));
        ImGui::TextColored(AppTheme::OnSurfaceVar, "Crea al menos un preset en el Editor de Presets.");
        ImGui::Dummy(ImVec2(0, 14.0f));
        if (MaterialPrimaryButton("##GoToEditor", Icons::Type::Edit, "Ir al Editor de Presets", ImVec2(210, 40))) {
            m_activeView = ActiveView::Editor;
            m_viewTransition.Trigger();
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        return;
    }

    // Two-column layout
    float availW = ImGui::GetContentRegionAvail().x;
    float gap = 20.0f;
    float colW = (availW - gap) * 0.5f;

    // ── Left: Configuration ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("GenConfigChild", ImVec2(colW, 0), true, ImGuiWindowFlags_None);

    SectionHeading("CONFIGURACIÓN");
    ImGui::Dummy(ImVec2(0, 12.0f));

    FieldLabel("Seleccionar Preset");
    std::string curPreset = (m_genSelectedPresetIndex >= 0 && m_genSelectedPresetIndex < (int)presets.size())
        ? presets[m_genSelectedPresetIndex].name : "";
    ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##PresetCombo", curPreset.c_str())) {
        for (int i = 0; i < (int)presets.size(); ++i) {
            bool sel = (m_genSelectedPresetIndex == i);
            if (ImGui::Selectable(presets[i].name.c_str(), sel)) {
                m_genSelectedPresetIndex = i;
                m_projectManager.SetLastPresetId(presets[i].id);
            }
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::Dummy(ImVec2(0, 14.0f));

    FieldLabel("Nombre del Proyecto");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##GenProjectName", "Ej: Mi Nueva App", m_genName, sizeof(m_genName));

    ImGui::Dummy(ImVec2(0, 14.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 14.0f));

    MaterialToggle("##GenFmtTitle", "Formatear título automáticamente", &m_genFormatTitle);
    ImGui::Dummy(ImVec2(0, 8.0f));

    if (!m_genFormatTitle) ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    if (!m_genFormatTitle) ImGui::BeginDisabled();
    
    FieldLabel("Estilo de Texto");
    const char* namingStyles[] = {
        "lowercase (todo minusculas)", "UPPERCASE (TODO MAYUSCULAS)",
        "CamelCase (SinEspacios)", "Title Case (Con Espacios)"
    };
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##NamingStyleCombo", &m_genNamingStyle, namingStyles, IM_ARRAYSIZE(namingStyles));

    ImGui::Dummy(ImVec2(0, 8.0f));
    bool isCamel = (m_genNamingStyle == (int)NamingStyle::CamelCase);
    if (isCamel) ImGui::BeginDisabled();
    MaterialToggle("##GenUseUnderscores", "Reemplazar espacios con guiones bajos (_)", &m_genUseUnderscores);
    if (isCamel) ImGui::EndDisabled();

    if (!m_genFormatTitle) ImGui::EndDisabled();
    if (!m_genFormatTitle) ImGui::PopStyleVar();

    // Live preview banner
    NamingStyle activeStyle = m_genFormatTitle ? (NamingStyle)m_genNamingStyle : NamingStyle::None;
    std::string formattedName = ProjectManager::FormatProjectName(m_genName, activeStyle, m_genUseUnderscores);
    if (!formattedName.empty()) {
        ImGui::Dummy(ImVec2(0, 10.0f));
        std::string previewFull = std::string(m_genId) + "_" + formattedName;
        ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::PrimarySoft);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
        ImGui::BeginChild("PreviewBanner", ImVec2(-1, 58), true,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        if (Fonts::Small) ImGui::PushFont(Fonts::Small);
        ImGui::TextColored(AppTheme::OnSurfaceVar, "Vista previa:");
        if (Fonts::Small) ImGui::PopFont();
        if (Fonts::Medium) ImGui::PushFont(Fonts::Medium);
        ImGui::TextColored(AppTheme::Primary, "%s", previewFull.c_str());
        if (Fonts::Medium) ImGui::PopFont();
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
}



    ImGui::Dummy(ImVec2(0, 14.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 14.0f));

    FieldLabel("ID del Proyecto");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputText("##GenIdInput", m_genId, sizeof(m_genId));

    ImGui::Dummy(ImVec2(0, 14.0f));

    FieldLabel("Ruta de Destino");
    float browseW = 115.0f;
    ImGui::SetNextItemWidth(-(browseW + 8.0f));
    ImGui::InputText("##GenTargetPath", m_genTargetPath, sizeof(m_genTargetPath));
    ImGui::SameLine(0, 8.0f);
    if (MaterialTonalButton("##BrowseTarget", Icons::Type::FolderSearch, "Examinar",
                            ImVec2(browseW, 36), ImColor(AppTheme::Primary))) {
        std::string sel;
        if (UtilsWin32::SelectFolderDialog(m_hwnd, sel))
            strncpy_s(m_genTargetPath, sel.c_str(), sizeof(m_genTargetPath) - 1);
    }

    ImGui::Dummy(ImVec2(0, 18.0f));

    bool canGen = (!formattedName.empty() && strlen(m_genId) > 0 &&
                   m_genSelectedPresetIndex >= 0 && m_genSelectedPresetIndex < (int)presets.size());
    if (!canGen) ImGui::BeginDisabled();
    if (MaterialPrimaryButton("##GenAction", Icons::Type::Save, "Generar Estructura", ImVec2(-1, 44))) {
        std::string err;
        Project created;
        bool ok = m_projectManager.GenerateProject(
            m_genTargetPath, m_genId, m_genName, activeStyle,
            m_genUseUnderscores, presets[m_genSelectedPresetIndex].id, created, err
        );
        if (ok) {
            ShowToast("Proyecto " + created.id + "_" + created.name + " creado exitosamente", "success");
            m_genName[0] = '\0';
            m_activeView = ActiveView::Home;
            m_viewTransition.Trigger();
        } else {
            ShowToast("Error: " + err, "error");
        }
    }
    if (!canGen) ImGui::EndDisabled();

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::SameLine(0, gap);

    // ── Right: Live Preview ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("GenPreviewChild", ImVec2(colW, 0), true, ImGuiWindowFlags_None);

    SectionHeading("VISTA PREVIA DE ESTRUCTURA");
    ImGui::Dummy(ImVec2(0, 12.0f));

    if (!formattedName.empty() && m_genSelectedPresetIndex >= 0 && m_genSelectedPresetIndex < (int)presets.size()) {
        auto previewTree = m_projectManager.BuildPreviewStructure(presets[m_genSelectedPresetIndex].id, m_genId, formattedName);
        for (const auto& node : previewTree) RenderPreviewTree(node);
    } else {
        ImGui::TextColored(AppTheme::OnSurfaceVar, "Ingresa un nombre para ver la estructura.");
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

// ═══════════════════════════════════════════════════════════════════════════════
// PREVIEW TREE
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderPreviewTree(const FolderNode& node) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    if (node.type == NodeType::Folder) {
        std::string label = "   " + node.name;
        ImVec2 p = ImGui::GetCursorScreenPos();
        Icons::Draw(Icons::Type::Folder, drawList, ImVec2(p.x + 20.0f, p.y + 4.0f), 14.0f,
                    ImColor(AppTheme::Primary), 1.8f);
        if (ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow)) {
            for (const auto& child : node.children) RenderPreviewTree(child);
            ImGui::TreePop();
        }
    } else {
        ImVec2 p = ImGui::GetCursorScreenPos();
        Icons::Draw(Icons::Type::File, drawList, ImVec2(p.x + 22.0f, p.y + 4.0f), 14.0f,
                    ImColor(0.62f, 0.65f, 0.72f, 0.75f), 1.8f);
        std::string label = "     " + node.name;
        ImGui::TextColored(ImVec4(0.82f, 0.85f, 0.92f, 0.85f), "%s", label.c_str());
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// FOLDER TREE (Editable)
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderFolderTree(FolderNode& node, bool readOnly, bool isRoot) {
    ImGui::PushID(node.id.c_str());
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    bool isFolder = (node.type == NodeType::Folder);

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
    if (isFolder) flags |= ImGuiTreeNodeFlags_DefaultOpen;
    if (!isFolder || node.children.empty()) flags |= ImGuiTreeNodeFlags_Leaf;

    if (!readOnly && m_renamingNodeId == node.id) {
        ImGui::SetNextItemWidth(180.0f);
        if (ImGui::InputText("##InlineRename", m_renamingNodeBuffer, sizeof(m_renamingNodeBuffer),
                             ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (strlen(m_renamingNodeBuffer) > 0) node.name = m_renamingNodeBuffer;
            m_renamingNodeId = "";
        }
        ImGui::SameLine(0, 6.0f);
        if (MaterialTonalButton("##ok_rename", Icons::Type::Check, "", ImVec2(28, 26),
                                ImColor(0.43f, 0.87f, 0.50f, 1.0f))) {
            if (strlen(m_renamingNodeBuffer) > 0) node.name = m_renamingNodeBuffer;
            m_renamingNodeId = "";
        }
        ImGui::SameLine(0, 4.0f);
        if (MaterialTonalButton("##cancel_rename", Icons::Type::X, "", ImVec2(28, 26),
                                ImColor(0.90f, 0.42f, 0.42f, 0.95f))) {
            m_renamingNodeId = "";
        }
    } else {
        ImVec2 p = ImGui::GetCursorScreenPos();
        Icons::Type iconType = isFolder ? Icons::Type::Folder : Icons::Type::File;
        ImU32 iconColor = isFolder ? ImColor(AppTheme::Primary) : ImColor(0.62f, 0.65f, 0.72f, 0.75f);
        Icons::Draw(iconType, drawList, ImVec2(p.x + 20.0f, p.y + 4.0f), 14.0f, iconColor, 1.8f);

        std::string treeLabel = "   " + node.name;
        bool open = ImGui::TreeNodeEx(node.id.c_str(), flags, "%s", treeLabel.c_str());

        if (!readOnly) {
            ImGui::SameLine(0, 10.0f);
            if (isFolder) {
                if (MaterialDoubleIconButton("##add_subfolder", Icons::Type::Plus, Icons::Type::Folder,
                                        ImVec2(0, 26), ImColor(AppTheme::Primary))) {
                    FolderNode sub;
                    sub.id = UtilsWin32::GenerateUuid();
                    sub.name = "Nueva Carpeta";
                    sub.type = NodeType::Folder;
                    node.children.push_back(sub);
                    m_renamingNodeId = sub.id;
                    strncpy_s(m_renamingNodeBuffer, sub.name.c_str(), sizeof(m_renamingNodeBuffer) - 1);
                }
                ImGui::SameLine(0, 6.0f);
                if (MaterialDoubleIconButton("##add_subfile", Icons::Type::Plus, Icons::Type::FileText,
                                        ImVec2(0, 26), ImColor(AppTheme::Primary))) {
                    FolderNode sub;
                    sub.id = UtilsWin32::GenerateUuid();
                    sub.name = "Nuevo Archivo.txt";
                    sub.type = NodeType::File;
                    node.children.push_back(sub);
                    m_renamingNodeId = sub.id;
                    strncpy_s(m_renamingNodeBuffer, sub.name.c_str(), sizeof(m_renamingNodeBuffer) - 1);
                }
                ImGui::SameLine(0, 6.0f);
            }

            if (MaterialTonalButton("##rename_node", Icons::Type::Edit, "", ImVec2(28, 26),
                                    ImColor(0.99f, 0.88f, 0.28f, 1.0f))) {
                m_renamingNodeId = node.id;
                strncpy_s(m_renamingNodeBuffer, node.name.c_str(), sizeof(m_renamingNodeBuffer) - 1);
            }

            if (!isRoot) {
                ImGui::SameLine(0, 6.0f);
                if (MaterialTonalButton("##delete_node", Icons::Type::Trash, "", ImVec2(28, 26),
                                        ImColor(0.90f, 0.42f, 0.42f, 0.95f))) {
                    node.name = "__DELETE_ME__";
                }
            }
        }

        if (open) {
            if (isFolder) {
                for (size_t i = 0; i < node.children.size();) {
                    RenderFolderTree(node.children[i], readOnly, false);
                    if (node.children[i].name == "__DELETE_ME__") {
                        node.children.erase(node.children.begin() + i);
                    } else {
                        ++i;
                    }
                }
            }
            ImGui::TreePop();
        }
    }

    ImGui::PopID();
}

// ═══════════════════════════════════════════════════════════════════════════════
// EDITOR VIEW
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderEditorView() {
    auto& presets = m_projectManager.GetPresets();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 24));
    ImGui::BeginChild("EditorContainer", ImVec2(0, 0), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_AlwaysUseWindowPadding);

    float availW = ImGui::GetContentRegionAvail().x;
    float leftW  = 270.0f;
    float gap    = 18.0f;
    float rightW = availW - leftW - gap;

    // ── Left Panel: Preset List ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f, 18.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("EditorLeftPanel", ImVec2(leftW, 0), true, ImGuiWindowFlags_None);

    if (Fonts::Title) ImGui::PushFont(Fonts::Title);
    ImGui::TextColored(AppTheme::OnSurface, "Presets");
    if (Fonts::Title) ImGui::PopFont();

    ImGui::SameLine(leftW - 18.0f - 36.0f);
    if (MaterialPrimaryButton("##CreatePresetHeader", Icons::Type::Plus, "", ImVec2(36, 32))) {
        Preset newPreset;
        newPreset.id = UtilsWin32::GenerateUuid();
        newPreset.name = "Nuevo Preset";
        FolderNode rootFolder;
        rootFolder.id = UtilsWin32::GenerateUuid();
        rootFolder.name = "root";
        rootFolder.type = NodeType::Folder;
        newPreset.structure.push_back(rootFolder);
        m_projectManager.AddPreset(newPreset);
        m_editorSelectedPresetIndex = (int)m_projectManager.GetPresets().size() - 1;
        ShowToast("Preset creado", "success");
    }

    ImGui::Dummy(ImVec2(0, 10.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 10.0f));

    for (int i = 0; i < (int)presets.size(); ++i) {
        ImGui::PushID(i);
        bool isSel = (m_editorSelectedPresetIndex == i);

        if (isSel) {
            ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::PrimarySoft);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, AppTheme::TonalBg);
        }

        float delW = 34.0f;
        float delGap = 6.0f;
        if (MaterialTonalButton("##pick_preset", Icons::Type::Folder, presets[i].name.c_str(),
                                ImVec2(-(delW + delGap), 36),
                                isSel ? ImColor(AppTheme::Primary) : ImColor(0.62f, 0.65f, 0.72f, 0.85f))) {
            m_editorSelectedPresetIndex = i;
            m_editorIsEditing = false;
        }

        ImGui::PopStyleColor();
        ImGui::SameLine(0, delGap);

        if (MaterialTonalButton("##del_preset", Icons::Type::Trash, "", ImVec2(delW, 36),
                                ImColor(0.90f, 0.42f, 0.42f, 0.75f))) {
            std::string id = presets[i].id;
            m_projectManager.RemovePreset(id);
            if (m_editorSelectedPresetIndex >= (int)m_projectManager.GetPresets().size())
                m_editorSelectedPresetIndex = (int)m_projectManager.GetPresets().size() - 1;
            ImGui::PopID();
            break;
        }

        ImGui::PopID();
        ImGui::Dummy(ImVec2(0, 4.0f));
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::SameLine(0, gap);

    // ── Right Panel: Structure Editor ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 20.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("EditorRightPanel", ImVec2(rightW, 0), true,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    if (m_editorSelectedPresetIndex >= 0 && m_editorSelectedPresetIndex < (int)presets.size()) {
        Preset& ap = presets[m_editorSelectedPresetIndex];

        FieldLabel("Nombre del Preset:");
        float saveW = 155.0f;
        ImGui::SetNextItemWidth(-(saveW + 10.0f));
        char pnBuf[128];
        strncpy_s(pnBuf, ap.name.c_str(), sizeof(pnBuf) - 1);
        if (ImGui::InputText("##PresetNameEdit", pnBuf, sizeof(pnBuf))) ap.name = pnBuf;

        ImGui::SameLine(0, 10.0f);
        if (MaterialPrimaryButton("##SavePresetBtn", Icons::Type::Save, "Guardar Cambios", ImVec2(saveW, 36))) {
            m_projectManager.SavePresets();
            ShowToast("Preset guardado correctamente", "success");
        }

        ImGui::Dummy(ImVec2(0, 12.0f));
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.18f));
        ImGui::Separator();
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, 12.0f));

        SectionHeading("ESTRUCTURA DE CARPETAS");
        ImGui::Dummy(ImVec2(0, 10.0f));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 14.0f));
        ImGui::BeginChild("TreeEditorRegion", ImVec2(0, -52), true);

        for (size_t i = 0; i < ap.structure.size();) {
            RenderFolderTree(ap.structure[i], false, true);
            if (ap.structure[i].name == "__DELETE_ME__") {
                ap.structure.erase(ap.structure.begin() + i);
            } else {
                ++i;
            }
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
    } else {
        ImGui::TextColored(AppTheme::OnSurfaceVar, "Selecciona un preset para ver y editar su estructura.");
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

// ═══════════════════════════════════════════════════════════════════════════════
// SETTINGS VIEW
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderSettingsView() {
    float dt = ImGui::GetIO().DeltaTime;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 24));
    ImGui::BeginChild("SettingsContainer", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysUseWindowPadding);

    if (Fonts::Large) ImGui::PushFont(Fonts::Large);
    ImGui::TextColored(AppTheme::OnSurface, "Ajustes");
    if (Fonts::Large) ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 10.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.22f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 16.0f));

    // ── Card 1: Color Themes ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 18.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("SettingsCardThemes", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImVec2 hdrP = ImGui::GetCursorScreenPos();
    Icons::Draw(Icons::Type::Palette, ImGui::GetWindowDrawList(), ImVec2(hdrP.x, hdrP.y + 1.0f), 16.0f, ImColor(AppTheme::Primary), 2.0f);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 24.0f);
    SectionHeading("TEMAS DE COLOR");
    ImGui::Dummy(ImVec2(0, 2.0f));
    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
    ImGui::TextColored(AppTheme::OnSurfaceVar, "Personaliza la paleta de colores con revelado circular en tiempo real.");
    if (Fonts::Small) ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 12.0f));

    ThemeMode currentTheme = m_projectManager.GetTheme();
    float availGridW = ImGui::GetContentRegionAvail().x;
    int cols = 3;
    float cardGap = 12.0f;
    float tCardH = 82.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(cardGap, cardGap));
    if (ImGui::BeginTable("ThemesGrid", cols, ImGuiTableFlags_None)) {
        for (int idx = 0; idx < ThemeModeCount; ++idx) {
            ImGui::TableNextColumn();
            ThemeMode mode = static_cast<ThemeMode>(idx);
            AppTheme::Palette pal = AppTheme::GetPalette(mode);
            bool isSelected = (currentTheme == mode);

            ImGui::PushID(idx);
            ImVec2 cPos = ImGui::GetCursorScreenPos();
            float cw = ImGui::GetContentRegionAvail().x;
            bool isHov = ImGui::IsMouseHoveringRect(cPos, ImVec2(cPos.x + cw, cPos.y + tCardH)) &&
                         (ImGui::GetIO().MousePos.x > m_currentSidebarWidth);
            ImGuiID animId = ImGui::GetID("##theme_card_btn");
            float hf = Animation::StateTracker::Instance().GetHoverById(animId, isHov, dt, 14.0f);
            float selF = Animation::StateTracker::Instance().GetToggle(ImGui::GetID("##theme_sel"), isSelected, dt, 14.0f);

            float lift = -2.5f * hf;
            ImVec2 drawPos(cPos.x, cPos.y + lift);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            if (hf > 0.02f || selF > 0.02f) {
                AppTheme::DrawSoftShadow(dl, drawPos, ImVec2(cw, tCardH), 14.0f, 8.0f, 0.22f * std::max(hf, selF));
            }

            if (ImGui::InvisibleButton("##theme_card_btn", ImVec2(cw, tCardH))) {
                if (mode != currentTheme) {
                    m_projectManager.SetTheme(mode);
                    m_pendingThemeReveal = true;
                    m_pendingRevealTheme = mode;
                    m_pendingRevealOrigin = ImGui::GetIO().MousePos;
                    ShowToast(std::string("Tema cambiado a ") + pal.name, "success");
                }
            }
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

            // Card container
            ImVec4 bgCol = Animation::LerpColor(AppTheme::SurfaceContLow, AppTheme::SurfaceContHigh, std::max(hf * 0.65f, selF * 0.45f));
            ImVec4 bdCol = Animation::LerpColor(
                ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.45f),
                ImVec4(pal.Primary.x, pal.Primary.y, pal.Primary.z, 0.95f),
                std::max(hf * 0.55f, selF)
            );
            dl->AddRectFilled(drawPos, ImVec2(drawPos.x + cw, drawPos.y + tCardH), ImGui::GetColorU32(bgCol), 14.0f);
            dl->AddRect(drawPos, ImVec2(drawPos.x + cw, drawPos.y + tCardH), ImGui::GetColorU32(bdCol), 14.0f, 0, isSelected ? 2.0f : 1.0f);

            // Mini UI preview swatch on the left
            float swX = drawPos.x + 12.0f;
            float swY = drawPos.y + 13.0f;
            float swW = 62.0f;
            float swH = tCardH - 26.0f;
            dl->AddRectFilled(ImVec2(swX, swY), ImVec2(swX + swW, swY + swH), ImGui::GetColorU32(pal.Surface), 8.0f);
            dl->AddRectFilled(ImVec2(swX, swY), ImVec2(swX + 14.0f, swY + swH), ImGui::GetColorU32(pal.SurfaceContLow), 8.0f, ImDrawFlags_RoundCornersLeft);
            dl->AddRectFilled(ImVec2(swX + 18.0f, swY + 7.0f), ImVec2(swX + swW - 6.0f, swY + 26.0f), ImGui::GetColorU32(pal.SurfaceCont), 4.0f);
            dl->AddRectFilled(ImVec2(swX + 18.0f, swY + 32.0f), ImVec2(swX + 42.0f, swY + 42.0f), ImGui::GetColorU32(pal.PrimaryDark), 5.0f);
            dl->AddCircleFilled(ImVec2(swX + swW - 11.0f, swY + 37.0f), 4.5f, ImGui::GetColorU32(pal.Primary), 16);
            dl->AddRect(ImVec2(swX, swY), ImVec2(swX + swW, swY + swH), ImGui::GetColorU32(pal.Outline), 8.0f);

            // Theme Name + Subtitle
            float textX = swX + swW + 12.0f;
            if (Fonts::Medium) ImGui::PushFont(Fonts::Medium);
            dl->AddText(ImVec2(textX, drawPos.y + 18.0f), ImGui::GetColorU32(AppTheme::OnSurface), pal.name);
            if (Fonts::Medium) ImGui::PopFont();

            if (Fonts::Small) ImGui::PushFont(Fonts::Small);
            dl->AddText(ImVec2(textX, drawPos.y + 42.0f), ImGui::GetColorU32(AppTheme::OnSurfaceVar), pal.subtitle);
            if (Fonts::Small) ImGui::PopFont();

            // Active checkmark indicator
            if (selF > 0.05f) {
                ImU32 checkCol = ImGui::GetColorU32(ImVec4(pal.Primary.x, pal.Primary.y, pal.Primary.z, selF));
                Icons::Draw(Icons::Type::CheckCircle, dl, ImVec2(drawPos.x + cw - 28.0f, drawPos.y + 12.0f), 17.0f, checkCol, 2.0f);
            }

            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::Dummy(ImVec2(0, 14.0f));

    // ── Card 2: Appearance & Behavior ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 18.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("SettingsCardAppearance", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    SectionHeading("APARIENCIA Y COMPORTAMIENTO");
    ImGui::Dummy(ImVec2(0, 10.0f));

    ImGui::TextColored(AppTheme::OnSurfaceVar, "Tipografía del Sistema:");
    ImGui::SameLine(0, 8.0f);
    ImGui::TextColored(AppTheme::Primary, "Google Sans (Material You)");

    ImGui::Dummy(ImVec2(0, 12.0f));

    bool showPath = m_projectManager.GetShowPathColumn();
    if (MaterialToggle("##ToggleShowPath", "Mostrar columna de ruta en vista de lista", &showPath)) {
        m_projectManager.SetShowPathColumn(showPath);
    }

    ImGui::Dummy(ImVec2(0, 8.0f));

    bool smoothScroll = m_projectManager.GetSmoothScroll();
    if (MaterialToggle("##ToggleSmoothScroll", "Activar desplazamiento suave (Smooth Scroll)", &smoothScroll)) {
        m_projectManager.SetSmoothScroll(smoothScroll);
        ImGui::GetIO().ConfigSmoothScroll = smoothScroll;
    }

    ImGui::Dummy(ImVec2(0, 8.0f));

    bool customTitleBar = m_projectManager.GetCustomTitleBar();
    if (MaterialToggle("##ToggleCustomTitleBar", "Activar barra de título personalizada", &customTitleBar)) {
        m_projectManager.SetCustomTitleBar(customTitleBar);
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::Dummy(ImVec2(0, 14.0f));

    // ── Card 3: Data Management ──
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22.0f, 18.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, AppTheme::SurfaceCont);
    ImGui::BeginChild("SettingsCardData", ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    SectionHeading("GESTIÓN DE DATOS");
    ImGui::Dummy(ImVec2(0, 12.0f));

    if (MaterialTonalButton("##ExportPresets", Icons::Type::Export, "Exportar Presets",
                            ImVec2(170, 38), ImColor(AppTheme::Primary))) {
        std::string savePath;
        if (UtilsWin32::SaveFileDialog(m_hwnd, L"presets-backup.json", L"JSON Files (*.json)", L"*.json", savePath)) {
            std::string err;
            if (m_projectManager.ExportPresets(savePath, err))
                ShowToast("Presets exportados correctamente", "success");
            else
                ShowToast("Error al exportar: " + err, "error");
        }
    }
    ImGui::SameLine(0, 12.0f);

    if (MaterialTonalButton("##ImportPresets", Icons::Type::Import, "Importar Presets",
                            ImVec2(170, 38), ImColor(AppTheme::Primary))) {
        std::string openPath;
        if (UtilsWin32::OpenFileDialog(m_hwnd, L"JSON Files (*.json)", L"*.json", openPath)) {
            std::string err;
            int imported = m_projectManager.ImportPresets(openPath, true, err);
            if (!err.empty()) ShowToast("Error al importar: " + err, "error");
            else ShowToast("Se importaron " + std::to_string(imported) + " preset(s)", "success");
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    ImGui::Dummy(ImVec2(0, 16.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(AppTheme::Outline.x, AppTheme::Outline.y, AppTheme::Outline.z, 0.20f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0, 10.0f));

    // ── Footer: Hecho con amor por iXyren (GitHub link) ──
    ImDrawList* fdl = ImGui::GetWindowDrawList();
    ImVec2 fp = ImGui::GetCursorScreenPos();
    if (Fonts::Regular) ImGui::PushFont(Fonts::Regular);

    const char* prefixTxt = "Hecho con amor";
    const char* midTxt = "por";
    const char* authorTxt = "iXyren";

    ImGui::TextColored(AppTheme::OnSurfaceVar, "%s", prefixTxt);
    ImGui::SameLine(0, 6.0f);

    ImVec2 heartPos = ImGui::GetCursorScreenPos();
    float heartSz = 15.0f;
    float lineH = ImGui::GetTextLineHeight();
    float heartPulse = 0.88f + 0.12f * sinf((float)ImGui::GetTime() * 3.0f);
    Icons::Draw(Icons::Type::Heart, fdl, ImVec2(heartPos.x, heartPos.y + (lineH - heartSz) * 0.5f + 1.0f),
                heartSz, ImColor(0.96f, 0.36f, 0.50f, heartPulse), 1.8f);
    ImGui::Dummy(ImVec2(heartSz, lineH));
    ImGui::SameLine(0, 6.0f);

    ImGui::TextColored(AppTheme::OnSurfaceVar, "%s", midTxt);
    ImGui::SameLine(0, 6.0f);

    ImVec2 linkPos = ImGui::GetCursorScreenPos();
    ImVec2 authorSz = ImGui::CalcTextSize(authorTxt);
    float extIconSz = 13.0f;
    float linkW = authorSz.x + 5.0f + extIconSz;

    bool linkClicked = ImGui::InvisibleButton("##GithubLinkBtn", ImVec2(linkW, lineH));
    bool linkHov = ImGui::IsItemHovered();
    if (linkHov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    float lhf = Animation::StateTracker::Instance().GetHoverById(ImGui::GetID("##GithubLinkBtn"), linkHov, dt, 16.0f);

    ImVec4 linkCol = Animation::LerpColor(AppTheme::Primary, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), lhf * 0.45f);
    ImU32 linkU32 = ImGui::GetColorU32(linkCol);
    fdl->AddText(linkPos, linkU32, authorTxt);
    Icons::Draw(Icons::Type::ExternalLink, fdl,
                ImVec2(linkPos.x + authorSz.x + 5.0f, linkPos.y + (lineH - extIconSz) * 0.5f),
                extIconSz, linkU32, 1.8f);

    if (lhf > 0.02f) {
        fdl->AddLine(
            ImVec2(linkPos.x, linkPos.y + lineH - 1.0f),
            ImVec2(linkPos.x + authorSz.x * lhf, linkPos.y + lineH - 1.0f),
            linkU32, 1.5f
        );
    }
    AppTooltip("Abrir github.com/ixyren");

    if (linkClicked) {
        ShellExecuteW(NULL, L"open", L"https://github.com/ixyren", NULL, NULL, SW_SHOWNORMAL);
    }

    if (Fonts::Regular) ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 2.0f));
    if (Fonts::Small) ImGui::PushFont(Fonts::Small);
    ImGui::TextColored(ImVec4(AppTheme::OnSurfaceVar.x, AppTheme::OnSurfaceVar.y, AppTheme::OnSurfaceVar.z, 0.70f),
                       "Archetype v2.1  ·  Código abierto (Antes Folder Manager)");
    if (Fonts::Small) ImGui::PopFont();

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

// ═══════════════════════════════════════════════════════════════════════════════
// DELETE MODAL
// ═══════════════════════════════════════════════════════════════════════════════

void AppUI::RenderDeleteModal() {
    if (m_showDeleteModal) ImGui::OpenPopup("DeleteConfirmModal");

    float dt = ImGui::GetIO().DeltaTime;
    float ms = Animation::StateTracker::Instance().GetModalScale(m_showDeleteModal, dt);
    float easeMs = Animation::EaseOutCubic(std::clamp(ms, 0.0f, 1.0f));
    float scale = 0.92f + 0.08f * easeMs;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(520 * scale, 240 * scale));

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, std::max(0.05f, easeMs));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 22.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.0f, 24.0f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, AppTheme::SurfaceContHigh);

    if (ImGui::BeginPopupModal("DeleteConfirmModal", NULL,
                               ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                               ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoTitleBar)) {
        
        // Header (Title + X button)
        ImGui::BeginGroup();
        if (Fonts::Title) ImGui::PushFont(Fonts::Title);
        ImGui::TextColored(AppTheme::OnSurface, "Eliminar Proyecto");
        if (Fonts::Title) ImGui::PopFont();
        ImGui::EndGroup();

        ImGui::SameLine(ImGui::GetWindowWidth() - 56.0f);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.1f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.2f));
        if (Icons::IconButton("##CloseModalX", Icons::Type::X, "", ImVec2(28, 28), ImColor(0.6f, 0.6f, 0.6f, 1.0f))) {
            m_showDeleteModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor(3);

        ImGui::Dummy(ImVec2(0, 8.0f));
        ImGui::TextColored(AppTheme::OnSurfaceVar, "\xC2\xBFQu\xC3\xA9 acci\xC3\xB3n deseas realizar con %s?", m_deleteTarget.name.c_str());
        ImGui::Dummy(ImVec2(0, 10.0f));
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.28f, 0.29f, 0.34f, 0.20f));
        ImGui::Separator();
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, 14.0f));

        // Action Buttons
        float btnW = (ImGui::GetContentRegionAvail().x - 12.0f) * 0.5f;

        if (MaterialTonalButton("##OnlyRemoveFromList", Icons::Type::List, "Solo quitar de la lista", ImVec2(btnW, 44))) {
            std::string err;
            m_projectManager.DeleteProject(m_deleteTarget.id, false, err);
            ShowToast("Proyecto quitado de la lista", "info");
            m_showDeleteModal = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine(0, 12.0f);

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.58f, 0.07f, 0.10f, 0.85f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.72f, 0.10f, 0.14f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 22.0f);

        if (Icons::IconButton("##ConfirmDelFiles", Icons::Type::Trash, "Eliminar archivos", ImVec2(btnW, 44), ImColor(1.0f, 1.0f, 1.0f, 1.0f))) {
            std::string err;
            if (m_projectManager.DeleteProject(m_deleteTarget.id, true, err))
                ShowToast("Proyecto y archivos eliminados", "success");
            else
                ShowToast("Error: " + err, "error");
            m_showDeleteModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);

        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor();
}


void AppUI::NavigateToGenerate() {
    if (m_activeView != ActiveView::Generate) {
        m_activeView = ActiveView::Generate;
        m_viewTransition.Trigger();
        std::string nextId = m_projectManager.CalculateNextId();
        strncpy_s(m_genId, nextId.c_str(), sizeof(m_genId) - 1);
        
        if (!m_projectManager.GetProjects().empty() && !m_scanFinalPath.empty()) {
            strncpy_s(m_genTargetPath, m_scanFinalPath.c_str(), sizeof(m_genTargetPath) - 1);
        }

        std::string lastPresetId = m_projectManager.GetLastPresetId();
        if (!lastPresetId.empty()) {
            const auto& presets = m_projectManager.GetPresets();
            bool found = false;
            for (size_t i = 0; i < presets.size(); ++i) {
                if (presets[i].id == lastPresetId) {
                    m_genSelectedPresetIndex = (int)i;
                    found = true;
                    break;
                }
            }
            if (!found && !presets.empty() && m_genSelectedPresetIndex >= (int)presets.size()) {
                m_genSelectedPresetIndex = 0;
            }
        } else if (!m_projectManager.GetPresets().empty() && m_genSelectedPresetIndex >= (int)m_projectManager.GetPresets().size()) {
            m_genSelectedPresetIndex = 0;
        }
    }
}

void AppUI::RenderToasts() {
    float dt = ImGui::GetIO().DeltaTime;

    // Update timers
    for (size_t i = 0; i < m_toasts.size();) {
        m_toasts[i].timer -= dt;
        if (m_toasts[i].timer <= 0.0f) {
            Animation::StateTracker::Instance().ClearToastAnim(m_toasts[i].id);
            m_toasts.erase(m_toasts.begin() + i);
        } else {
            ++i;
        }
    }

    if (m_toasts.empty()) return;

    ImGuiIO& io = ImGui::GetIO();
    float startY = io.DisplaySize.y - 36.0f;

    for (int i = (int)m_toasts.size() - 1; i >= 0; --i) {
        const auto& toast = m_toasts[i];
        float toastW = 360.0f;
        float toastH = 50.0f;
        startY -= (toastH + 10.0f);

        // Animate slide-in
        auto& anim = Animation::StateTracker::Instance().GetToastAnim(toast.id);
        anim.slideIn = Animation::SmoothDamp(anim.slideIn, 1.0f, 10.0f, dt);
        anim.opacity = Animation::SmoothDamp(anim.opacity, 1.0f, 10.0f, dt);

        // Fade out near end
        float fadeAlpha = std::clamp(toast.timer / 0.5f, 0.0f, 1.0f);
        float finalAlpha = anim.opacity * fadeAlpha;

        float slideOffset = (1.0f - anim.slideIn) * 80.0f; // slides in from right

        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - toastW - 24.0f + slideOffset, startY));
        ImGui::SetNextWindowSize(ImVec2(toastW, toastH));

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(AppTheme::SurfaceContHigh.x, AppTheme::SurfaceContHigh.y, AppTheme::SurfaceContHigh.z, 0.96f * finalAlpha));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, finalAlpha);

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing |
                                 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        std::string winName = "Toast_" + std::to_string(i);
        if (ImGui::Begin(winName.c_str(), nullptr, flags)) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p = ImGui::GetCursorScreenPos();

            Icons::Type ic = (toast.type == "error") ? Icons::Type::XCircle :
                             (toast.type == "info")  ? Icons::Type::FileText : Icons::Type::CheckCircle;
            ImU32 icCol = (toast.type == "error") ? ImColor(0.90f, 0.42f, 0.42f, 1.0f) :
                          (toast.type == "info")  ? ImColor(AppTheme::Primary) : ImColor(0.43f, 0.87f, 0.50f, 1.0f);

            Icons::Draw(ic, dl, ImVec2(p.x, p.y + 2.0f), 20.0f, icCol, 2.0f);

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 28.0f);
            if (Fonts::Regular) ImGui::PushFont(Fonts::Regular);
            ImGui::TextColored(AppTheme::OnSurface, "%s", toast.message.c_str());
            if (Fonts::Regular) ImGui::PopFont();

            // Progress bar
            float progress = std::clamp(toast.timer / 3.5f, 0.0f, 1.0f);
            ImVec2 wp = ImGui::GetWindowPos();
            dl->AddRectFilled(
                ImVec2(wp.x + 10.0f, wp.y + toastH - 3.0f),
                ImVec2(wp.x + 10.0f + (toastW - 20.0f) * progress, wp.y + toastH - 1.0f),
                icCol, 1.0f
            );
        }
        ImGui::End();

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor();
}


}









