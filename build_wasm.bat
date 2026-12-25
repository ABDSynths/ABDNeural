@echo off
setlocal

REM ABDNeural - Compilacion WASM C++20 Zero-JUCE (emcmake + Ninja + sync-wasm)
cd /d "%~dp0"

if exist "D:\desarrollos\cmake\bin\cmake.exe" set "PATH=D:\desarrollos\cmake\bin;%PATH%"

where emcmake >nul 2>&1
if not errorlevel 1 goto :EMSDK_OK

if exist "D:\desarrollos\emsdk\emsdk_env.bat" call "D:\desarrollos\emsdk\emsdk_env.bat" >nul 2>&1
if defined EMSDK if exist "%EMSDK%\emsdk_env.bat" call "%EMSDK%\emsdk_env.bat" >nul 2>&1
if exist "C:\emsdk\emsdk_env.bat" call "C:\emsdk\emsdk_env.bat" >nul 2>&1

where emcmake >nul 2>&1
if not errorlevel 1 goto :EMSDK_OK

echo [ERROR] Emscripten SDK (emcmake) no encontrado.
exit /b 1

:EMSDK_OK
set "NINJA_ARG="
if exist "D:\desarrollos\emsdk\upstream\emscripten\ninja.exe" (
    set "NINJA_ARG=-DCMAKE_MAKE_PROGRAM=D:\desarrollos\emsdk\upstream\emscripten\ninja.exe"
)

echo [ABDNeural WASM] Configurando con CMake + Ninja...
call emcmake cmake -S wasm -B build-wasm -G Ninja -DCMAKE_BUILD_TYPE=Release %NINJA_ARG%
if errorlevel 1 goto :ERROR

echo [ABDNeural WASM] Compilando target neuronik_dsp...
cmake --build build-wasm --target neuronik_dsp
if errorlevel 1 goto :ERROR

if exist "WebUI\scripts\sync-wasm.mjs" (
    where node >nul 2>&1
    if not errorlevel 1 (
        node WebUI\scripts\sync-wasm.mjs
        if errorlevel 1 goto :ERROR
    )
)

echo [OK] ABDNeural WASM compilado y sincronizado.
if "%~1"=="--pause" pause
exit /b 0

:ERROR
echo [ERROR] Fallo la compilacion WASM de ABDNeural.
exit /b 1
