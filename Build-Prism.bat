@echo off
rem Legacy compatibility entry point. Use Build-Spectrum.bat instead.
call "%~dp0Build-Spectrum.bat" %*
exit /b %ERRORLEVEL%
