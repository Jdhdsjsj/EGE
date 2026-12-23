@echo off
rem EGE: uretilen icerigi commit eder ve Tools\PublishRelease.ps1 betigini BIR KEZ calistirir
rem (Shipping paket + kurulum + GitHub Releases v0.1.0).
rem On kosul: bu bilgisayarda bir terminalde 'gh auth login' yapilmis olmali.
rem Cikti: Saved\<ad>-git.log, Saved\<ad>-yayin.log, Saved\<ad>-bitti.txt
title EGE yayin (tek sefer)
cd /d "%~dp0.."
if not exist "Saved" mkdir "Saved"
if exist "Saved\%~n0-bitti.txt" del "Saved\%~n0-bitti.txt"
where git >nul 2>&1 || set "PATH=%ProgramFiles%\Git\cmd;%PATH%"
set "EGE_GIT_ID="
git config user.email >nul 2>&1 || set EGE_GIT_ID=-c user.name="EGE Yerel Derleme" -c user.email="ege-yerel@users.noreply.github.com"
(
  git pull --rebase --autostash EGE main
  git add -- Content/EGE Docs/Yerel-Rapor.md
  git diff --cached --quiet || git %EGE_GIT_ID% commit -m "Yerel: uretilen icerik ve derleme raporu"
  rem Editorun Config altina yazdigi satirlar silinmez, rafa kaldirilir (git stash list ile gorulur).
  git stash push -m yayin-oncesi -- Config
) > "Saved\%~n0-git.log" 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\PublishRelease.ps1" -Version v0.1.0 -Build > "Saved\%~n0-yayin.log" 2>&1
echo %ERRORLEVEL% > "Saved\%~n0-bitti.txt"
