@echo off
setlocal enabledelayedexpansion

set "DAWN_PIN=088a8d00efd1c70b58c549d355401d115904b648"
if not "%~1"=="" (
    set "COMMIT=%~1"
) else (
    set "COMMIT=%DAWN_PIN%"
)

set "REPO=%~dp0.."
for %%I in ("%REPO%") do set "REPO=%%~fI"

set "SRC=%REPO%\thirdparty\dawn"
set "BUILD=%REPO%\out\dawn-build"
set "INSTALL=%REPO%\out\dawn-install"

if not defined DAWN_BUILD_TYPE set "DAWN_BUILD_TYPE=Release"
if not defined DAWN_JOBS set "DAWN_JOBS=%NUMBER_OF_PROCESSORS%"

set "VS_CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%VS_CMAKE%" (
    set "CMAKE_EXE=%VS_CMAKE%"
) else (
    set "CMAKE_EXE=cmake"
)

if not exist "%SRC%\.git" (
    git init -q "%SRC%"
    git -C "%SRC%" remote add origin https://dawn.googlesource.com/dawn
)

set "HEAD_REV="
for /f "delims=" %%H in ('git -C "%SRC%" rev-parse -q --verify HEAD 2^>nul') do set "HEAD_REV=%%H"
if not "%HEAD_REV%"=="%COMMIT%" (
    echo Fetching Dawn %COMMIT%
    git -C "%SRC%" fetch -q --depth 1 origin "%COMMIT%"
    if errorlevel 1 goto EOF
    git -C "%SRC%" checkout -q --detach FETCH_HEAD
    if errorlevel 1 goto EOF
)

for /f "delims=" %%L in ('git -C "%SRC%" log -1 --format^="%%h %%cs %%s"') do echo Dawn at %%L

"%CMAKE_EXE%" -S "%SRC%" -B "%BUILD%" -G Ninja ^
  -DCMAKE_BUILD_TYPE="%DAWN_BUILD_TYPE%" ^
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ ^
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON ^
  -DDAWN_FETCH_DEPENDENCIES=ON -DDAWN_ENABLE_INSTALL=ON ^
  -DDAWN_BUILD_SAMPLES=OFF -DDAWN_BUILD_TESTS=OFF -DTINT_BUILD_TESTS=OFF ^
  -DDAWN_BUILD_PROTOBUF=OFF -DDAWN_USE_GLFW=OFF ^
  -DDAWN_ENABLE_D3D11=OFF -DDAWN_ENABLE_D3D12=OFF -DDAWN_ENABLE_NULL=OFF ^
  -DDAWN_ENABLE_DESKTOP_GL=OFF -DDAWN_ENABLE_OPENGLES=OFF ^
  -DDAWN_ENABLE_VULKAN=ON ^
  -DTINT_BUILD_SPV_READER=ON -DTINT_BUILD_CMD_TOOLS=ON
if errorlevel 1 goto EOF

"%CMAKE_EXE%" --build "%BUILD%" -j "%DAWN_JOBS%"
if errorlevel 1 goto EOF

"%CMAKE_EXE%" --install "%BUILD%" --prefix "%INSTALL%"
if errorlevel 1 goto EOF

echo Dawn installed to %INSTALL%