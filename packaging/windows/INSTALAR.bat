@echo off
chcp 65001 >nul
rem Instala Reggaelux.vst3 en la carpeta estándar de plugins VST3 (pide permiso de administrador)
net session >nul 2>&1
if %errorlevel% neq 0 (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%~dp0Reggaelux.vst3" (
    echo No encuentro Reggaelux.vst3 junto a este archivo.
    echo Descomprime el ZIP completo primero ^(clic derecho - Extraer todo^) y vuelve a abrir INSTALAR.bat.
    pause
    exit /b 1
)
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Reggaelux.vst3" rmdir /s /q "%DEST%\Reggaelux.vst3"
xcopy "%~dp0Reggaelux.vst3" "%DEST%\Reggaelux.vst3\" /e /i /y /q >nul
if %errorlevel% neq 0 (
    echo No se pudo copiar. Cierra FL Studio / tu DAW y vuelve a intentarlo.
    pause
    exit /b 1
)
echo.
echo  Reggaelux instalado en: %DEST%\Reggaelux.vst3
echo.
echo  FL Studio: Options ^> Manage plugins ^> Find installed plugins
echo  Luego busca "Reggaelux" en la lista de generadores.
echo.
pause
