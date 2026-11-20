@echo off
title Empire Earth Re-Vision - install (no HD textures)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0ee2k_install.ps1" -NoHD %*
echo.
pause
