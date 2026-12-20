@echo off
cd /d "%~dp0"
if exist "Builds\Windows\ProjectEden.exe" (
  start "" "Builds\Windows\ProjectEden.exe" -windowed -ResX=1600 -ResY=900 %*
) else (
  echo Run Tools\Eden.ps1 Prepare and Tools\Eden.ps1 Package first.
  pause
)
