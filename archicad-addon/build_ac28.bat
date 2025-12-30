@echo off
setlocal EnableDelayedExpansion

echo ============================================
echo Building Tapir Add-On for Archicad 28
echo ============================================
echo.

REM Set up VS environment with v142 toolset (required by ArchiCAD 28 DevKit)
REM The VCToolsVersion must be set BEFORE calling vcvarsall to use the correct STL headers
set "VCToolsVersion=14.29.30133"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 -vcvars_ver=14.29

if errorlevel 1 (
    echo Failed to set up Visual Studio environment
    exit /b 1
)

cd /d "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\archicad-addon"

echo.
echo Cleaning previous build...
if exist "Build\AC28_Ninja" rmdir /s /q "Build\AC28_Ninja"

echo.
echo Configuring CMake with Ninja for AC28...
cmake -B Build/AC28_Ninja -G "Ninja" ^
    -DCMAKE_BUILD_TYPE=RelWithDebInfo ^
    -DAC_VERSION=28 ^
    -DAC_API_DEVKIT_DIR="Build/DevKits/AC28/Support"

if errorlevel 1 (
    echo.
    echo CMake configuration failed!
    exit /b 1
)

echo.
echo Building Add-On...
cmake --build Build/AC28_Ninja --config RelWithDebInfo

if errorlevel 1 (
    echo.
    echo Build failed!
    exit /b 1
)

echo.
echo ============================================
echo BUILD COMPLETED SUCCESSFULLY!
echo ============================================
echo Output: Build\AC28_Ninja\TapirAddOn_AC28_Win.apx
echo.

endlocal
