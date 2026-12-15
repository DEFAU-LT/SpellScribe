@echo off
rem Double-click after build.cmd: packs build\SpellScribe-<version>.zip with its FOMOD installer.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\package.ps1" %1
pause
