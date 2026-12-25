@echo off
setlocal enabledelayedexpansion

set "ROOT_DIR=%~dp0"
if "%ROOT_DIR:~-1%"=="\" set "ROOT_DIR=%ROOT_DIR:~0,-1%"

REM -----------------------------------------------------------------------------
REM Defaults (configured for mad2_wasm.cmake)
REM -----------------------------------------------------------------------------
set "ARCH=wasm64"
set "WASM32_FLAG=-DMAD2_WASM32=OFF"
set "TARGET=mad2"
set "DO_CLEAN=0"
set "JOBS=%NUMBER_OF_PROCESSORS%"
set "CMAKE_EXTRA_ARGS="

if not defined EMSDK_DIR (
    if defined EMSDK (
        set "EMSDK_DIR=%EMSDK%"
    ) else (
        set "EMSDK_DIR=C:\emsdk"
    )
)

REM Prefer native Windows CMake over MSYS2 CMake to avoid POSIX path issues
if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
) else (
    set "CMAKE_EXE=cmake"
)

REM -----------------------------------------------------------------------------
REM Parse Arguments (--clean, --wasm32, --wasm64, -j N, -D...)
REM -----------------------------------------------------------------------------
:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="--clean" (
    set "DO_CLEAN=1"
    shift
    goto :parse_args
)
if /i "%~1"=="--wasm32" (
    set "ARCH=wasm32"
    set "WASM32_FLAG=-DMAD2_WASM32=ON"
    shift
    goto :parse_args
)
if /i "%~1"=="--wasm64" (
    set "ARCH=wasm64"
    set "WASM32_FLAG=-DMAD2_WASM32=OFF"
    shift
    goto :parse_args
)
if /i "%~1"=="-j" (
    set "JOBS=%~2"
    shift
    shift
    goto :parse_args
)
if /i "%~1"=="--target" (
    set "TARGET=%~2"
    shift
    shift
    goto :parse_args
)
set "CMAKE_EXTRA_ARGS=%CMAKE_EXTRA_ARGS% %1"
shift
goto :parse_args
:args_done

set "BUILD_DIR=%ROOT_DIR%\out\build\web-%ARCH%-release"

REM -----------------------------------------------------------------------------
REM Check Generated Code & Activate Emscripten
REM -----------------------------------------------------------------------------
if not exist "%ROOT_DIR%\generated\sources.cmake" if not exist "%ROOT_DIR%\generated\default\sources.cmake" (
    echo ============================================================
    echo Error: generated code is missing.
    echo Run the native Windows build once first so codegen generates
    echo the C++ files from default.xex.
    echo ============================================================
    exit /b 1
)

where emcmake >nul 2>&1
if errorlevel 1 (
    if not exist "%EMSDK_DIR%\emsdk_env.bat" (
        echo Error: Emscripten not found at "%EMSDK_DIR%\emsdk_env.bat".
        echo Set EMSDK_DIR or run emsdk_env.bat before running build_web.bat.
        exit /b 1
    )
    call "%EMSDK_DIR%\emsdk_env.bat" >nul 2>&1
)

if "%DO_CLEAN%"=="1" (
    echo ==^> Cleaning build directory: %BUILD_DIR%
    if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
)

echo ============================================================
echo  Building WebAssembly Target (%TARGET%) via mad2_wasm.cmake
echo  Arch:      %ARCH%
echo  Build dir: %BUILD_DIR%
echo  Jobs:      %JOBS%
echo ============================================================

if not exist "%BUILD_DIR%\build.ninja" (
    echo ==^> Configuring...
    call emcmake "%CMAKE_EXE%" -S "%ROOT_DIR%" -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAD2_WEB=ON %WASM32_FLAG% %CMAKE_EXTRA_ARGS% -DREXSDK_DIR="sdk"
    if errorlevel 1 exit /b 1
) else if not "%CMAKE_EXTRA_ARGS%"=="" (
    echo ==^> Reconfiguring with extra args...
    call emcmake "%CMAKE_EXE%" -S "%ROOT_DIR%" -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAD2_WEB=ON %WASM32_FLAG% %CMAKE_EXTRA_ARGS% -DREXSDK_DIR="sdk"
    if errorlevel 1 exit /b 1
)

echo ==^> Compiling...
"%CMAKE_EXE%" --build "%BUILD_DIR%" -j "%JOBS%" --target "%TARGET%"
if errorlevel 1 exit /b 1

echo ============================================================
echo  Web build complete!
echo  Output: %BUILD_DIR%\web\
echo ============================================================
