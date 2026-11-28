#pragma once

#include <windows.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <random>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <chrono>

namespace UtilsWin32 {

inline std::wstring Utf8ToUtf16(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    if (size <= 0) return L"";
    std::wstring wstr(size - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
    return wstr;
}

inline std::string Utf16ToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    if (size <= 0) return "";
    std::string str(size - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &str[0], size, NULL, NULL);
    return str;
}

inline bool SelectFolderDialog(HWND parentHwnd, std::string& outPath) {
    bool success = false;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    bool coInitialized = SUCCEEDED(hr);

    IFileOpenDialog* pFileOpen = nullptr;
    hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
    if (SUCCEEDED(hr)) {
        DWORD dwOptions;
        if (SUCCEEDED(pFileOpen->GetOptions(&dwOptions))) {
            pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        }

        pFileOpen->SetTitle(L"Seleccionar Carpeta");

        if (SUCCEEDED(pFileOpen->Show(parentHwnd))) {
            IShellItem* pItem = nullptr;
            if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                PWSTR pszFilePath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                    outPath = Utf16ToUtf8(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    success = true;
                }
                pItem->Release();
            }
        }
        pFileOpen->Release();
    }

    if (coInitialized) {
        CoUninitialize();
    }
    return success;
}

inline bool OpenFileDialog(HWND parentHwnd, const wchar_t* filterName, const wchar_t* filterSpec, std::string& outPath, const std::string& initialDir = "") {
    bool success = false;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    bool coInitialized = SUCCEEDED(hr);

    IFileOpenDialog* pFileOpen = nullptr;
    hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
    if (SUCCEEDED(hr)) {
        COMDLG_FILTERSPEC rgSpec[] = { { filterName, filterSpec } };
        pFileOpen->SetFileTypes(1, rgSpec);
        pFileOpen->SetTitle(L"Abrir Archivo");

        if (!initialDir.empty()) {
            IShellItem* pFolder = nullptr;
            std::wstring wInitialDir = Utf8ToUtf16(initialDir);
            if (SUCCEEDED(SHCreateItemFromParsingName(wInitialDir.c_str(), NULL, IID_PPV_ARGS(&pFolder)))) {
                pFileOpen->SetDefaultFolder(pFolder);
                pFileOpen->SetFolder(pFolder);
                pFolder->Release();
            }
        }

        if (SUCCEEDED(pFileOpen->Show(parentHwnd))) {
            IShellItem* pItem = nullptr;
            if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                PWSTR pszFilePath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                    outPath = Utf16ToUtf8(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    success = true;
                }
                pItem->Release();
            }
        }
        pFileOpen->Release();
    }

    if (coInitialized) CoUninitialize();
    return success;
}

inline bool SaveFileDialog(HWND parentHwnd, const wchar_t* defaultName, const wchar_t* filterName, const wchar_t* filterSpec, std::string& outPath) {
    bool success = false;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    bool coInitialized = SUCCEEDED(hr);

    IFileSaveDialog* pFileSave = nullptr;
    hr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL, IID_IFileSaveDialog, reinterpret_cast<void**>(&pFileSave));
    if (SUCCEEDED(hr)) {
        COMDLG_FILTERSPEC rgSpec[] = { { filterName, filterSpec } };
        pFileSave->SetFileTypes(1, rgSpec);
        pFileSave->SetDefaultExtension(L"json");
        pFileSave->SetFileName(defaultName);
        pFileSave->SetTitle(L"Guardar Archivo");

        if (SUCCEEDED(pFileSave->Show(parentHwnd))) {
            IShellItem* pItem = nullptr;
            if (SUCCEEDED(pFileSave->GetResult(&pItem))) {
                PWSTR pszFilePath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                    outPath = Utf16ToUtf8(pszFilePath);
                    CoTaskMemFree(pszFilePath);
                    success = true;
                }
                pItem->Release();
            }
        }
        pFileSave->Release();
    }

    if (coInitialized) CoUninitialize();
    return success;
}

inline void OpenFolderInExplorer(const std::string& path) {
    std::wstring wpath = Utf8ToUtf16(path);
    ShellExecuteW(NULL, L"open", wpath.c_str(), NULL, NULL, SW_SHOWNORMAL);
}

inline bool SetFileHidden(const std::string& filePath, bool hidden) {
    std::wstring wpath = Utf8ToUtf16(filePath);
    DWORD attrs = GetFileAttributesW(wpath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) return false;

    if (hidden) {
        attrs |= FILE_ATTRIBUTE_HIDDEN;
    } else {
        attrs &= ~FILE_ATTRIBUTE_HIDDEN;
    }

    return SetFileAttributesW(wpath.c_str(), attrs) != 0;
}

inline int64_t GetEpochMillisecondsNow() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}

inline std::string FormatEpochDate(int64_t epochMs) {
    if (epochMs <= 0) return "-";
    std::time_t t = static_cast<std::time_t>(epochMs / 1000);
    std::tm tmVal;
    localtime_s(&tmVal, &t);
    char buf[64];
    std::strftime(buf, sizeof(buf), "%d/%m/%Y", &tmVal);
    return std::string(buf);
}

inline std::string GenerateUuid() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;

    uint64_t ab = dis(gen);
    uint64_t cd = dis(gen);

    // Set version to 4
    ab = (ab & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
    // Set variant to RFC 4122
    cd = (cd & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;

    std::stringstream ss;
    ss << std::hex << std::setfill('0')
       << std::setw(8) << (ab >> 32) << "-"
       << std::setw(4) << ((ab >> 16) & 0xFFFF) << "-"
       << std::setw(4) << (ab & 0xFFFF) << "-"
       << std::setw(4) << (cd >> 48) << "-"
       << std::setw(12) << (cd & 0xFFFFFFFFFFFFULL);
    return ss.str();
}

inline std::filesystem::path GetDataDirectory() {
    // Check if running portably: exe dir has FolderManager_Data or .portable file
    wchar_t exePathBuf[MAX_PATH];
    GetModuleFileNameW(NULL, exePathBuf, MAX_PATH);
    std::filesystem::path exeDir = std::filesystem::path(exePathBuf).parent_path();
    
    std::filesystem::path portableDir = exeDir / "FolderManager_Data";
    if (std::filesystem::exists(portableDir) || std::filesystem::exists(exeDir / ".portable")) {
        std::filesystem::create_directories(portableDir);
        return portableDir;
    }

    // Default to %APPDATA%/FolderManager
    const char* appData = getenv("APPDATA");
    if (appData) {
        std::filesystem::path appDir = std::filesystem::path(appData) / "FolderManager";
        std::filesystem::create_directories(appDir);
        return appDir;
    }

    // Fallback to exe directory
    return exeDir;
}

} // namespace UtilsWin32
