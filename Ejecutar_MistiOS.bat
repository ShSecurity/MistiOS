@echo off
setlocal
cd /d "%~dp0"
set "QEMU=qemu-system-i386.exe"
where "%QEMU%" >nul 2>&1 && goto run
if exist "%ProgramFiles%\qemu\qemu-system-i386.exe" (
 set "QEMU=%ProgramFiles%\qemu\qemu-system-i386.exe"
 goto run
)
if exist "%ProgramFiles%\qemu\qemu-system-x86_64.exe" (
 set "QEMU=%ProgramFiles%\qemu\qemu-system-x86_64.exe"
 goto run
)
where qemu-system-x86_64.exe >nul 2>&1
if not errorlevel 1 (
 set "QEMU=qemu-system-x86_64.exe"
 goto run
)
 echo Instala QEMU desde https://www.qemu.org/download/ y vuelve a ejecutar.
 pause
 exit /b 1
:run
if not exist "build\mistios.elf" (
 echo Falta build\mistios.elf. Usa Compilar_WSL.bat.
 pause
 exit /b 1
)
"%QEMU%" -m 64M -kernel "build\mistios.elf" -serial stdio -no-reboot
if errorlevel 1 pause
