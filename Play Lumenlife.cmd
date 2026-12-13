@echo off
setlocal
set "game=%~dp0Saved\StagedBuilds\Windows\Lumenlife.exe"
if not exist "%game%" (
    echo Build the Windows game first. In PowerShell run .\Scripts\Build.ps1 -Phase Release
    pause
    exit /b 1
)
start "" "%game%" %*
