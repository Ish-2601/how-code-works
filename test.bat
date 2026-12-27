@echo off
rem Checks that the machine and the compiler give the right answers.
set EMSDK=C:\Projects\emsdk
cd /d "%~dp0"
set EMSDK_QUIET=1
call "%EMSDK%\emsdk_env.bat"
if not exist build mkdir build
call em++ -std=c++20 -Wall tests\test.cpp src\machine.cpp src\compiler.cpp -o build\test.js && node build\test.js
