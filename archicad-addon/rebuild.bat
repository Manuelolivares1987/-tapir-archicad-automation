@echo off
setlocal

echo ============================================
echo Rebuilding Tapir Add-On for Archicad 28
echo ============================================
echo.

REM Set up VS environment with v142 toolset
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 -vcvars_ver=14.29

cd /d "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\archicad-addon\Build"

echo.
echo Running ninja build...
ninja

if errorlevel 1 (
    echo.
    echo Build failed!
    exit /b 1
)

echo.
echo ============================================
echo BUILD COMPLETED SUCCESSFULLY!
echo ============================================
echo Output: TapirAddOn_AC28_Win.apx
echo.

endlocal
