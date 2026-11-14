@echo off
rem Double-click: download the robot run log over USB into logs\ (finds the port by itself)
cd /d "%~dp0"
python tools\get_log.py %*
pause
