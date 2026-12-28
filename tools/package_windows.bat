@echo off
setlocal enabledelayedexpansion

set "RUNUAT=C:\Users\Keith\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat"
set "PROJECT=c:\Dev\DevilApproaches\unreal\DevilApproaches\DevilApproaches.uproject"
set "ARCHIVE_DIR=M:\DevilApproaches_Build\FirstPlayable"

echo ============================================================================
echo Devil Approaches - UE 5.9 Win64 Offline Packaging ^(First Playable^)
echo   RunUAT  : %RUNUAT%
echo   Project : %PROJECT%
echo   Archive : %ARCHIVE_DIR%
echo ============================================================================

if not exist "%RUNUAT%" (
    echo [ERROR] RunUAT.bat not found at "%RUNUAT%"
    exit /b 1
)

if not exist "%PROJECT%" (
    echo [ERROR] Project file not found at "%PROJECT%"
    exit /b 1
)

if not exist "%ARCHIVE_DIR%" (
    mkdir "%ARCHIVE_DIR%"
)

call "%RUNUAT%" BuildCookRun ^
    -project="%PROJECT%" ^
    -platform=Win64 ^
    -clientconfig=Development ^
    -build ^
    -cook ^
    -stage ^
    -pak ^
    -archive ^
    -archivedirectory="%ARCHIVE_DIR%" ^
    -unattended ^
    -utf8output ^
    -nocompileeditor

set "EXIT_CODE=%ERRORLEVEL%"
if %EXIT_CODE% neq 0 (
    echo [FAILED] BuildCookRun exited with code %EXIT_CODE%.
    exit /b %EXIT_CODE%
)

echo [SUCCESS] Packaged Windows x64 build archived to "%ARCHIVE_DIR%".
exit /b 0
