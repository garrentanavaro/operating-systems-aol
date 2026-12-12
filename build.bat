@echo off
rem Build tanpa make: jalankan build.bat dari folder ini.
gcc -std=c99 -Wall -Wextra -O2 -o simulator.exe src\main.c src\process.c src\queue.c src\scheduler.c
if %errorlevel% neq 0 (
    echo Build gagal.
    exit /b 1
)
echo Build berhasil: simulator.exe
