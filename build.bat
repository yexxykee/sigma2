@echo off
echo Building Sigma Bypass...

REM Clean old build directory to avoid cache path issues
if exist "build" (
    echo Cleaning old build directory...
    rd /S /Q build 2>nul || echo Previous build directory cleaned
    timeout /T 1 /NOBREAK >nul 2>&1
)

REM Create fresh build directory
if not exist "build" mkdir build
cd build

REM Configure with CMake
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release

REM Build the project
cmake --build . --config Release --target SigmaBypass --clean-first

REM Ensure old instance is not locking the file
taskkill /IM SigmaBypass.exe /F >nul 2>&1

REM Prepare output directories
if not exist "..\output" mkdir "..\output"
if not exist "..\output\Release" mkdir "..\output\Release"

REM Remove old outputs to guarantee fresh copy
del /F /Q "..\output\SigmaBypass.exe" >nul 2>&1
del /F /Q "..\output\Release\SigmaBypass.exe" >nul 2>&1

REM Copy fresh build artifacts
copy /Y "Release\SigmaBypass.exe" "..\output\"
copy /Y "Release\SigmaBypass.exe" "..\output\Release\"

echo.
echo ==== Verification ====
echo Build artifact:
powershell -NoProfile -Command "Get-Item .\Release\SigmaBypass.exe | Format-List Name,Length,LastWriteTime"
echo Output (root):
powershell -NoProfile -Command "Get-Item ..\output\SigmaBypass.exe | Format-List Name,Length,LastWriteTime"
echo Output (Release):
powershell -NoProfile -Command "Get-Item ..\output\Release\SigmaBypass.exe | Format-List Name,Length,LastWriteTime"

echo Build completed! Executable is in the output folder.
pause
