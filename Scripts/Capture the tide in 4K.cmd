@echo off
echo Creating nine stills from the live renderer. The gallery opens when complete.
"%~dp0Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe" -LumeCapture -RenderOffscreen -NoVSync -NoSound -NoSplash -windowed -ForceRes -ResX=3840 -ResY=2160
if errorlevel 1 (
    echo Capture failed. Check the game logs.
    pause
    exit /b 1
)
start "" "%LOCALAPPDATA%\Lumenlife\Saved\Gallery"
