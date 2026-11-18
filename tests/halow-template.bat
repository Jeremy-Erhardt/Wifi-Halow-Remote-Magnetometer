
@echo off
setlocal EnableExtensions

REM ==========================================
REM ESP-IDF Wi-Fi HaLow Template Installer
REM ==========================================

set "TEMPLATE=C:\Computer-Software\ap_sta_connection_sta"
set "DEST=%CD%"

echo.
echo ==========================================
echo  Wi-Fi HaLow Project Template Installer
echo ==========================================
echo.
echo Source: %TEMPLATE%
echo Target: %DEST%
echo.

REM Check template folder
if not exist "%TEMPLATE%\" (
    echo ERROR: Template folder not found.
    pause
    exit /b 1
)

REM Check for ESP-IDF project
if not exist "%DEST%\CMakeLists.txt" (
    echo ERROR: Current folder does not appear
    echo to be an ESP-IDF project.
    pause
    exit /b 1
)

REM Copy configuration files without overwriting
for %%F in (sdkconfig.defaults sdkconfig.halow) do (
    if exist "%TEMPLATE%\%%F" (
        if not exist "%DEST%\%%F" (
            copy "%TEMPLATE%\%%F" "%DEST%\%%F" >nul
            echo Copied: %%F
        ) else (
            echo Skipped: %%F already exists
        )
    ) else (
        echo Not found in template: %%F
    )
)

REM Copy optional component dependencies
if exist "%TEMPLATE%\idf_component.yml" (
    if not exist "%DEST%\main\" mkdir "%DEST%\main"

    if not exist "%DEST%\main\idf_component.yml" (
        copy "%TEMPLATE%\idf_component.yml" ^
             "%DEST%\main\idf_component.yml" >nul
        echo Copied: main\idf_component.yml
    ) else (
        echo Skipped: main\idf_component.yml exists
    )
)

REM Copy optional custom components
if exist "%TEMPLATE%\components\" (
    if not exist "%DEST%\components\" (
        xcopy "%TEMPLATE%\components" ^
              "%DEST%\components\" /E /I /Q >nul
        echo Copied: components
    ) else (
        echo Skipped: components folder exists
    )
)

echo.
echo ==========================================
echo  Template installation complete
echo ==========================================
echo.
echo Review your configuration before building.
echo.

endlocal
