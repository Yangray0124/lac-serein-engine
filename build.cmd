@echo off
setlocal
cd /d "%~dp0"
if not exist ThirdParty\WickedEngine\CMakeLists.txt (
 git clone --depth 1 --branch v0.72.106 https://github.com/turanszkij/WickedEngine.git ThirdParty/WickedEngine || exit /b 1
)
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 || exit /b 1
cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build Build --target HelloCube --parallel 5 || exit /b 1
