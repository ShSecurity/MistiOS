@echo off
cd /d "%~dp0"
wsl bash -lc "python3 tests/static_test.py && python3 tests/qemu_test.py && python3 tests/vfs_test.py"
pause
