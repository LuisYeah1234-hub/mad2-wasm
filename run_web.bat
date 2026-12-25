@echo off
setlocal enabledelayedexpansion

set "ROOT_DIR=%~dp0"
if "%ROOT_DIR:~-1%"=="\" set "ROOT_DIR=%ROOT_DIR:~0,-1%"

set "WEB_PORT=8091"
set "WEB_ASSETS=1"
set "QUERY="

:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="--port" (
    set "WEB_PORT=%~2"
    shift
    shift
    goto :parse_args
)
if /i "%~1"=="--no-assets" (
    set "WEB_ASSETS=0"
    shift
    goto :parse_args
)
set "ARG=%~1"
if "%ARG:~0,2%"=="--" (
    set "PARAM=%ARG:~2%"
    set "NEXT=%~2"
    if not "!NEXT!"=="" if not "!NEXT:~0,2!"=="--" (
        set "PARAM=!PARAM!=!NEXT!"
        shift
    )
    if defined QUERY (
        set "QUERY=!QUERY!&!PARAM!"
    ) else (
        set "QUERY=!PARAM!"
    )
) else (
    echo Error: arguments must start with -- (got '%~1'^).
    exit /b 1
)
shift
goto :parse_args
:args_done

set "WEB_DIR=%ROOT_DIR%\out\build\web-wasm32-release\web"
if not exist "%WEB_DIR%\mad2.wasm" (
    if exist "%ROOT_DIR%\out\build\web-wasm64-release\web\mad2.wasm" (
        set "WEB_DIR=%ROOT_DIR%\out\build\web-wasm64-release\web"
    )
)

if not exist "%WEB_DIR%\mad2.html" (
    echo Error: web build not found in "%WEB_DIR%". Run build_web.bat first.
    exit /b 1
)

set "URL=http://127.0.0.1:%WEB_PORT%/mad2.html"
if defined QUERY set "URL=!URL!?!QUERY!"

echo ============================================================
echo  WebAssembly version of the game is at:
echo    !URL!
echo ============================================================

if "%WEB_ASSETS%"=="1" if exist "%ROOT_DIR%\assets\default.xex" (
    python3 "%ROOT_DIR%\tools\web\serve.py" "%WEB_DIR%" --port %WEB_PORT% --assets "%ROOT_DIR%\assets"
    exit /b %errorlevel%
)

python3 "%ROOT_DIR%\tools\web\serve.py" "%WEB_DIR%" --port %WEB_PORT%
exit /b %errorlevel%
