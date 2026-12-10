@echo off
cd /d "%~dp0"
wsl bash -lc "make clean all && python3 tests/static_test.py"
if errorlevel 1 echo Instala WSL Ubuntu y gcc-multilib, binutils, make, python3.
pause
