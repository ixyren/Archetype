#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>
#include <algorithm>
#include "include/json.hpp"

using json = nlohmann::json;

enum class NodeType {
    Folder,
    File
};

struct FolderNode {
    std::string id;
    std::string name;
    NodeType type = NodeType::Folder;
    std::vector<FolderNode> children;

    json toJson() const {
        json j;
        j["id"] = id;
        j["name"] = name;
        j["type"] = (type == NodeType::Folder) ? "folder" : "file";
        if (type == NodeType::Folder) {
            json ch = json::array();
            for (const auto& child : children) {
                ch.push_back(child.toJson());
            }
            j["children"] = ch;
        }
        return j;
    }

    static FolderNode fromJson(const json& j) {
        FolderNode node;
        node.id = j.value("id", "");
        node.name = j.value("name", "");
        std::string t = j.value("type", "folder");
        node.type = (t == "file") ? NodeType::File : NodeType::Folder;
        if (j.contains("children") && j["children"].is_array()) {
            for (const auto& childJson : j["children"]) {
                node.children.push_back(FolderNode::fromJson(childJson));
            }
        }
        return node;
    }
};

struct Preset {
    std::string id;
    std::string name;
    std::vector<FolderNode> structure;

    json toJson() const {
        json j;
        j["id"] = id;
        j["name"] = name;
        json st = json::array();
        for (const auto& node : structure) {
            st.push_back(node.toJson());
        }
        j["structure"] = st;
        return j;
    }

    static Preset fromJson(const json& j) {
        Preset p;
        p.id = j.value("id", "");
        p.name = j.value("name", "");
        if (j.contains("structure") && j["structure"].is_array()) {
            for (const auto& nodeJson : j["structure"]) {
                p.structure.push_back(FolderNode::fromJson(nodeJson));
            }
        }
        return p;
    }
};

enum class ProjectStatus {
    Pending,    // "pending"
    Completed,  // "completed"
    Failed,     // "failed"
    Document    // "document"
};

inline std::string projectStatusToString(ProjectStatus s) {
    switch (s) {
        case ProjectStatus::Pending: return "pending";
        case ProjectStatus::Completed: return "completed";
        case ProjectStatus::Failed: return "failed";
        case ProjectStatus::Document: default: return "document";
    }
}

inline ProjectStatus projectStatusFromString(const std::string& str) {
    if (str == "pending") return ProjectStatus::Pending;
    if (str == "completed") return ProjectStatus::Completed;
    if (str == "failed") return ProjectStatus::Failed;
    return ProjectStatus::Document;
}

inline const char* projectStatusLabel(ProjectStatus s) {
    switch (s) {
        case ProjectStatus::Pending: return "Pendiente";
        case ProjectStatus::Completed: return "Completo";
        case ProjectStatus::Failed: return "Fallido";
        case ProjectStatus::Document: default: return "Documento";
    }
}

struct Project {
    std::string id;        // 5 digits, e.g. "00001"
    std::string name;      // Project name, e.g. "Mi Proyecto"
    std::string path;      // Full path on disk
    ProjectStatus status = ProjectStatus::Document;
    int64_t createdAt = 0; // Epoch milliseconds
    std::string presetId;
    std::string resultFilePath;

    json toJson() const {
        json j;
        j["id"] = id;
        j["name"] = name;
        j["path"] = path;
        j["status"] = projectStatusToString(status);
        j["createdAt"] = createdAt;
        j["presetId"] = presetId;
        j["resultFilePath"] = resultFilePath;
        return j;
    }

    static Project fromJson(const json& j) {
        Project p;
        p.id = j.value("id", "");
        p.name = j.value("name", "");
        p.path = j.value("path", "");
        p.status = projectStatusFromString(j.value("status", "document"));
        if (j.contains("createdAt")) {
            if (j["createdAt"].is_number()) {
                p.createdAt = j["createdAt"].get<int64_t>();
            } else {
            }
        }
        p.presetId = j.value("presetId", "");
        p.resultFilePath = j.value("resultFilePath", "");
        return p;
    }
};

enum class ThemeMode {
    OceanBlue = 0,   // Océano Azul (Material You Dark Blue)
    Amethyst = 1,    // Amatista (Deep Violet)
    Emerald = 2,     // Esmeralda (Forest Mint)
    Sunset = 3,      // Atardecer (Warm Obsidian / Amber)
    Rose = 4,        // Rosa Neón (Plum / Rose)
    MinimalMono = 5  // Monocromo (Zinc-950 / Silver)
};
constexpr int ThemeModeCount = 6;

enum class NamingStyle {
    Lowercase = 0,
    Uppercase = 1,
    CamelCase = 2,
    TitleCase = 3,
    None = 4
};

struct ToastNotification {
    uint32_t id = 0;
    std::string message;
    std::string type; // "success", "error", "info"
    float timer = 0.0f; // seconds remaining
    bool active = false;
};
