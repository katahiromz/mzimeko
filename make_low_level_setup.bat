@echo off
set "VERSION=1.0.0"
set "DEST_DIR=mzimeko-%VERSION%-LL-setup"
set "OUTPUT=mzimeko-%VERSION%-LL-setup.exe"

set "BUILD32=build32\src\Release"
set "BUILD64=build64\src\Release"
if not exist "%BUILD32%\ime_setup32.exe" goto missing_build
if not exist "%BUILD64%\ime_setup64.exe" goto missing_build
if not exist "%BUILD32%\mzimeko.ime" goto missing_build
if not exist "%BUILD64%\mzimeko.ime" goto missing_build

if not exist "%DEST_DIR%" mkdir "%DEST_DIR%"
if errorlevel 1 goto failed
copy /Y README.md "%DEST_DIR%\README.md" >nul
if errorlevel 1 goto failed
if not exist "%DEST_DIR%\x86" mkdir "%DEST_DIR%\x86"
if errorlevel 1 goto failed
if not exist "%DEST_DIR%\x64" mkdir "%DEST_DIR%\x64"
if errorlevel 1 goto failed
copy /Y "%BUILD32%\ime_setup32.exe" "%DEST_DIR%" >nul
if errorlevel 1 goto failed
copy /Y "%BUILD64%\ime_setup64.exe" "%DEST_DIR%" >nul
if errorlevel 1 goto failed
copy /Y "%BUILD32%\mzimeko.ime" "%DEST_DIR%\x86" >nul
if errorlevel 1 goto failed
copy /Y "%BUILD64%\mzimeko.ime" "%DEST_DIR%\x64" >nul
if errorlevel 1 goto failed

if exist archive.7z del archive.7z
"C:\7z2409-extra\7za.exe" a archive.7z "%DEST_DIR%\*.*" "%DEST_DIR%\x86\*.*" "%DEST_DIR%\x64\*.*"
if errorlevel 1 goto failed
copy /b "C:\Program Files\7-Zip\7z.sfx" + archive.7z "%OUTPUT%" >nul
if errorlevel 1 goto failed
del archive.7z
echo Created %OUTPUT%
pause
exit /b 0

:missing_build
echo Build both Win32 and x64 Windows targets first.
exit /b 1

:failed
echo Low-level setup packaging failed.
if exist archive.7z del archive.7z
exit /b 1
