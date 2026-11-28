#pragma once
#include <thread>
#include <atomic>
#include <memory>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "models.hpp"
#include "project_manager.hpp"
#include "imgui/imgui.h"
#include "vector_icons.hpp"
#include "animation_system.hpp"
#include <string>
#include <vector>

enum class ActiveView {
    Home,
    Generate,
    Editor,
    Settings
};

class AppUI {
public:
    AppUI(ProjectManager& projectManager, HWND hwnd);
    ~AppUI();

    void Render();
    void ShowToast(const std::string& message, const std::string& type = "success");
    void NavigateToGenerate();

    bool HasPendingThemeReveal() const { return m_pendingThemeReveal; }
    void ConsumePendingThemeReveal(ImVec2& outOrigin);

private:
    void RenderCustomTitleBar(float titleBarH);
    void RenderSidebar(float sidebarW, float bodyY, float bodyH, float expandFactor);
    void RenderHomeView();
    void RenderGenerateView();
    void RenderEditorView();
    void RenderSettingsView();
    void RenderDeleteModal();
    void RenderToasts();

    // Tree item rendering helper for editor and preview
    void RenderFolderTree(FolderNode& node, bool readOnly, bool isRoot = false);
    void RenderPreviewTree(const FolderNode& node);

    ProjectManager& m_projectManager;
    HWND m_hwnd;

    ActiveView m_activeView = ActiveView::Home;
    Animation::ViewTransitionState m_viewTransition;

    // Stacked-scroll section transition
    void RenderViewContent(ActiveView view);
    ActiveView m_lastView = ActiveView::Home;   // last view rendered (to detect changes)
    ActiveView m_prevView = ActiveView::Home;   // view sliding out
    float m_slideT = 1.0f;                      // 0 -> 1 progress
    float m_slideDir = 1.0f;                    // +1 = new view comes from below, -1 = from above

    // Async folder scan (real progress)
    struct ScanJob {
        std::thread worker;
        std::atomic<int> done{0};
        std::atomic<int> total{-1};      // -1 = still enumerating
        std::atomic<bool> finished{false};
        bool ok = false;
        std::vector<Project> results;
        std::string error;
        std::string path;
    };
    std::unique_ptr<ScanJob> m_scanJob;
    bool  m_scanOverlayVisible = false;
    float m_scanOverlayAlpha = 0.0f;
    float m_scanDisplayProgress = 0.0f;  // smoothed bar value
    bool  m_scanMerged = false;
    int   m_scanFinalCount = 0;
    std::string m_scanFinalPath;
    void StartScan(const std::string& path);
    void UpdateScanJob(float dt);
    void RenderScanOverlay();

    // Home content transition (close folder / reveal projects)
    enum class HomePhase { Idle, FadingOut, FadingIn };
    HomePhase m_homePhase = HomePhase::Idle;
    float m_homeAlpha = 1.0f;
    float m_homeOffsetY = 0.0f;
    bool  m_pendingClearProjects = false;
    float m_homeT = 0.0f;
    float m_homeFromX = 0.0f;
    bool  m_homeResetScroll = false;
    float m_homeToX = 60.0f;
    bool  m_pendingMerge = false;
    int   m_scanLastTotal = -1;
    int   m_scanLastDone = 0;
    bool  m_scanLastFinished = false;
    void FinishPendingMerge();
    void UpdateHomeTransition(float dt);
    void BeginHomeReveal();

    // Sidebar state
    float m_currentSidebarWidth = 76.0f;
    float m_sidebarExpandFactor = 0.0f;

    // Home View state
    int m_viewMode = 0; // 0 = Grid, 1 = List
    bool m_sortAscending = false;
    char m_searchFilter[128] = "";
    Project m_deleteTarget;
    bool m_showDeleteModal = false;
    float m_listRevealTime = 1.0f;

    // Generate View state
    char m_genName[256] = "";
    char m_genId[32] = "";
    char m_genTargetPath[512] = "";
    int m_genSelectedPresetIndex = 0;
    int m_genNamingStyle = 3; // TitleCase default
    bool m_genUseUnderscores = false;
    bool m_genFormatTitle = true;

    // Editor View state
    int m_editorSelectedPresetIndex = 0;
    char m_editorPresetName[128] = "";
    bool m_editorIsEditing = false;
    std::string m_renamingNodeId;
    char m_renamingNodeBuffer[128] = "";

    // Toast notifications
    std::vector<ToastNotification> m_toasts;

    // Circular theme reveal request (handled by DX11 renderer in main.cpp)
    bool m_pendingThemeReveal = false;
    ThemeMode m_pendingRevealTheme = ThemeMode::OceanBlue;
    ImVec2 m_pendingRevealOrigin = ImVec2(0, 0);
};
