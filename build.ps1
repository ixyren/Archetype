$ErrorActionPreference = "Stop"

Write-Host "========================================================" -ForegroundColor Cyan
Write-Host "  Building Folder Manager (Native C++ / DirectX 11)" -ForegroundColor Cyan
Write-Host "========================================================" -ForegroundColor Cyan

$clangBin = "C:\Users\Javier\AppData\Local\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\llvm-mingw-20260616-ucrt-x86_64\bin"
$clang = "$clangBin\clang++.exe"
$windres = "$clangBin\llvm-windres.exe"

if (-not (Test-Path $clang)) {
    # Try looking in PATH
    $cmd = Get-Command clang++ -ErrorAction SilentlyContinue
    if ($cmd) {
        $clang = $cmd.Source
        $windres = (Get-Command llvm-windres -ErrorAction SilentlyContinue).Source
    } else {
        Write-Error "Compiler clang++ not found!"
        exit 1
    }
}

Write-Host "[1/4] Compiling Windows Resources..." -ForegroundColor Yellow
& $windres "src-cpp\resource.rc" -O coff -o "src-cpp\resource.res"

Write-Host "[2/4] Compiling ImGui components..." -ForegroundColor Yellow
$imguiFiles = @("imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp", "imgui_impl_win32.cpp", "imgui_impl_dx11.cpp")
foreach ($f in $imguiFiles) {
    $obj = "src-cpp\imgui\" + $f.Replace('.cpp', '.o')
    if (-not (Test-Path $obj) -or ((Get-Item "src-cpp\imgui\$f").LastWriteTime -gt (Get-Item $obj).LastWriteTime)) {
        & $clang -std=c++20 -O2 -c "src-cpp\imgui\$f" -I "src-cpp\imgui" -o $obj
    }
}

Write-Host "[3/4] Compiling Application Core..." -ForegroundColor Yellow
& $clang -std=c++20 -O2 -c "src-cpp\project_manager.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\project_manager.o"
& $clang -std=c++20 -O2 -c "src-cpp\app_ui.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\app_ui.o"
& $clang -std=c++20 -O2 -c "src-cpp\main.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\main.o"

Write-Host "[4/4] Linking Standalone FolderManager.exe..." -ForegroundColor Yellow
$objs = @(
    "src-cpp\main.o",
    "src-cpp\app_ui.o",
    "src-cpp\project_manager.o",
    "src-cpp\resource.res",
    "src-cpp\imgui\imgui.o",
    "src-cpp\imgui\imgui_draw.o",
    "src-cpp\imgui\imgui_tables.o",
    "src-cpp\imgui\imgui_widgets.o",
    "src-cpp\imgui\imgui_impl_win32.o",
    "src-cpp\imgui\imgui_impl_dx11.o"
)
& $clang -O2 -mwindows $objs -ld3d11 -ld3dcompiler -ldxgi -ldwmapi -lole32 -lshell32 -luxtheme -luuid -o "FolderManager.exe"

$exe = Get-Item "FolderManager.exe"
Write-Host ""
Write-Host "========================================================" -ForegroundColor Green
Write-Host "  BUILD SUCCESSFUL: $($exe.Name) ($([math]::Round($exe.Length / 1MB, 2)) MB)" -ForegroundColor Green
Write-Host "========================================================" -ForegroundColor Green
