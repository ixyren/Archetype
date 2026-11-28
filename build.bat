@echo off
setlocal enabledelayedexpansion
title Building Folder Manager C++

echo ========================================================
echo   Building Folder Manager (Native C++ / DirectX 11)
echo ========================================================

set CLANG_BIN=C:\Users\Javier\AppData\Local\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\llvm-mingw-20260616-ucrt-x86_64\bin
set CLANG=%CLANG_BIN%\clang++.exe
set WINDRES=%CLANG_BIN%\llvm-windres.exe

if not exist "%CLANG%" (
    echo [ERROR] Compiler not found at %CLANG%
    pause
    exit /b 1
)

echo [1/4] Compiling Windows Resources...
"%WINDRES%" "src-cpp\resource.rc" -O coff -o "src-cpp\resource.res"
if errorlevel 1 goto error

echo [2/4] Compiling ImGui components...
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui.o"
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui_draw.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui_draw.o"
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui_tables.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui_tables.o"
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui_widgets.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui_widgets.o"
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui_impl_win32.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui_impl_win32.o"
"%CLANG%" -std=c++20 -O2 -c "src-cpp\imgui\imgui_impl_dx11.cpp" -I "src-cpp\imgui" -o "src-cpp\imgui\imgui_impl_dx11.o"
if errorlevel 1 goto error

echo [3/4] Compiling Application Core...
"%CLANG%" -std=c++20 -O2 -c "src-cpp\project_manager.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\project_manager.o"
if errorlevel 1 goto error
"%CLANG%" -std=c++20 -O2 -c "src-cpp\app_ui.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\app_ui.o"
if errorlevel 1 goto error
"%CLANG%" -std=c++20 -O2 -c "src-cpp\main.cpp" -I "src-cpp" -I "src-cpp\include" -I "src-cpp\imgui" -o "src-cpp\main.o"
if errorlevel 1 goto error

echo [4/4] Linking Standalone Archetype.exe...
"%CLANG%" -O2 -mwindows -static src-cpp\main.o src-cpp\app_ui.o src-cpp\project_manager.o src-cpp\resource.res src-cpp\imgui\*.o -ld3d11 -ld3dcompiler -ldxgi -ldwmapi -lole32 -lshell32 -luxtheme -luuid -o "Archetype.exe"
if errorlevel 1 goto error

echo.
echo ========================================================
echo   BUILD SUCCESSFUL: Archetype.exe
echo ========================================================
goto end

:error
echo.
echo [ERROR] Build failed. Please check error output.
pause
exit /b 1

:end
