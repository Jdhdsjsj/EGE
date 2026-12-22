@echo off
rem EGE: depoyu ceker ve Tools\Bootstrap.ps1 betigini BIR KEZ calistirir (on kosullar, derleme, icerik, dogrulama).
rem Dongu yok, yayin yok. Cikti: Saved\<ad>-pull.log, Saved\<ad>-bootstrap.log, Saved\<ad>-bitti.txt (<ad> = bu dosyanin adi)
title EGE derleme (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
git pull --rebase --autostash EGE main > "Saved\%~n0-pull.log" 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Bootstrap.ps1" > "Saved\%~n0-bootstrap.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
