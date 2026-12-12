@echo off
gcc -std=c99 -Wall -Wextra -O2 -o simulator.exe src\main.c src\process.c src\queue.c src\scheduler.c src\quantum.c src\display.c src\metrics.c
if %errorlevel% neq 0 (
    echo Build failed.
    exit /b 1
)
echo Build OK: simulator.exe
