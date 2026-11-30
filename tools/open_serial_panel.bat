@echo off
cd /d "%~dp0"
py -3 -m pip install pyserial
if errorlevel 1 goto failed
py -3 serial_panel.py
pause
exit /b
:failed
echo Python 3 with tkinter is required.
pause
