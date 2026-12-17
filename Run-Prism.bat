@echo off
rem Legacy compatibility entry point. Use Run-Spectrum.bat instead.
call "%~dp0Run-Spectrum.bat" %*
exit /b %ERRORLEVEL%
