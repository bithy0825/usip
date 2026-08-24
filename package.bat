@echo off
rem ==============================================================================
rem package.bat - usip Release package: build + copy the self-contained runtime
rem               directory into the given folder (xcopy-deployable to another PC)
rem
rem Usage:   package.bat [target-folder]
rem          default target: <repo>\dist\usip-release
rem
rem Notes:   building needs the MSVC toolchain; if cl is not on PATH, the script
rem          tries to activate the latest VS environment via vswhere.
rem          Robocopy is additive: reusing an old target folder keeps stale files
rem          in it - point at a fresh folder for a clean package.
rem ==============================================================================
setlocal

set "REPO=%~dp0"
set "REPO=%REPO:~0,-1%"
set "BUILD_DIR=%REPO%\build\ninja"
set "SRC_DIR=%BUILD_DIR%\bin\Release"

if "%~1"=="" (set "DST=%REPO%\dist\usip-release") else (set "DST=%~f1")

echo [package] repo   : %REPO%
echo [package] source : %SRC_DIR%
echo [package] target : %DST%

rem ---- 1. build Release (incremental; up-to-date build returns in seconds) ----
where cl >nul 2>nul
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "%VSWHERE%" (
        for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -property installationPath`) do (
            echo [package] activating MSVC env: %%i
            call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
        )
    )
)

cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
    echo [package] BUILD FAILED
    exit /b 1
)

if not exist "%SRC_DIR%\usip.exe" (
    echo [package] usip.exe missing in %SRC_DIR%
    exit /b 1
)

rem ---- 2. copy runtime package (exclude debug CRT / logs / local config) ------
if not exist "%DST%" mkdir "%DST%"
robocopy "%SRC_DIR%" "%DST%" /E /NFL /NDL /NP ^
    /XD logs ^
    /XF config.toml colormap_selftest.exe *.pdb ^
        concrt140d.dll msvcp140d.dll msvcp140_1d.dll msvcp140_2d.dll ^
        msvcp140d_atomic_wait.dll msvcp140d_codecvt_ids.dll ^
        vcruntime140d.dll vcruntime140_1d.dll

rem robocopy exit codes: 0-7 = success, >=8 = failure
if errorlevel 8 (
    echo [package] COPY FAILED
    exit /b 1
)

if not exist "%DST%\usip.exe" (
    echo [package] COPY FAILED: usip.exe missing in target
    exit /b 1
)

echo [package] OK - run "%DST%\usip.exe" (config.toml auto-generates on first start)
exit /b 0
