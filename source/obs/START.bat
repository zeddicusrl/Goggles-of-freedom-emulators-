@echo off
setlocal
title Goggles View for OBS
cd /d "%~dp0"

rem --- Python, only for this folder; nothing is installed
set "PY=%~dp0python\tools\python.exe"
if exist "%PY%" goto havepython
echo Getting Python (about 15 MB) into this folder...
curl.exe -fL --retry 3 -o python.zip https://api.nuget.org/v3-flatcontainer/python/3.13.17/python.3.13.17.nupkg
if errorlevel 1 goto nopython
certutil -hashfile python.zip SHA256 | findstr /i "dce409744b088f94c6e37ba41f8100c384c27e029e843237364c602d30d475e5" >nul
if errorlevel 1 goto nopython
if not exist python mkdir python
tar.exe -xf python.zip -C python
del python.zip
if exist "%PY%" goto havepython
:nopython
echo Python could not be downloaded. Check the internet connection and start this again.
goto end
:havepython

"%PY%" -I -X utf8 obsview.py %*
:end
echo.
pause
