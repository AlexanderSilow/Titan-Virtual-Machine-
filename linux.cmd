@echo off
rem Bygger och startar Titan i Linux (WSL)

wsl --cd "%~dp0." cmake -B cmake-build-linux -DCMAKE_BUILD_TYPE=Release || goto error
wsl --cd "%~dp0." cmake --build cmake-build-linux -j4 || goto error
wsl --cd "%~dp0." ./cmake-build-linux/Titan
exit /b

:error
pause
