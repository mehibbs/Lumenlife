@echo off
setlocal
set "game=%~dp0Saved\StagedBuilds\Windows"
for %%F in (Lumenlife.exe Engine.exe SeaDiscovery.dll Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe) do (
    if not exist "%game%\%%F" goto missing
)
start "" /D "%game%" "%game%\Lumenlife.exe" %*
exit /b %errorlevel%

:missing
echo The staged Lumenlife 14.x Discovery build is missing or incomplete.
echo In PowerShell run .\Scripts\Build.ps1 -Phase Release
pause
exit /b 1
