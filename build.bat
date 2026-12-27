@echo off
rem Turns the C++ in src\ into site.js, which the web page loads.
rem If you move Emscripten, change the next line.
set EMSDK=C:\Projects\emsdk

cd /d "%~dp0"
set EMSDK_QUIET=1
call "%EMSDK%\emsdk_env.bat"

call em++ -std=c++20 -Os -Wall ^
  src\main.cpp src\page.cpp src\draw.cpp src\sound.cpp src\runner.cpp src\machine.cpp src\compiler.cpp ^
  src\part0_intro.cpp src\part1_planet.cpp src\part2_switches.cpp src\part3_adding.cpp ^
  src\part4_machine.cpp src\part5_programs.cpp src\part6_compiler.cpp src\part7_ladder.cpp src\editor.cpp ^
  -sSINGLE_FILE=1 -sENVIRONMENT=web -sEXPORTED_FUNCTIONS=_main,_free,_malloc ^
  -o site.js
if errorlevel 1 (echo Build failed. The first error above is usually the real one.) else (echo Built site.js. Open index.html to see it.)
