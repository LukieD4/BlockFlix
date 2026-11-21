@REM  written by AI, cheers

@echo off
rem ====================================================================
rem  venv_swapper.bat  -  one-stop venv swapper (University / Home)
rem
rem  A venv bakes in absolute paths, so one venv can't work on two
rem  computers. This keeps one venv per computer (.venv_university and
rem  .venv_home), builds the right one on first use, installs
rem  requirements.txt, activates it and tells you which mode you're in.
rem
rem  Usage:
rem    venv_swapper.bat            auto-detect computer from username
rem    venv_swapper.bat uni        force University mode
rem    venv_swapper.bat home       force Home mode
rem    venv_swapper.bat sync       also re-run pip install -r requirements.txt
rem    venv_swapper.bat rebuild    delete this computer's venv and rebuild
rem    venv_swapper.bat ps         open the activated venv in a new PowerShell window
rem  (options can be combined, e.g.  venv_swapper.bat home sync)
rem
rem  From cmd.exe it activates in the window you're in. From PowerShell or a
rem  double-click it opens a new window with the venv already activated.
rem ====================================================================

rem ---- Settings you may want to edit ----
set "PVS_HOMEUSER=melsm"
set "PVS_OD=OneDrive - Buckinghamshire New University"
set "PVS_PYSUB=Python312\python.exe"
rem ---------------------------------------

set "PVS_ROOT=%~dp0"
if "%PVS_ROOT:~-1%"=="\" set "PVS_ROOT=%PVS_ROOT:~0,-1%"

set "PVS_MODE=auto"
set "PVS_SYNC="
set "PVS_REBUILD="
set "PVS_PS="

:parse
if "%~1"=="" goto parsed
set "PVS_A=%~1"
if "%PVS_A:~0,1%"=="-" set "PVS_A=%PVS_A:~1%"
if "%PVS_A:~0,1%"=="/" set "PVS_A=%PVS_A:~1%"
if /i "%PVS_A%"=="uni" set "PVS_MODE=uni"
if /i "%PVS_A%"=="university" set "PVS_MODE=uni"
if /i "%PVS_A%"=="home" set "PVS_MODE=home"
if /i "%PVS_A%"=="sync" set "PVS_SYNC=1"
if /i "%PVS_A%"=="rebuild" set "PVS_REBUILD=1"
if /i "%PVS_A%"=="ps" set "PVS_PS=1"
if /i "%PVS_A%"=="powershell" set "PVS_PS=1"
shift
goto parse
:parsed

rem Started by double-click / PowerShell (cmd /c) rather than typed into an open cmd window?
set "PVS_NEWWIN="
echo %cmdcmdline% | find /i "/c" >nul && set "PVS_NEWWIN=1"

rem Leave any venv that's currently active
if defined VIRTUAL_ENV if exist "%VIRTUAL_ENV%\Scripts\deactivate.bat" call "%VIRTUAL_ENV%\Scripts\deactivate.bat"

rem ---- Work out the mode ----
if /i not "%PVS_MODE%"=="auto" goto modeset
if /i "%USERNAME%"=="%PVS_HOMEUSER%" (set "PVS_MODE=home") else (set "PVS_MODE=uni")
:modeset
if /i "%PVS_MODE%"=="home" goto modehome
set "PVS_NAME=.venv_university"
set "PVS_LABEL=University Computer"
goto modedone
:modehome
set "PVS_NAME=.venv_home"
set "PVS_LABEL=Home Computer"
:modedone
set "PVS_VENV=%PVS_ROOT%\%PVS_NAME%"

rem ---- Make sure this computer's venv exists and works ----
if not defined PVS_REBUILD goto checkvenv
if exist "%PVS_VENV%" echo Removing old venv ...
if exist "%PVS_VENV%" rmdir /s /q "%PVS_VENV%"

:checkvenv
call :testvenv
if "%PVS_VALID%"=="1" goto ready

if exist "%PVS_VENV%" echo Existing venv does not work here (%PVS_WHY%) - rebuilding it ...
if exist "%PVS_VENV%" rmdir /s /q "%PVS_VENV%"
echo Building a venv for this computer ...

set "PVS_PY=%USERPROFILE%\%PVS_OD%\%PVS_PYSUB%"
if exist "%PVS_PY%" goto havepy
set "PVS_PY="
for /f "delims=" %%P in ('py -3.12 -c "import sys;print(sys.executable)" 2^>nul') do set "PVS_PY=%%P"
if defined PVS_PY goto havepy
for /f "delims=" %%P in ('where python 2^>nul') do if not defined PVS_PY set "PVS_PY=%%P"
if defined PVS_PY goto havepy
echo ERROR: Could not find Python 3.12.
echo Expected: %USERPROFILE%\%PVS_OD%\%PVS_PYSUB%
goto fail

:havepy
"%PVS_PY%" -m venv "%PVS_VENV%"
call :testvenv
if "%PVS_VALID%"=="1" goto created
echo ERROR: venv creation failed (%PVS_WHY%).
echo If it crashed, the path length limit was probably hit - try moving the project up a folder.
goto fail

:created
set "PVS_SYNC=1"

:ready
if not defined PVS_SYNC goto skipsync
if not exist "%PVS_ROOT%\requirements.txt" goto skipsync
echo Installing requirements.txt ...
"%PVS_VENV%\Scripts\python.exe" -m pip install -r "%PVS_ROOT%\requirements.txt"
if errorlevel 1 echo WARNING: pip reported errors.
:skipsync

call :vscode

rem ---- Announce and activate ----
echo.
echo You are now in mode: %PVS_LABEL%
echo   venv: %PVS_VENV%
echo.
if defined PVS_PS goto openps
if defined PVS_NEWWIN goto opencmd
call "%PVS_VENV%\Scripts\activate.bat"
goto end

:opencmd
rem Re-run this script inside a fresh interactive cmd window so the venv stays active there
start "%PVS_LABEL%" /d "%PVS_ROOT%" cmd /s /k ""%~f0" %PVS_MODE%"
goto end

:openps
start "%PVS_LABEL%" /d "%PVS_ROOT%" powershell -NoExit -ExecutionPolicy Bypass -Command ". '%PVS_VENV%\Scripts\Activate.ps1'; Write-Host ''; Write-Host 'You are now in mode: %PVS_LABEL%' -ForegroundColor Green"
goto end

:fail
echo.
echo Swap failed - see the messages above.
if defined PVS_NEWWIN pause
call :wipe
exit /b 1

:end
call :wipe
exit /b 0

rem ---------------- subroutines ----------------

:testvenv
set "PVS_VALID=0"
set "PVS_WHY="
if not exist "%PVS_VENV%\Scripts\python.exe" set "PVS_WHY=Scripts\python.exe is missing" & exit /b
if not exist "%PVS_VENV%\Scripts\activate.bat" set "PVS_WHY=Scripts\activate.bat is missing" & exit /b
rem activate.bat records the folder the venv was built in - if it differs, the venv is stale here.
rem find is used instead of findstr, which mangles backslashes in search strings.
find /i "VIRTUAL_ENV=%PVS_VENV%" "%PVS_VENV%\Scripts\activate.bat" >nul 2>&1
if errorlevel 1 set "PVS_WHY=venv was built for a different folder path" & exit /b
"%PVS_VENV%\Scripts\python.exe" -c "import sys" >nul 2>&1
if errorlevel 1 set "PVS_WHY=venv python.exe will not run - base Python missing here?" & exit /b
set "PVS_VALID=1"
exit /b

:vscode
rem Point VS Code at the matching venv so you never need Python: Select Interpreter.
rem  - python.defaultInterpreterPath = this computer's venv (workspace-relative, same text on both PCs)
rem  - python-envs.workspaceSearchPaths = lets the Python Environments extension discover both venv folders
rem  - python-envs.defaultEnvManager is REMOVED: when set (for example to system Python) it outranks the interpreter path
set "PVS_SET=%PVS_ROOT%\.vscode\settings.json"
set "PVS_KEY=    "python.defaultInterpreterPath": "${workspaceFolder}/%PVS_NAME%/Scripts/python.exe""
set "PVS_KEY2=    "python-envs.workspaceSearchPaths": [".venv_university", ".venv_home"]"
if not exist "%PVS_ROOT%\.vscode" mkdir "%PVS_ROOT%\.vscode"
if exist "%PVS_SET%" goto vs_existing
> "%PVS_SET%" echo {
>> "%PVS_SET%" echo(%PVS_KEY%,
>> "%PVS_SET%" echo(%PVS_KEY2%
>> "%PVS_SET%" echo }
exit /b
:vs_existing
find "${workspaceFolder}/%PVS_NAME%/Scripts" "%PVS_SET%" >nul 2>&1
if errorlevel 1 goto vs_rewrite
find "workspaceSearchPaths" "%PVS_SET%" >nul 2>&1
if errorlevel 1 goto vs_rewrite
find "defaultEnvManager" "%PVS_SET%" >nul 2>&1
if not errorlevel 1 goto vs_rewrite
exit /b
:vs_rewrite
set "PVS_FIRST="
set /p PVS_FIRST=<"%PVS_SET%"
if not "%PVS_FIRST%"=="{" goto vs_skip
copy /y "%PVS_SET%" "%PVS_SET%.bak" >nul
> "%PVS_SET%.new" echo {
>> "%PVS_SET%.new" echo(%PVS_KEY%,
>> "%PVS_SET%.new" echo(%PVS_KEY2%,
type "%PVS_SET%" | find /v /i "defaultInterpreterPath" | find /v /i "defaultEnvManager" | find /v /i "workspaceSearchPaths" > "%PVS_SET%.tmp"
for /f "usebackq skip=1 delims=" %%L in ("%PVS_SET%.tmp") do >> "%PVS_SET%.new" echo(%%L
del "%PVS_SET%.tmp"
move /y "%PVS_SET%.new" "%PVS_SET%" >nul
exit /b
:vs_skip
echo NOTE: Could not edit .vscode\settings.json - pick the interpreter in VS Code manually.
exit /b

:wipe
for /f "delims==" %%V in ('set PVS_ 2^>nul') do set "%%V="
exit /b
