@echo off
rem EGE: duman testi. Paketlenmis Shipping oyunu (Dist\Windows) BIR KEZ 90 saniye calistirir, ekran goruntusu alir, kapanir.
rem Cikti: Saved\<ad>-test.log, Saved\<ad>-bitti.txt, Saved\EGE\Smoke\Packaged\smoke_*.png
title EGE paket duman testi (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\SmokeTest.ps1" -Target Packaged -Seconds 90 > "Saved\%~n0-test.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
