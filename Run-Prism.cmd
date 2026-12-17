@echo off
rem Legacy compatibility entry point. Use Run-Spectrum.cmd instead.
call "%~dp0Run-Spectrum.cmd" %*
exit /b %ERRORLEVEL%
