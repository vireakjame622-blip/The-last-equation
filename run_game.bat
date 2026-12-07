@echo off
cd /d "%~dp0"
if exist "the_last_equation.exe" (
    start "" "the_last_equation.exe"
) else if exist "build\the_last_equation.exe" (
    start "" "build\the_last_equation.exe"
) else (
    echo Executable not found. Double-click build.bat first.
    pause
)
