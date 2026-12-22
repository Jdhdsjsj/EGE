@echo off
rem EGE: Tools\PublishRelease.ps1 betigini BIR KEZ calistirir (Shipping paket + kurulum + GitHub Releases v0.1.0).
rem Cikti: Saved\yayin.log, Saved\yayin-bitti.txt
title EGE paketleme ve yayin (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\yayin-bitti.txt" del "Saved\yayin-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\PublishRelease.ps1" -Version v0.1.0 -Build > "Saved\yayin.log" 2>&1
echo %ERRORLEVEL% > "Saved\yayin-bitti.txt"
