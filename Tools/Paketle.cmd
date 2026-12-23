@echo off
rem EGE: depoyu ceker ve Tools\BuildAndPackage.ps1 betigini BIR KEZ calistirir (Win64 Shipping paket, kurulum .exe, portable .zip).
rem Yayin yok. Cikti: Saved\<ad>-pull.log, Saved\<ad>-paket.log, Saved\<ad>-bitti.txt; paketler Dist\ altinda.
title EGE paketleme (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
git pull --rebase --autostash EGE main > "Saved\%~n0-pull.log" 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\BuildAndPackage.ps1" > "Saved\%~n0-paket.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
