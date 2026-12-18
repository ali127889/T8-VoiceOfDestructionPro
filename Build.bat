@echo off
rem Double-click this file to build. A Windows PowerShell window opens, shows all errors,
rem and stays open at the end. Extra options are passed on to build-release.ps1.
title T8-VoiceOfDestruction Pro - build
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build-launcher.ps1" %*
echo.
echo Press any key to close this window.
pause >nul
