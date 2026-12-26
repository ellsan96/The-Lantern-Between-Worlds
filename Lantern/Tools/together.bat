@echo off
rem Two copies of the game visit each other. Results: Saved\LanternTogether\host and \guest
set GAME="D:\Fortnite\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\Lantern.uproject" /Game/Maps/L_Betweenlands -game -windowed -ResX=960 -ResY=540 -LanternTest -unattended -nosplash -nosound
start "" /b %GAME% -Together=host %1 -log=together_host.log
%GAME% -Together=guest %2 -log=together_guest.log
