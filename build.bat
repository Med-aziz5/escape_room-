@echo off
set PATH=C:\raylib\w64devkit\bin;%PATH%
gcc src/*.c -o game.exe -Wall -Iinclude -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
if %errorlevel%==0 game.exe
pause
