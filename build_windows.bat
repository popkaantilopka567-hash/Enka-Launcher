@echo off
setlocal
REM ---- Edit this to your Qt install (MSVC kit), e.g. C:\Qt\6.7.2\msvc2019_64 ----
if "%QT_DIR%"=="" set QT_DIR=C:\Qt\6.7.2\msvc2019_64

REM Run from "x64 Native Tools Command Prompt for VS" (or any shell with cl.exe + cmake in PATH)
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%QT_DIR% || goto :err
cmake --build build || goto :err

if exist dist rmdir /s /q dist
mkdir dist
copy build\bin\EnkaLauncher.exe dist\ >nul
"%QT_DIR%\bin\windeployqt.exe" --qmldir qml --release --no-translations --no-system-d3d-compiler dist\EnkaLauncher.exe || goto :err

echo.
echo Done: dist\EnkaLauncher.exe
exit /b 0
:err
echo Build failed.
exit /b 1
