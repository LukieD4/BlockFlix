@REM  May be deleted, I added this for Uni but it may no longer be necessary. Will see.

@echo off
setlocal

setx PATH "%PATH%;C:\Qt\Tools\mingw1310_64\bin"

echo Checking PATH...

echo %PATH% | find /I "%QTPATH%" >nul
if %errorlevel%==0 (
    echo PATH already contains:
    echo %QTPATH%
    goto :end
)

setx PATH "%PATH%;%QTPATH%" >nul

if %errorlevel%==0 (
    echo.
    echo Added to User PATH:
    echo %QTPATH%
    echo.
    echo Close and reopen VS Code and any terminals.
) else (
    echo Failed to update PATH.
)

:end
pause