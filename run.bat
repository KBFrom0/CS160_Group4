@echo off
rem Build, then run the app.
rem   run.bat        -> asks which version to open
rem   run.bat cli    -> console version (the one required by the assignment)
rem   run.bat gui    -> window version
cd /d "%~dp0"
set MODE=%~1
if /I "%MODE%"=="cli" goto start
if /I "%MODE%"=="gui" goto start

echo Personal Finance Manager
echo   1. Console version (CLI)
echo   2. Window version (GUI)
choice /c 12 /n /m "Choose 1 or 2: "
if errorlevel 2 (set MODE=gui) else (set MODE=cli)

:start
call "%~dp0build.bat" %MODE%
if errorlevel 1 (
    pause
    exit /b 1
)
if /I "%MODE%"=="gui" (
    start "" "%~dp0bin\PersonalFinanceManager.exe"
) else (
    "%~dp0bin\PersonalFinanceManagerCLI.exe"
)
