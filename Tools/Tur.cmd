@echo off
rem EGE: bir gelistirme turu. Depoyu ceker, Tools\Bootstrap.ps1 betigini BIR KEZ calistirir (derleme, icerik,
rem dogrulama); derleme gectiyse oyunu BIR KEZ 40 saniye acip bir dusmanin yakin goruntusunu alir.
rem Cikti: Saved\<ad>-pull.log, Saved\<ad>-bootstrap.log, Saved\<ad>-test.log, Saved\<ad>-bitti.txt
title EGE gelistirme turu (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
git pull --rebase --autostash EGE main > "Saved\%~n0-pull.log" 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Bootstrap.ps1" > "Saved\%~n0-bootstrap.log" 2>&1
set "EGE_BOOT=%ERRORLEVEL%"
set "EGE_TEST=atlandi"
if "%EGE_BOOT%"=="1" goto bitir
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\SmokeTest.ps1" -Target Editor -Seconds 40 -Look Enemy > "Saved\%~n0-test.log" 2>&1
set "EGE_TEST=%ERRORLEVEL%"
:bitir
echo bootstrap=%EGE_BOOT% test=%EGE_TEST% > "Saved\%~n0-bitti.txt"
