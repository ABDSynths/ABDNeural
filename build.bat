@echo off
setlocal enabledelayedexpansion

REM ============================================================================
REM  ABDNeural (NEURONiK) - Compilacion Release (WebView2 / JUCE-free)
REM
REM  Uso:  build.bat            -> WebUI + dry (CLAP, VST3, VST2, Standalone) + ctest
REM        build.bat tests      -> solo WebUI tests + ctest en build-dry
REM        build.bat nopause    -> sin pausa final (para automatizacion)
REM ============================================================================

if not "%~1"=="--internal-log" (
    powershell -NoProfile -Command "& cmd /c '\"%~f0\" --internal-log %*' 2>&1 | Tee-Object -Variable out; $out | Out-File -FilePath 'build-last-run.log' -Encoding utf8; exit $LASTEXITCODE"
    exit /b !ERRORLEVEL!
)

set "NOPAUSE=0"
set "TESTS_ONLY=0"
set "BUILD_DIR=build-dry"
set "EXIT_CODE=0"

for %%A in (%*) do (
    if /I "%%A"=="--internal-log" (
        rem bandera del envoltorio de log: ignorar
    ) else if /I "%%A"=="nopause" (
        set "NOPAUSE=1"
    ) else if /I "%%A"=="tests" (
        set "TESTS_ONLY=1"
    )
)

cd /d "%~dp0"

echo === Sesion: %DATE% %TIME% ===
echo =======================================================
echo   ABDNeural (NEURONiK) - Release WebView2 (sin JUCE)
echo   Directorio de build: %BUILD_DIR%
echo =======================================================
echo.

if "%TESTS_ONLY%"=="1" goto :tests

echo [1/4] Verificando enlaces del workspace (@abdsynths/shared, @abdsynths/midi-keyb)...
call "%~dp0Scripts\junctions-workspace.bat"
if !ERRORLEVEL! neq 0 (
    echo [ERROR] Los enlaces del workspace no resuelven.
    set "EXIT_CODE=1"
    goto :finish
)

echo.
echo [2/4] Exportando WebUI (WebUI\dist)...
if not exist "WebUI\node_modules" (
    echo [ERROR] WebUI\node_modules no existe. Ejecuta: cd WebUI ^&^& pnpm install
    set "EXIT_CODE=1"
    goto :finish
)
pushd WebUI
call npm run build
if !ERRORLEVEL! neq 0 (
    popd
    echo [ERROR] Fallo al construir WebUI\dist.
    set "EXIT_CODE=1"
    goto :finish
)
popd

echo.
echo [3/4] Configurando y compilando dry (CLAP, VST3, VST2, Standalone)...
powershell -NoProfile -Command "Stop-Process -Name 'NEURONiK' -Force -ErrorAction SilentlyContinue"

if not exist "%BUILD_DIR%\CMakeCache.txt" (
    cmake -S dry -B "%BUILD_DIR%" -G "Visual Studio 18 2026" -A x64
    if !ERRORLEVEL! neq 0 (
        echo [ERROR] Fallo en la configuracion CMake de dry/.
        set "EXIT_CODE=1"
        goto :finish
    )
)

cmake --build "%BUILD_DIR%" --config Release --target NEURONiK_CLAP NEURONiK_VST3 NEURONiK_VST2 NEURONiK_Standalone NEURONiK_DrySelftest NEURONiK_DryHarness -j 4
if !ERRORLEVEL! neq 0 (
    echo [ERROR] Fallo en la compilacion de build-dry.
    set "EXIT_CODE=1"
    goto :finish
)

:tests
echo.
echo [4/4] Ejecutando ctest en %BUILD_DIR%...
ctest --test-dir "%BUILD_DIR%" -C Release --output-on-failure
if !ERRORLEVEL! neq 0 (
    echo [ERROR] Fallo en ctest de %BUILD_DIR%.
    set "EXIT_CODE=1"
    goto :finish
)

echo.
echo =======================================================
echo  [EXITO] Compilacion y pruebas completadas (WebView2).
echo =======================================================
echo  CLAP:       %BUILD_DIR%\Release\NEURONiK.clap
echo  VST3:       %BUILD_DIR%\Release\NEURONiK.vst3
echo  VST2:       %BUILD_DIR%\Release\NEURONiK.dll
echo  Standalone: %BUILD_DIR%\Release\NEURONiK.exe

:finish
echo.
if "%NOPAUSE%"=="1" exit /b %EXIT_CODE%
pause
exit /b %EXIT_CODE%
