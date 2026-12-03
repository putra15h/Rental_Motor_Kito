@echo off
setlocal
REM ===== Path Qt dan MinGW (sudah sesuai komputer Anda) =====
set QT_BIN=C:\Qt\6.10.3\mingw_64\bin
set MINGW_BIN=C:\Qt\Tools\mingw1310_64\bin

REM ===== Cari folder build Release otomatis =====
set BUILD_DIR=
for /d %%D in ("%~dp0..\build\*MinGW*Release") do set BUILD_DIR=%%~fD
if "%BUILD_DIR%"=="" (
  echo [ERROR] Folder build Release tidak ditemukan di %~dp0..\build
  echo Build dulu di Qt Creator dengan mode Release.
  pause & exit /b 1
)
if not exist "%BUILD_DIR%\RentalMotor.exe" (
  echo [ERROR] RentalMotor.exe tidak ada di %BUILD_DIR%
  pause & exit /b 1
)
if not exist "%QT_BIN%\windeployqt.exe" (
  echo [ERROR] windeployqt.exe tidak ditemukan di %QT_BIN%
  echo Periksa path QT_BIN di bagian atas file ini.
  pause & exit /b 1
)

echo Folder build : %BUILD_DIR%
set PATH=%QT_BIN%;%MINGW_BIN%;%PATH%
set DIST=%~dp0..\dist

if exist "%DIST%" rmdir /s /q "%DIST%"
mkdir "%DIST%"
copy "%BUILD_DIR%\RentalMotor.exe" "%DIST%\" >nul
xcopy /e /i /y "%~dp0..\foto_motor" "%DIST%\foto_motor" >nul
xcopy /e /i /y "%~dp0..\database" "%DIST%\database" >nul

windeployqt --release --no-translations "%DIST%\RentalMotor.exe"

echo.
echo ===== SELESAI =====
echo Hasil ada di folder: %DIST%
echo Coba jalankan dist\RentalMotor.exe
pause
