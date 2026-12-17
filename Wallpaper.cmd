@echo off
setlocal
cd /d "%~dp0"
python -X utf8 -B "scripts\wallpaper-library.py"
if errorlevel 1 pause
