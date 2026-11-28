#pragma once

#include "models.hpp"
#include <string>
#include <vector>
#include <filesystem>

class ProjectManager {
public:
    ProjectManager();
    ~ProjectManager();

    // Data initialization and persistence
    void Initialize();
    void SaveProjects();
    void SavePresets();
    void SavePreferences();

    // Directory scanning & Project operations
    int ScanDirectory(const std::string& basePath, std::string& errorMessage);
    static bool ScanFolderWorker(const std::string& basePath, std::vector<Project>& scannedProjects,
                                 std::atomic<int>* done, std::atomic<int>* total, std::string& errorMessage);
    int MergeScannedProjects(const std::string& basePath, const std::vector<Project>& scannedProjects);
    bool UpdateProjectStatus(const std::string& projectPath, ProjectStatus newStatus);
    bool UpdateProjectResultFilePath(const std::string& projectPath, const std::string& resultPath);
    static std::string ResolveResultFilePath(const std::string& projectPath, const std::string& storedResultPath, bool* outMigrated = nullptr);
    bool DeleteProject(const std::string& projectId, bool deleteFilesFromDisk, std::string& errorMessage);
    bool GenerateProject(const std::string& basePath,
                         const std::string& id,
                         const std::string& name,
                         NamingStyle style,
                         bool useUnderscores,
                         const std::string& presetId,
                         Project& outProject,
                         std::string& errorMessage);

    // Helpers
    std::string CalculateNextId() const;
    static std::string FormatProjectName(const std::string& name, NamingStyle style, bool useUnderscores);
    std::vector<FolderNode> BuildPreviewStructure(const std::string& presetId, const std::string& projectId, const std::string& formattedName) const;

    // Presets Management
    Preset* GetPresetById(const std::string& id);
    const Preset* GetPresetById(const std::string& id) const;
    void AddPreset(const Preset& preset);
    void RemovePreset(const std::string& id);
    bool ExportPresets(const std::string& targetFilePath, std::string& errorMessage);
    int ImportPresets(const std::string& sourceFilePath, bool overwriteDuplicates, std::string& errorMessage);

    // Recent Paths
    void AddRecentPath(const std::string& path);
    void RemoveRecentPath(const std::string& path);

    // Getters / Setters
    std::vector<Project>& GetProjects() { return m_projects; }
    const std::vector<Project>& GetProjects() const { return m_projects; }
    void ClearProjects() { m_projects.clear(); SaveProjects(); }

    std::vector<Preset>& GetPresets() { return m_presets; }
    const std::vector<Preset>& GetPresets() const { return m_presets; }

    const std::vector<std::string>& GetRecentPaths() const { return m_recentPaths; }

    bool GetShowPathColumn() const { return m_showPathColumn; }
    void SetShowPathColumn(bool val) { m_showPathColumn = val; SavePreferences(); }

    bool GetSmoothScroll() const { return m_smoothScroll; }
    void SetSmoothScroll(bool val) { m_smoothScroll = val; SavePreferences(); }

    std::string GetLastPresetId() const { return m_lastPresetId; }
    void SetLastPresetId(const std::string& val) { m_lastPresetId = val; SavePreferences(); }

    int GetViewMode() const { return m_viewMode; }
    void SetViewMode(int mode) { m_viewMode = mode; SavePreferences(); }

    ThemeMode GetTheme() const { return m_theme; }
    void SetTheme(ThemeMode theme) { m_theme = theme; SavePreferences(); }

    bool GetCustomTitleBar() const { return m_customTitleBar; }
    void SetCustomTitleBar(bool val) { m_customTitleBar = val; SavePreferences(); }

private:
    void EnsureDefaultPresets();
    void CreateNodeOnDisk(const std::filesystem::path& parentPath, const FolderNode& node);

    std::filesystem::path m_dataDir;
    std::vector<Project> m_projects;
    std::vector<Preset> m_presets;
    std::vector<std::string> m_recentPaths;
    bool m_showPathColumn = false;
    bool m_smoothScroll = true;
    std::string m_lastPresetId = "";
    int m_viewMode = 0; // 0 = Grid, 1 = List
    ThemeMode m_theme = ThemeMode::OceanBlue;
    bool m_customTitleBar = false;
};
