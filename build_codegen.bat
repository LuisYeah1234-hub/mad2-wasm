@echo off
setlocal enabledelayedexpansion

set "ROOT_DIR=%~dp0"
if "%ROOT_DIR:~-1%"=="\" set "ROOT_DIR=%ROOT_DIR:~0,-1%"

set "SDK_DIR=%ROOT_DIR%\sdk"
set "BUILD_DIR=%SDK_DIR%\build-win"
set "JOBS=%NUMBER_OF_PROCESSORS%"

if not defined VCINSTALLDIR (
    echo [Tip] For best results, run this script from "x64 Native Tools Command Prompt for VS"
    echo       so MSVC build tools, Ninja, and LLVM Clang are automatically configured.
    echo.
)

if not exist "%SDK_DIR%\CMakeLists.txt" (
    echo Error: sdk submodule not found at "%SDK_DIR%".
    echo Run: git submodule update --init sdk
    goto :done
)

REM Prefer standalone Windows CMake, then Visual Studio CMake
if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
) else (
    set "CMAKE_EXE=cmake"
)

REM Find Clang (PATH first, then Visual Studio 2022 bundled LLVM)
where clang++ >nul 2>&1
if not errorlevel 1 (
    set "C_COMPILER=clang"
    set "CXX_COMPILER=clang++"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\Llvm\x64\bin\clang++.exe" (
    set "C_COMPILER=C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin/clang.exe"
    set "CXX_COMPILER=C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin/clang++.exe"
) else (
    echo Error: LLVM Clang not found.
    echo Please run from "x64 Native Tools Command Prompt for VS" with the C++ Clang tools component installed.
    goto :done
)

REM Resolve Windows symlink stubs in libmspack if present
if exist "%SDK_DIR%\thirdparty\libmspack\libmspack\mspack" (
    copy /b /y "%SDK_DIR%\thirdparty\libmspack\libmspack\mspack\*.*" "%SDK_DIR%\thirdparty\libmspack\cabextract\mspack\" >nul
)

echo ============================================================
echo  Building ReXGlue Codegen Tool (rexglue.exe)
echo ============================================================

if not exist "%BUILD_DIR%\build.ninja" (
    "%CMAKE_EXE%" -S "%SDK_DIR%" -B "%BUILD_DIR%" -G Ninja ^
      -DCMAKE_BUILD_TYPE=Release ^
      -DCMAKE_C_COMPILER="%C_COMPILER%" ^
      -DCMAKE_CXX_COMPILER="%CXX_COMPILER%" ^
      -DCMAKE_C_FLAGS="-march=native" ^
      -DCMAKE_CXX_FLAGS="-march=native"
    if errorlevel 1 goto :done
)

"%CMAKE_EXE%" --build "%BUILD_DIR%" --target rexglue -j "%JOBS%"
if errorlevel 1 goto :done

set "REXGLUE_EXE=%SDK_DIR%\out\win-amd64\rexglue.exe"
echo ============================================================
echo  Built: %REXGLUE_EXE%
echo ============================================================

if not exist "%ROOT_DIR%\assets\default.xex" goto :placefiles

echo ==^> Running codegen on mad2_manifest.toml...
"%REXGLUE_EXE%" codegen "%ROOT_DIR%\mad2_manifest.toml"
if not errorlevel 1 goto :done

:placefiles
echo Place your game files in "%ROOT_DIR%\assets\" and run:
echo   "%REXGLUE_EXE%" codegen mad2_manifest.toml

:done
echo %cmdcmdline% | find /i "/c" >nul && pause
