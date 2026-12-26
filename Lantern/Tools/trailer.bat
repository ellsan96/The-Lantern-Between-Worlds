@echo off
rem Films the trailer frame by frame into Saved\LanternTrailer. Tools\trailer.py puts the frames, the title and the music together.
"D:\Fortnite\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\Lantern.uproject" /Game/Maps/L_Betweenlands -game -windowed -ResX=1920 -ResY=1080 -ForceRes -LanternTest -LanternTrailer -usefixedtimestep -fps=30 -unattended -nosplash -nosound -log=trailer.log
