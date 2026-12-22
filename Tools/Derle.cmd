@echo off
rem EGE: depoyu ceker ve Tools\Bootstrap.ps1 betigini BIR KEZ calistirir (on kosullar, derleme, icerik, dogrulama).
rem Dongu yok, yayin yok. Cikti: Saved\derle-pull.log, Saved\derle-bootstrap.log, Saved\derle-bitti.txt
title EGE derleme (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\derle-bitti.txt" del "Saved\derle-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
git pull --rebase --autostash EGE main > "Saved\derle-pull.log" 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Bootstrap.ps1" > "Saved\derle-bootstrap.log" 2>&1
echo %ERRORLEVEL% > "Saved\derle-bitti.txt"
