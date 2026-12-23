@echo off
rem EGE: gorsel denetim. Oyunu gercek render ile BIR KEZ 40 saniye calistirir, oyuncuyu bir dusmanin karsisina
rem tasir ve yakin goruntu alir. Cikti: Saved\<ad>-test.log, Saved\<ad>-bitti.txt, Saved\EGE\Smoke\Editor\smoke_*.png
title EGE gorsel denetim (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\SmokeTest.ps1" -Target Editor -Seconds 40 -Look Enemy > "Saved\%~n0-test.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
