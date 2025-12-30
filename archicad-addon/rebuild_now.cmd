@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 -vcvars_ver=14.29 >nul 2>&1
cd /d "C:\Users\Manuel Olivares\tapir-build\tapir-archicad-automation\archicad-addon\Build"
echo Building Tapir Add-On...
ninja
echo.
if exist TapirAddOn_AC28_Win.apx (
    echo SUCCESS: TapirAddOn_AC28_Win.apx created/updated
    dir TapirAddOn_AC28_Win.apx
) else (
    echo FAILED: No APX file generated
)
