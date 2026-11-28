#include "project_manager.hpp"
#include "utils_win32.hpp"
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>

namespace fs = std::filesystem;

static fs::path PathFromUtf8(const std::string& utf8Str) {
    return fs::path(UtilsWin32::Utf8ToUtf16(utf8Str));
}

static std::string PathToUtf8(const fs::path& p) {
    return UtilsWin32::Utf16ToUtf8(p.wstring());
}

ProjectManager::ProjectManager() {
    m_dataDir = UtilsWin32::GetDataDirectory();
}

ProjectManager::~ProjectManager() {
}

void ProjectManager::Initialize() {
    // 1. Load Preferences
    fs::path prefFile = m_dataDir / "preferences.json";
    if (fs::exists(prefFile)) {
        try {
            std::ifstream file(prefFile);
            json j;
            file >> j;
            m_showPathColumn = j.value("showPathColumn", false);
            m_smoothScroll = j.value("smoothScroll", true);
            m_customTitleBar = j.value("customTitleBar", false);
            m_lastPresetId = j.value("lastPresetId", "");
            if (j.contains("viewMode")) {
                if (j["viewMode"].is_string()) {
                    m_viewMode = (j["viewMode"].get<std::string>() == "list") ? 1 : 0;
                } else if (j["viewMode"].is_number()) {
                    m_viewMode = j["viewMode"].get<int>();
                }
            }
            int themeVal = j.value("theme", 0);
            if (themeVal < 0 || themeVal >= ThemeModeCount) themeVal = 0;
            m_theme = static_cast<ThemeMode>(themeVal);
            if (j.contains("recentPaths") && j["recentPaths"].is_array()) {
                m_recentPaths.clear();
                for (const auto& item : j["recentPaths"]) {
                    if (item.is_string()) {
                        m_recentPaths.push_back(item.get<std::string>());
                    }
                }
            }
        } catch (...) {
            m_showPathColumn = false;
            m_customTitleBar = false;
            m_viewMode = 0;
            m_theme = ThemeMode::OceanBlue;
        }
    }

    // 2. Load Presets
    fs::path presetsFile = m_dataDir / "presets.json";
    if (fs::exists(presetsFile)) {
        try {
            std::ifstream file(presetsFile);
            json j;
            file >> j;
            if (j.is_array()) {
                m_presets.clear();
                for (const auto& item : j) {
                    m_presets.push_back(Preset::fromJson(item));
                }
            }
        } catch (...) {
            m_presets.clear();
        }
    }

    EnsureDefaultPresets();


}

void ProjectManager::EnsureDefaultPresets() {
    if (m_presets.empty()) {
        Preset defaultPreset;
        defaultPreset.id = UtilsWin32::GenerateUuid();
        defaultPreset.name = "Preset Web Básico";

        FolderNode rootFolder;
        rootFolder.id = UtilsWin32::GenerateUuid();
        rootFolder.name = "root";
        rootFolder.type = NodeType::Folder;

        FolderNode srcFolder;
        srcFolder.id = UtilsWin32::GenerateUuid();
        srcFolder.name = "src";
        srcFolder.type = NodeType::Folder;

        FolderNode publicFolder;
        publicFolder.id = UtilsWin32::GenerateUuid();
        publicFolder.name = "public";
        publicFolder.type = NodeType::Folder;

        rootFolder.children.push_back(srcFolder);
        rootFolder.children.push_back(publicFolder);

        defaultPreset.structure.push_back(rootFolder);
        m_presets.push_back(defaultPreset);

        SavePresets();
    }
}

void ProjectManager::SaveProjects() {
    // No-op: The user requested the application to start in the "Recent Folders" screen
    // so we no longer persist the scanned projects cache across sessions.
}

void ProjectManager::SavePresets() {
    try {
        fs::path presetsFile = m_dataDir / "presets.json";
        json j = json::array();
        for (const auto& p : m_presets) {
            j.push_back(p.toJson());
        }
        std::ofstream file(presetsFile);
        file << j.dump(2);
    } catch (...) {}
}

void ProjectManager::SavePreferences() {
    try {
        fs::path prefFile = m_dataDir / "preferences.json";
        json j;
        j["showPathColumn"] = m_showPathColumn;
        j["smoothScroll"] = m_smoothScroll;
        j["customTitleBar"] = m_customTitleBar;
        j["lastPresetId"] = m_lastPresetId;
        j["viewMode"] = (m_viewMode == 1) ? "list" : "grid";
        j["theme"] = static_cast<int>(m_theme);
        json recentArr = json::array();
        for (const auto& p : m_recentPaths) {
            recentArr.push_back(p);
        }
        j["recentPaths"] = recentArr;
        std::ofstream file(prefFile);
        file << j.dump(2);
    } catch (...) {}
}

int ProjectManager::ScanDirectory(const std::string& basePath, std::string& errorMessage) {
    std::vector<Project> scanned;
    if (!ScanFolderWorker(basePath, scanned, nullptr, nullptr, errorMessage)) return 0;
    return MergeScannedProjects(basePath, scanned);
}

bool ProjectManager::ScanFolderWorker(const std::string& basePath, std::vector<Project>& scannedProjects,
                                      std::atomic<int>* done, std::atomic<int>* total, std::string& errorMessage) {
    if (basePath.empty()) {
        errorMessage = "La ruta proporcionada está vacía.";
        return false;
    }

    std::error_code ec;
    fs::path baseDirPath = PathFromUtf8(basePath);
    if (!fs::exists(baseDirPath, ec) || !fs::is_directory(baseDirPath, ec)) {
        errorMessage = "La ruta no existe o no es un directorio válido.";
        return false;
    }

    // Pattern: 5 digits, an underscore, then the name: ^(\d{5})_(.+)$
    const std::regex projectPattern(R"(^(\d{5})_(.+)$)");

    try {
        // Pass 1: Collect valid candidates to establish a real total for the progress bar
        std::vector<fs::directory_entry> candidates;
        for (const auto& entry : fs::directory_iterator(baseDirPath, fs::directory_options::skip_permission_denied, ec)) {
            if (entry.is_directory(ec)) {
                std::string folderName = PathToUtf8(entry.path().filename());
                if (std::regex_match(folderName, projectPattern)) {
                    candidates.push_back(entry);
                }
            }
        }
        if (total) total->store((int)candidates.size());

        // Pass 2: Process each candidate (read JSON configs)
        for (const auto& entry : candidates) {
            std::string folderName = PathToUtf8(entry.path().filename());
            std::smatch match;
            if (std::regex_match(folderName, match, projectPattern)) {
                std::string id = match[1].str();
                std::string name = match[2].str();
                std::string fullPath = PathToUtf8(entry.path());
                fs::path configPath = entry.path() / ".fm_config.json";

                ProjectStatus status = ProjectStatus::Document;
                int64_t createdAt = UtilsWin32::GetEpochMillisecondsNow();
                std::string resultFilePath = "";

                if (fs::exists(configPath, ec)) {
                    try {
                        std::ifstream cfgFile(configPath);
                        json cfgJson;
                        cfgFile >> cfgJson;
                        if (cfgJson.contains("status") && cfgJson["status"].is_string()) {
                            status = projectStatusFromString(cfgJson["status"].get<std::string>());
                        }
                        if (cfgJson.contains("createdAt") && cfgJson["createdAt"].is_number()) {
                            createdAt = cfgJson["createdAt"].get<int64_t>();
                        }
                        if (cfgJson.contains("resultFilePath") && cfgJson["resultFilePath"].is_string()) {
                            std::string rawResultPath = cfgJson["resultFilePath"].get<std::string>();
                            bool migrated = false;
                            resultFilePath = ResolveResultFilePath(fullPath, rawResultPath, &migrated);
                            if (migrated && !resultFilePath.empty()) {
                                // Persist the relative path inside .fm_config.json automatically
                                std::error_code relEc;
                                fs::path relP = fs::relative(PathFromUtf8(resultFilePath), entry.path(), relEc);
                                std::string toStore = (!relEc && !relP.empty() && relP.native()[0] != L'.')
                                    ? PathToUtf8(relP)
                                    : resultFilePath;
                                cfgJson["resultFilePath"] = toStore;
                                SetFileAttributesW(UtilsWin32::Utf8ToUtf16(PathToUtf8(configPath)).c_str(), FILE_ATTRIBUTE_NORMAL);
                                std::ofstream outCfg(configPath, std::ios::out | std::ios::trunc);
                                if (outCfg.is_open()) {
                                    outCfg << cfgJson.dump(2);
                                    outCfg.close();
                                }
                            }
                        }
                        // Ensure hidden attribute is set
                        UtilsWin32::SetFileHidden(PathToUtf8(configPath), true);
                    } catch (...) {
                        // If corrupt, leave default
                    }
                } else {
                    // AUTO-REPAIR: create missing .fm_config.json with status "document"
                    try {
                        json defaultConfig;
                        defaultConfig["status"] = "document";
                        defaultConfig["createdAt"] = createdAt;
                        std::ofstream cfgFile(configPath);
                        cfgFile << defaultConfig.dump(2);
                        cfgFile.close();
                        UtilsWin32::SetFileHidden(PathToUtf8(configPath), true);
                    } catch (...) {}
                }

                Project p;
                p.id = id;
                p.name = name;
                p.path = fullPath;
                p.status = status;
                p.createdAt = createdAt;
                p.presetId = "";
                p.resultFilePath = resultFilePath;
                scannedProjects.push_back(p);
            }
            if (done) done->fetch_add(1);
        }
    } catch (const std::exception& e) {
        errorMessage = std::string("Error al leer el directorio: ") + e.what();
        return false;
    }
    return true;
}

int ProjectManager::MergeScannedProjects(const std::string& basePath, const std::vector<Project>& scannedProjects) {
    // Merge into m_projects avoiding duplicates by id and path
    for (const auto& scanned : scannedProjects) {
        bool exists = false;
        for (auto& existing : m_projects) {
            if (existing.id == scanned.id || existing.path == scanned.path) {
                // Update existing status and path
                existing = scanned;
                exists = true;
                break;
            }
        }
        if (!exists) {
            m_projects.insert(m_projects.begin(), scanned);
        }
    }

    SaveProjects();
    AddRecentPath(basePath);
    return (int)scannedProjects.size();
}

bool ProjectManager::UpdateProjectStatus(const std::string& projectPath, ProjectStatus newStatus) {
    fs::path configPath = PathFromUtf8(projectPath) / ".fm_config.json";
    std::wstring wConfigPath = UtilsWin32::Utf8ToUtf16(PathToUtf8(configPath));
    int64_t createdAt = UtilsWin32::GetEpochMillisecondsNow();

    json j;
    if (fs::exists(configPath)) {
        try {
            std::ifstream inFile(configPath);
            if (inFile.is_open()) {
                inFile >> j;
                inFile.close();
            }
        } catch (...) {}
    }

    try {
        // CRUCIAL: Remove FILE_ATTRIBUTE_HIDDEN and FILE_ATTRIBUTE_READONLY so Windows allows write/truncate
        SetFileAttributesW(wConfigPath.c_str(), FILE_ATTRIBUTE_NORMAL);

        j["status"] = projectStatusToString(newStatus);
        if (!j.contains("createdAt")) {
            j["createdAt"] = createdAt;
        }

        std::string jsonContent = j.dump(2);
        bool writeSuccess = false;

        std::ofstream outFile(configPath, std::ios::out | std::ios::trunc);
        if (outFile.is_open()) {
            outFile << jsonContent;
            outFile.flush();
            outFile.close();
            writeSuccess = true;
        }

        if (!writeSuccess) {
            // Direct Win32 CreateFileW fallback write
            HANDLE hFile = CreateFileW(
                wConfigPath.c_str(),
                GENERIC_WRITE,
                0,
                NULL,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,
                NULL
            );
            if (hFile != INVALID_HANDLE_VALUE) {
                DWORD bytesWritten = 0;
                WriteFile(hFile, jsonContent.c_str(), (DWORD)jsonContent.size(), &bytesWritten, NULL);
                FlushFileBuffers(hFile);
                CloseHandle(hFile);
                writeSuccess = true;
            }
        }

        // Restore hidden attribute on Windows
        SetFileAttributesW(wConfigPath.c_str(), FILE_ATTRIBUTE_HIDDEN);

        // Update in-memory
        for (auto& p : m_projects) {
            if (p.path == projectPath) {
                p.status = newStatus;
                p.createdAt = createdAt;
                break;
            }
        }
        SaveProjects();
        return writeSuccess;
    } catch (...) {
        return false;
    }
}

std::string ProjectManager::ResolveResultFilePath(const std::string& projectPath, const std::string& storedResultPath, bool* outMigrated) {
    if (outMigrated) *outMigrated = false;
    if (storedResultPath.empty()) return "";

    std::error_code ec;
    fs::path projDir = PathFromUtf8(projectPath);
    fs::path storedP = PathFromUtf8(storedResultPath);

    // 1. If stored as a relative path, resolve directly inside the project folder
    if (storedP.is_relative()) {
        fs::path candidate = projDir / storedP;
        if (fs::exists(candidate, ec)) {
            return PathToUtf8(candidate);
        }
    }

    // 2. If stored as an absolute path, check if it was moved along with the project folder:
    //    Match the project folder name (e.g. "00001_Nombre") in the stored path and extract the sub-path
    std::wstring projFolderName = projDir.filename().wstring();
    if (!projFolderName.empty()) {
        fs::path relAccum;
        bool foundProjFolder = false;
        for (const auto& part : storedP) {
            if (foundProjFolder) {
                relAccum /= part;
            } else if (_wcsicmp(part.wstring().c_str(), projFolderName.c_str()) == 0) {
                foundProjFolder = true;
            }
        }
        if (foundProjFolder && !relAccum.empty()) {
            fs::path candidate = projDir / relAccum;
            if (fs::exists(candidate, ec)) {
                if (outMigrated) *outMigrated = true;
                return PathToUtf8(candidate);
            }
        }
    }

    // 3. If the stored path still exists as-is on disk
    if (fs::exists(storedP, ec)) {
        // Check if it's inside projDir so we can migrate it to relative
        std::error_code relEc;
        fs::path rel = fs::relative(storedP, projDir, relEc);
        if (!relEc && !rel.empty() && rel.native()[0] != L'.') {
            if (outMigrated) *outMigrated = true;
        }
        return PathToUtf8(storedP);
    }

    // 4. Fallback: search by filename directly in project root or recursively inside the project directory
    std::wstring targetFilename = storedP.filename().wstring();
    if (!targetFilename.empty()) {
        fs::path rootCandidate = projDir / storedP.filename();
        if (fs::exists(rootCandidate, ec)) {
            if (outMigrated) *outMigrated = true;
            return PathToUtf8(rootCandidate);
        }
        for (const auto& entry : fs::recursive_directory_iterator(projDir, fs::directory_options::skip_permission_denied, ec)) {
            if (entry.is_regular_file(ec) && _wcsicmp(entry.path().filename().wstring().c_str(), targetFilename.c_str()) == 0) {
                if (outMigrated) *outMigrated = true;
                return PathToUtf8(entry.path());
            }
        }
    }

    // Return best-effort path inside project directory
    if (storedP.is_relative()) {
        return PathToUtf8(projDir / storedP);
    }
    return storedResultPath;
}

bool ProjectManager::UpdateProjectResultFilePath(const std::string& projectPath, const std::string& resultPath) {
    fs::path projDir = PathFromUtf8(projectPath);
    fs::path configPath = projDir / ".fm_config.json";
    std::wstring wConfigPath = UtilsWin32::Utf8ToUtf16(PathToUtf8(configPath));
    int64_t createdAt = UtilsWin32::GetEpochMillisecondsNow();
    std::string statusStr = "document";

    // Store path relative to the project folder when the file is inside the project folder
    std::string storedPath = resultPath;
    if (!resultPath.empty()) {
        std::error_code ec;
        fs::path resP = PathFromUtf8(resultPath);
        if (resP.is_absolute()) {
            fs::path relP = fs::relative(resP, projDir, ec);
            if (!ec && !relP.empty() && relP.native()[0] != L'.') {
                storedPath = PathToUtf8(relP);
            }
        }
    }

    json j;
    if (fs::exists(configPath)) {
        try {
            std::ifstream inFile(configPath);
            if (inFile.is_open()) {
                inFile >> j;
                inFile.close();
            }
        } catch (...) {}
    }

    try {
        SetFileAttributesW(wConfigPath.c_str(), FILE_ATTRIBUTE_NORMAL);

        if (!j.contains("status")) j["status"] = statusStr;
        if (!j.contains("createdAt")) j["createdAt"] = createdAt;
        j["resultFilePath"] = storedPath;

        std::ofstream outFile(configPath, std::ios::out | std::ios::trunc);
        if (outFile.is_open()) {
            outFile << j.dump(2);
            outFile.close();
            UtilsWin32::SetFileHidden(PathToUtf8(configPath), true);
            return true;
        }
    } catch (...) {}
    return false;
}

bool ProjectManager::DeleteProject(const std::string& projectId, bool deleteFilesFromDisk, std::string& errorMessage) {
    auto it = std::find_if(m_projects.begin(), m_projects.end(), [&](const Project& p) {
        return p.id == projectId;
    });

    if (it == m_projects.end()) {
        errorMessage = "El proyecto no fue encontrado en la lista.";
        return false;
    }

    if (deleteFilesFromDisk) {
        std::error_code ec;
        fs::path p = PathFromUtf8(it->path);
        if (fs::exists(p, ec)) {
            fs::remove_all(p, ec);
            if (ec) {
                errorMessage = "Error al eliminar archivos del disco: " + ec.message();
                return false;
            }
        }
    }

    m_projects.erase(it);
    SaveProjects();
    return true;
}

std::string ProjectManager::CalculateNextId() const {
    int maxId = 0;
    for (const auto& p : m_projects) {
        try {
            int num = std::stoi(p.id);
            if (num > maxId) maxId = num;
        } catch (...) {}
    }

    int nextId = maxId + 1;
    char buf[16];
    snprintf(buf, sizeof(buf), "%05d", nextId);
    return std::string(buf);
}

std::string ProjectManager::FormatProjectName(const std::string& name, NamingStyle style, bool useUnderscores) {
    if (name.empty()) return "";

    // Trim whitespace
    size_t first = name.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = name.find_last_not_of(" \t\r\n");
    std::string trimmed = name.substr(first, (last - first + 1));

    std::vector<std::string> words;
    std::stringstream ss(trimmed);
    std::string word;
    while (ss >> word) {
        words.push_back(word);
    }

    if (words.empty()) return "";

    if (style == NamingStyle::None) {
        return trimmed;
    }

    std::string result;
    if (style == NamingStyle::Lowercase) {
        for (size_t i = 0; i < words.size(); ++i) {
            std::string w = words[i];
            for (char& c : w) c = (char)std::tolower((unsigned char)c);
            result += w;
            if (i + 1 < words.size()) result += (useUnderscores ? "_" : " ");
        }
    } else if (style == NamingStyle::Uppercase) {
        for (size_t i = 0; i < words.size(); ++i) {
            std::string w = words[i];
            for (char& c : w) c = (char)std::toupper((unsigned char)c);
            result += w;
            if (i + 1 < words.size()) result += (useUnderscores ? "_" : " ");
        }
    } else if (style == NamingStyle::CamelCase) {
        // CamelCase has no spaces and no underscores
        for (const auto& w : words) {
            if (!w.empty()) {
                std::string capitalized = w;
                capitalized[0] = (char)std::toupper((unsigned char)capitalized[0]);
                for (size_t i = 1; i < capitalized.size(); ++i) {
                    capitalized[i] = (char)std::tolower((unsigned char)capitalized[i]);
                }
                result += capitalized;
            }
        }
        return result;
    } else { // TitleCase
        for (size_t i = 0; i < words.size(); ++i) {
            std::string capitalized = words[i];
            if (!capitalized.empty()) {
                capitalized[0] = (char)std::toupper((unsigned char)capitalized[0]);
                for (size_t j = 1; j < capitalized.size(); ++j) {
                    capitalized[j] = (char)std::tolower((unsigned char)capitalized[j]);
                }
            }
            result += capitalized;
            if (i + 1 < words.size()) result += (useUnderscores ? "_" : " ");
        }
    }

    return result;
}

void ProjectManager::CreateNodeOnDisk(const fs::path& parentPath, const FolderNode& node) {
    fs::path nodePath = parentPath / PathFromUtf8(node.name);
    if (node.type == NodeType::Folder) {
        fs::create_directories(nodePath);
        for (const auto& child : node.children) {
            CreateNodeOnDisk(nodePath, child);
        }
    } else {
        if (!fs::exists(nodePath.parent_path())) {
            fs::create_directories(nodePath.parent_path());
        }
        std::ofstream f(nodePath);
        f.close();
    }
}

bool ProjectManager::GenerateProject(const std::string& basePath,
                                     const std::string& id,
                                     const std::string& name,
                                     NamingStyle style,
                                     bool useUnderscores,
                                     const std::string& presetId,
                                     Project& outProject,
                                     std::string& errorMessage) {
    if (id.empty() || name.empty() || presetId.empty()) {
        errorMessage = "El ID, nombre y preset son requeridos.";
        return false;
    }

    std::string formattedName = FormatProjectName(name, style, useUnderscores);
    if (formattedName.empty()) {
        errorMessage = "El nombre formateado no es válido.";
        return false;
    }

    const Preset* preset = GetPresetById(presetId);
    if (!preset) {
        errorMessage = "El preset seleccionado no existe.";
        return false;
    }

    std::string actualBasePath = basePath.empty() ? "C:/Projects" : basePath;
    std::string rootFolderName = id + "_" + formattedName;
    fs::path baseDir = PathFromUtf8(actualBasePath);
    fs::path projectDir = baseDir / PathFromUtf8(rootFolderName);

    std::error_code ec;
    if (fs::exists(projectDir, ec)) {
        errorMessage = "Ya existe una carpeta con el mismo nombre en la ruta de destino.";
        return false;
    }

    try {
        fs::create_directories(projectDir, ec);
        if (ec) {
            errorMessage = "Error al crear directorio: " + ec.message();
            return false;
        }

        // Create structure from preset
        for (const auto& node : preset->structure) {
            if (node.type == NodeType::Folder && (node.name == "root" || preset->structure.size() == 1)) {
                for (const auto& child : node.children) {
                    CreateNodeOnDisk(projectDir, child);
                }
            } else {
                CreateNodeOnDisk(projectDir, node);
            }
        }

        // Create .fm_config.json with "pending" status
        fs::path configPath = projectDir / ".fm_config.json";
        int64_t now = UtilsWin32::GetEpochMillisecondsNow();
        json cfg;
        cfg["status"] = "pending";
        cfg["createdAt"] = now;

        std::ofstream cfgFile(configPath);
        cfgFile << cfg.dump(2);
        cfgFile.close();

        UtilsWin32::SetFileHidden(PathToUtf8(configPath), true);

        outProject.id = id;
        outProject.name = formattedName;
        outProject.path = PathToUtf8(projectDir);
        outProject.status = ProjectStatus::Pending;
        outProject.createdAt = now;
        outProject.presetId = presetId;

        // Insert at beginning of projects
        m_projects.insert(m_projects.begin(), outProject);
        SaveProjects();
        AddRecentPath(actualBasePath);

        return true;
    } catch (const std::exception& e) {
        errorMessage = std::string("Excepción al generar proyecto: ") + e.what();
        return false;
    }
}

std::vector<FolderNode> ProjectManager::BuildPreviewStructure(const std::string& presetId, const std::string& projectId, const std::string& formattedName) const {
    const Preset* preset = GetPresetById(presetId);
    if (!preset || formattedName.empty() || projectId.empty()) return {};

    std::vector<FolderNode> preview;
    FolderNode rootNode;
    rootNode.id = "root";
    rootNode.name = projectId + "_" + formattedName;
    rootNode.type = NodeType::Folder;

    for (const auto& node : preset->structure) {
        if (node.type == NodeType::Folder && (node.name == "root" || preset->structure.size() == 1)) {
            rootNode.children = node.children;
        } else {
            rootNode.children.push_back(node);
        }
    }

    preview.push_back(rootNode);
    return preview;
}

Preset* ProjectManager::GetPresetById(const std::string& id) {
    for (auto& p : m_presets) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

const Preset* ProjectManager::GetPresetById(const std::string& id) const {
    for (const auto& p : m_presets) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

void ProjectManager::AddPreset(const Preset& preset) {
    m_presets.push_back(preset);
    SavePresets();
}

void ProjectManager::RemovePreset(const std::string& id) {
    auto it = std::find_if(m_presets.begin(), m_presets.end(), [&](const Preset& p) {
        return p.id == id;
    });
    if (it != m_presets.end()) {
        m_presets.erase(it);
        SavePresets();
    }
}

bool ProjectManager::ExportPresets(const std::string& targetFilePath, std::string& errorMessage) {
    if (m_presets.empty()) {
        errorMessage = "No hay presets para exportar.";
        return false;
    }

    try {
        json j = json::array();
        for (const auto& p : m_presets) {
            j.push_back(p.toJson());
        }
        std::ofstream file(PathFromUtf8(targetFilePath));
        file << j.dump(2);
        return true;
    } catch (const std::exception& e) {
        errorMessage = e.what();
        return false;
    }
}

int ProjectManager::ImportPresets(const std::string& sourceFilePath, bool overwriteDuplicates, std::string& errorMessage) {
    try {
        std::ifstream file(PathFromUtf8(sourceFilePath));
        json j;
        file >> j;
        if (!j.is_array()) {
            errorMessage = "El archivo no contiene un array de presets válido.";
            return 0;
        }

        int count = 0;
        for (const auto& item : j) {
            Preset imported = Preset::fromJson(item);
            if (imported.name.empty()) continue;

            auto it = std::find_if(m_presets.begin(), m_presets.end(), [&](const Preset& p) {
                return p.name == imported.name;
            });

            if (it != m_presets.end()) {
                if (overwriteDuplicates) {
                    *it = imported;
                    count++;
                }
            } else {
                m_presets.push_back(imported);
                count++;
            }
        }

        SavePresets();
        return count;
    } catch (const std::exception& e) {
        errorMessage = e.what();
        return 0;
    }
}

void ProjectManager::AddRecentPath(const std::string& path) {
    if (path.empty()) return;
    auto it = std::find(m_recentPaths.begin(), m_recentPaths.end(), path);
    if (it != m_recentPaths.end()) {
        m_recentPaths.erase(it);
    }
    m_recentPaths.insert(m_recentPaths.begin(), path);
    if (m_recentPaths.size() > 5) {
        m_recentPaths.resize(5);
    }
    SavePreferences();
}

void ProjectManager::RemoveRecentPath(const std::string& path) {
    auto it = std::find(m_recentPaths.begin(), m_recentPaths.end(), path);
    if (it != m_recentPaths.end()) {
        m_recentPaths.erase(it);
        SavePreferences();
    }
}
