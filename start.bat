@echo off
setlocal EnableDelayedExpansion
REM ============================================================
REM start.bat -- Servidor de desarrollo local para ABDNeural WebUI
REM (ABDNeural -- Standalone)
REM
REM Uso: start.bat           (abre navegador por defecto en http://localhost:8399)
REM      start.bat nobrowser (solo levanta el servidor en http://localhost:8399)
REM ============================================================

cd /d "%~dp0"

set "PORT=8399"
set "URL=http://localhost:%PORT%"
set "NO_BROWSER=0"
for %%A in (%*) do (
    if /I "%%~A"=="nobrowser" set "NO_BROWSER=1"
)

where node >nul 2>nul
if %ERRORLEVEL% neq 0 (
    if exist "%LOCALAPPDATA%\nvm\v24.21.0\node.exe" (
        set "PATH=%LOCALAPPDATA%\nvm\v24.21.0;%PATH%"
    ) else if exist "C:\Program Files\nodejs\node.exe" (
        set "PATH=C:\Program Files\nodejs;%PATH%"
    )
)

echo ============================================================
echo   ABDNeural -- Standalone
echo   Puerto: %PORT%
echo ============================================================

REM 1. Cerrar procesos previos que ocupen el puerto local %PORT%
echo [1/3] Verificando y liberando puerto %PORT%...
set "KILLED_ANY=0"
for /f "tokens=2,5" %%a in ('netstat -aon 2^>nul ^| findstr ":%PORT% "') do (
    echo %%a | findstr /R ":%PORT%$" >nul 2>&1
    if !ERRORLEVEL! EQU 0 (
        if not "%%b"=="0" (
            echo [INFO] Terminando proceso previo en puerto %PORT% [PID %%b]...
            taskkill /F /T /PID %%b >nul 2>&1
            set "KILLED_ANY=1"
        )
    )
)

powershell -NoProfile -Command "Get-NetTCPConnection -LocalPort %PORT% -ErrorAction SilentlyContinue | Select-Object -ExpandProperty OwningProcess -Unique | Where-Object { $_ -gt 4 } | ForEach-Object { taskkill /F /T /PID $_ }" >nul 2>&1

if "%KILLED_ANY%"=="1" timeout /t 1 /nobreak >nul

REM 2. Abrir navegador (omitir con 'start.bat nobrowser')
if "%NO_BROWSER%"=="1" (
    echo [2/3] Modo nobrowser: omitiendo apertura de navegador.
) else (
    echo [2/3] Abriendo navegador en %URL%...
    start "" "%URL%"
)

REM 3. Iniciar servidor WebUI
echo [3/3] Iniciando servidor WebUI...
echo ============================================================
echo   URL: %URL%
echo   Directorio WebUI: WebUI\dist
echo   Pulsa Ctrl+C para detener el servidor
echo ============================================================

set "SERVER_BIN="
if exist "node_modules\.bin\serve.cmd" set "SERVER_BIN=node_modules\.bin\serve.cmd"
if not defined SERVER_BIN if exist "..\node_modules\.bin\serve.cmd" set "SERVER_BIN=..\node_modules\.bin\serve.cmd"
if not defined SERVER_BIN (
    echo [ERROR] Dependencias workspace no enlazadas todavia en ABDNeural.
    echo         Ejecuta una sola vez desde la raiz del monorepo:
    echo           cd D:\desarrollos\ABDSynths ^&^& pnpm install
    pause
    exit /b 1
)

call "%SERVER_BIN%" -l %PORT% -s WebUI\dist
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] El servidor WebUI se ha detenido o no se pudo iniciar.
    pause
    exit /b 1
)
exit /b 0
