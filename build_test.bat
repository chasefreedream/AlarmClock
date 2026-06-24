@echo off
REM build_test.bat - sets VS2017 x64 environment and compiles BackendTest

:: Adjust the path below if your VS2017 is installed elsewhere
set VS_VCVARS="C:\Program Files (x86)\Microsoft Visual Studio\2017\Community\VC\Auxiliary\Build\vcvarsall.bat"
if not exist %VS_VCVARS% (
    echo vcvarsall.bat not found at %VS_VCVARS%
    echo Please open "x64 Native Tools Command Prompt for VS 2017" or update this script path.
    exit /b 1
)

call %VS_VCVARS% x64
if errorlevel 1 (
    echo Failed to set Visual Studio environment.
    exit /b 1
)

cl /EHsc Tests\BackendTest.cpp src\TimeManager.cpp src\AlarmManager.cpp src\AlarmScheduler.cpp src\ConfigManager.cpp src\AutoStartManager.cpp /I include /I . /Fe:%~dp0BackendTest.exe
if errorlevel 1 (
    echo Compilation failed.
    exit /b 1
)
echo Built BackendTest.exe in %~dp0
exit /b 0
