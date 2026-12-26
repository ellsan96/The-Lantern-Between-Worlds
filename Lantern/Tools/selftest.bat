@echo off
rem Lets the game play itself. "selftest.bat" runs the checks, "selftest.bat look" only takes pictures. Results: Saved\LanternTest
set EXTRA=
if "%1"=="look" set EXTRA=-LanternLook
"D:\Fortnite\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\Lantern.uproject" /Game/Maps/L_Betweenlands -game -windowed -ResX=1600 -ResY=900 -LanternTest %EXTRA% -unattended -nosplash -log=selftest%1.log
