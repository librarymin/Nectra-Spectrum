@echo off
rem Legacy compatibility entry point. Use Build-Spectrum.cmd instead.
call "%~dp0Build-Spectrum.cmd" %*
exit /b %ERRORLEVEL%
