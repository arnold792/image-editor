@echo off
setlocal

set BUILD_TYPE=%1
if "%BUILD_TYPE%"=="" set BUILD_TYPE=Release

set BUILD_DIR=build
set INSTALL_DIR=install

echo Building Pro Image Editor (%BUILD_TYPE%)...

:: Create build directory
if not exist %BUILD_DIR% mkdir %BUILD_DIR%
cd %BUILD_DIR%

:: Configure with CMake
cmake .. ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ^
    -DBUILD_TESTS=ON ^
    -DENABLE_PROFILING=OFF

:: Build
cmake --build . --config %BUILD_TYPE% -j %NUMBER_OF_PROCESSORS%

:: Install
cmake --install . --config %BUILD_TYPE%

echo Build complete!
echo Run: %INSTALL_DIR%\bin\ProImageEditor.exe

cd ..
endlocal
