@echo off
rem SPDX-License-Identifier: MIT
rem Starts the MiniFreak emulator and opens it in the browser.
title MiniFreak emulator
set "HOMEDIR=%USERPROFILE%\.modfreak-emulator"
set "PY=%HOMEDIR%\venv\Scripts\python.exe"
if exist "%HOMEDIR%\ready" goto run
echo.
echo  Welcome. This is the first start, so the emulator first installs what it needs:
echo  three free Python packages, about 120 MB. It needs the internet for this once.
echo.
echo  When that is done, a page opens in your browser. Keep this window open.
echo.
if not exist "%HOMEDIR%" mkdir "%HOMEDIR%"
where py >nul 2>nul && (py -3 -m venv "%HOMEDIR%\venv") || (python -m venv "%HOMEDIR%\venv")
if not exist "%PY%" echo Python 3 is needed: https://www.python.org/downloads/ & pause & exit /b 1
"%PY%" -m pip install --disable-pip-version-check unicorn capstone ziglang
if errorlevel 1 echo The installation failed. Check the internet connection and try again. & pause & exit /b 1
echo ok> "%HOMEDIR%\ready"
echo.
echo  Installed.
echo.
:run
"%PY%" "%~dp0server.py" %*
if errorlevel 1 pause
