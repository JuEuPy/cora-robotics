@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "result=1"
set "elf=%CD%\cora.elf"
if exist "CMakePresets.json" set "elf=%CD%\build\Debug\cora.elf"
if not exist "%elf%" (
    echo [ERROR] Missing "%elf%"
    goto finish
)
set "cli="
for %%F in (STM32_Programmer_CLI.exe) do set "cli=%%~$PATH:F"
if not defined cli set "cli=%ProgramFiles%\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
if not exist "%cli%" set "cli=%LOCALAPPDATA%\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe"
if not exist "%cli%" (
    echo [ERROR] Add STM32_Programmer_CLI.exe to PATH.
    goto finish
)
set "log=%TEMP%\cora-dfu-%RANDOM%-%RANDOM%.txt"
if exist "%log%" goto finish
echo Connect only the target board in USB DFU mode.
echo CLI: "%cli%"
echo ELF: "%elf%"
:scan
"%cli%" -l usb >"%log%" 2>&1
if errorlevel 1 (
    type "%log%"
    echo [ERROR] USB scan failed.
    goto cleanup
)
type "%log%"
set "port="
set "multiple="
for /f "tokens=2 delims=:" %%L in ('findstr /i /r /c:": *USB[0-9][0-9]* *$" "%log%"') do (
    for %%P in (%%L) do (
        if defined port set "multiple=1"
        set "port=%%P"
    )
)
if defined multiple (
    echo [STOP] Multiple DFU devices. Disconnect other boards.
    goto cleanup
)
if not defined port (
    choice /c RQ /m "No DFU port found. R=rescan, Q=quit"
    if errorlevel 2 goto cleanup
    if errorlevel 1 goto scan
    goto cleanup
)
choice /c YN /m "Check the target and ELF above. Write to %port%?"
if errorlevel 2 goto cleanup
if not errorlevel 1 goto cleanup
"%cli%" -c port=%port% -w "%elf%" -v
if errorlevel 1 (
    echo [ERROR] Write or verification failed. Check the CLI output.
    goto cleanup
)
echo [OK] Write and verification complete. Release BOOT0 and press RESET.
set "result=0"
:cleanup
del /q "%log%" >nul 2>&1
:finish
popd
pause
exit /b %result%
