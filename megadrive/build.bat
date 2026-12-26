@echo off
rem build.bat : compile -> mdt4.bin     build.bat data : regenere aussi graphismes et musique
setlocal
cd /d "%~dp0"
if not defined GDK set GDK=%USERPROFILE%\Touhou5\tools\sgdk
set GDK=%GDK:\=/%
if not "%1"=="data" goto build
python gen\th04.py || exit /b 1
python gen\menu_titre.py || exit /b 1
python gen\oeil.py || exit /b 1
python gen\menu_records.py || exit /b 1
python gen\menu_fins.py || exit /b 1
python gen\textes.py || exit /b 1
python gen\hud.py || exit /b 1
python gen\overlay.py || exit /b 1
python gen\bombs.py || exit /b 1
python gen\shots.py || exit /b 1
python gen\demos.py || exit /b 1
python gen\music.py || exit /b 1
:build
"%GDK%/bin/make.exe" -f "%GDK%/makefile.gen" -j8 release
if errorlevel 1 exit /b 1
copy /y out\rom.bin mdt4.bin >nul
