@echo off
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
echo.
echo Binarios en build\CyberRoomPro_artefacts\Release\VST3\ y build\CyberRoomProMeasure_artefacts\Release\
pause
