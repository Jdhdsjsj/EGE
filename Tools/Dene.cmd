@echo off
rem EGE: duman testi. Oyunu gercek render ile BIR KEZ 120 saniye calistirir (editor ikilisi, -game), ekran goruntusu alir, kapanir.
rem Cikti: Saved\<ad>-test.log, Saved\<ad>-bitti.txt, Saved\EGE\Smoke\Editor\smoke_*.png
title EGE duman testi (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\SmokeTest.ps1" -Target Editor -Seconds 120 > "Saved\%~n0-test.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
