@echo off
rem Drag a run-log CSV onto this file (or double-click: newest CSV in logs\). Opens the drawing in the browser.
cd /d "%~dp0"
python tools\view_log.py %*
if errorlevel 1 pause
