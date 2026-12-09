@echo off
set "VERSION=1.0.0"
set "DEST_DIR=mzimeko-%VERSION%-LL-setup"
set "OUTPUT=mzimeko-%VERSION%-LL-setup.exe"
set "BUILD_DIR=build\src\Release"

if not exist "%BUILD_DIR%\ime_setup.exe" set "BUILD_DIR=build\src"
if not exist "%BUILD_DIR%\ime_setup.exe" goto missing_build
if not exist "%BUILD_DIR%\mzimeko.ime" goto missing_build

if not exist "%DEST_DIR%" mkdir "%DEST_DIR%"
if errorlevel 1 goto failed
copy /Y README.md "%DEST_DIR%\README.md" >nul
if errorlevel 1 goto failed
copy /Y "%BUILD_DIR%\ime_setup.exe" "%DEST_DIR%" >nul
if errorlevel 1 goto failed
copy /Y "%BUILD_DIR%\mzimeko.ime" "%DEST_DIR%" >nul
if errorlevel 1 goto failed

if exist archive.7z del archive.7z
"C:\7z2409-extra\7za.exe" a archive.7z "%DEST_DIR%\README.md" "%DEST_DIR%\ime_setup.exe" "%DEST_DIR%\mzimeko.ime"
if errorlevel 1 goto failed
copy /b "C:\Program Files\7-Zip\7z.sfx" + archive.7z "%OUTPUT%" >nul
if errorlevel 1 goto failed
del archive.7z
echo Created %OUTPUT%
pause
exit /b 0

:missing_build
echo Build outputs not found. Build the Windows targets first.
exit /b 1

:failed
echo Low-level setup packaging failed.
if exist archive.7z del archive.7z
exit /b 1
