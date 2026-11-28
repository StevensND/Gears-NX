@echo off
call "%~dp0pc_env.bat" || exit /b 1
rem gears-nx: this repository's SDK, configured in out\host (the generator lands in sdk\out\win-amd64\rexglue.exe).
cmake -S "%~dp0..\sdk" -B "%~dp0..\out\host" -G Ninja -DCMAKE_BUILD_TYPE=Release %REX_CMAKE_COMPILERS% -DREXGLUE_ENABLE_TRACY=OFF
