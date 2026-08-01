@echo off
rem package_arduino.bat — Generate the Arduino library package
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0package_arduino.ps1"
exit /b %ERRORLEVEL%
