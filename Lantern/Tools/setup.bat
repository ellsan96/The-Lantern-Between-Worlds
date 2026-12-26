@echo off
rem Brings the Blender models, sounds and pictures into Unreal and makes the materials and the map.
"D:\Fortnite\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0..\Lantern.uproject" -run=pythonscript -script="%~dp0setup_project.py" -unattended -nopause -nosplash -stdout -AllowCommandletRendering > "%~dp0setup.log" 2>&1
exit /b %ERRORLEVEL%
