# MistiOS 1.0.0

![MistiOS](assets/logo.png)

Proyecto final de Sistemas Operativos · UNSA · VI ciclo · 2026-B.
Docente: MSc. Norman Patrick Harvey Arce.

**Kernel educativo x86 de 32 bits**, escrito en C freestanding y Assembly GNU. Arranque Multiboot v1, sin Linux ni Windows dentro del invitado. QEMU carga directamente `build/mistios.elf`. Consola VGA de texto y puerto serie; no es una interfaz web ni una aplicación alojada.

## Inicio rápido

Windows: instala QEMU desde https://www.qemu.org/download/, extrae el ZIP y ejecuta `Ejecutar_MistiOS.bat`. Se incluye el ELF compilado: no necesitas WSL para arrancarlo. En la ventana VGA, escribe `help` con el teclado; alternativamente usa la consola serie. No se instala nada en el disco físico.

Linux (Debian/Ubuntu):
```bash
sudo apt update
sudo apt install qemu-system-x86 gcc-multilib binutils make python3 git
./ejecutar.sh
```
Para compilar: `make clean all`. Para verificar el ELF: `python3 tests/static_test.py`. Para ejecutar pruebas reales: `make test`. En Windows con WSL Ubuntu instalado, `Compilar_WSL.bat` y `Probar_WSL.bat` realizan las operaciones equivalentes (instala también QEMU dentro de WSL para probar).

## Consola y disco virtual

El prompt muestra la ruta absoluta actual, por ejemplo, `misti:/prueba>`. `ls` indica
si un directorio está vacío. `ls -l [RUTA]` muestra la ruta consultada, los tipos de
entrada y los tamaños de archivo.

Los lanzadores crean `mistios-datos.img` al primer arranque. Es un disco IDE virtual de 1 MiB.
Reutiliza la imagen para conservar tus archivos. Cierra QEMU antes de copiarla como respaldo.
Cada cambio guarda una instantánea con suma de verificación y conserva la última instantánea
válida. Si arrancas sin disco, el VFS funciona en RAM y muestra `VFS: RAM only`.

- Las flechas izquierda y derecha, Inicio, Fin y Supr editan la línea. Las flechas arriba
  y abajo recorren ocho comandos recientes. `history` los muestra en pantalla.
- Tab completa comandos y rutas existentes cuando el prefijo tiene una sola coincidencia.
- `pwd`, `cd RUTA`, `ls [RUTA]`, `mkdir RUTA` y `rmdir RUTA` permiten navegar y crear
  directorios. `cd ..` sube un nivel. `rmdir` requiere un directorio vacío y fuera de uso.
- `touch`, `write`, `cat`, `rm`, `cp ORIGEN DESTINO` y `mv ORIGEN DESTINO` aceptan rutas
  absolutas o relativas. `cp` copia archivos y `mv` también mueve directorios. Usa nombres
  sin espacios y especifica una ruta de destino libre.
- `tree [RUTA]` muestra los subdirectorios y sus archivos. `df` indica el tipo de volumen,
  las entradas libres y el total de bytes de texto. `append RUTA TEXTO` añade una línea
  y conserva el contenido anterior.
- El volumen admite 16 entradas entre archivos y directorios, rutas de hasta 95 caracteres
  y archivos de texto de hasta 255 caracteres.

Para demostrar persistencia, ejecuta `mkdir /demo`, `write /demo/nota hola` y `reboot`.
Vuelve a abrir el lanzador y ejecuta `cat /demo/nota`. Debe mostrar `hola`.

## Demostración

1. `help`, `about`, `selftest` (se esperan 3/3 comprobaciones internas).
2. `sched rr`; `spawn demo 500 2`; `ps`; `thread 1` (sustituye 1 por el PID mostrado); `group 1`; `pause 1`; `resume 1`; `kill 1`.
3. `bench`; espera unos 4 segundos; `metrics`. Repite con `sched fcfs`, `sched sjf`, `sched prio` en un arranque limpio para comparar.
4. `mem`; `alloc`; `pages`; `free 0` (usa el slot devuelto, que podría no ser 0).
5. `write nota hola mundo`; `cat nota`; `ls`; `rm nota`.
6. `sched rr`; `syncdemo`; espera unos 2 segundos; `counter` (se espera 20).
7. `deadlock`; espera aproximadamente 1 segundo; `detect`; `ps`; `recover`; `detect` (se espera No deadlock).
8. `top`, `uptime`, `log`, `theme amber`, `theme green`, `theme white`.

## Cobertura y alcance

| Requisito | Implementación |
|---|---|
| Boot y kernel | Multiboot v1, GDT, IDT, PIC, PIT, entrada Assembly |
| Shell | Comandos con argumentos, teclado PS/2 consultado por polling, UART y VGA |
| Procesos/PCB | 15 tareas más shell, PID, estados, pila, grupo y página por grupo |
| Planificación | RR, FCFS, SJF y prioridad; shell recibe una reserva de CPU |
| Threads/sincronización | Pilas propias, página compartida por grupo, semáforo y dos mutex |
| Memoria | CR3/CR0 reales, páginas de 4 KiB, pool de 64 marcos, TLB invalidation |
| E/S | VGA, teclado PS/2, COM1 y temporizador PIT por IRQ |
| VFS | 16 entradas, directorios y persistencia IDE virtual; hasta 255 caracteres por archivo |
| Deadlocks | Grafo de espera de dos mutex, ciclo y recuperación por víctima |

Adicionales: monitor `top`, métricas y benchmark, bitácora circular, temas de consola, autodiagnóstico, tiempo de actividad.

**Límites deliberados:** todas las tareas se ejecutan en ring 0 en un espacio de direcciones común; la página por grupo permite observar recursos compartidos, pero no constituye aislamiento de procesos. El VFS usa un formato didáctico y funciona en RAM si se omite el disco virtual. La memoria usa un pool fijo y requiere 64 MiB en QEMU; no hay swapping ni ring 3. La consola es textual, no escritorio gráfico. FCFS y SJF mantienen el trabajo elegido hasta que bloquea o termina, salvo reserva de shell; prioridad usa menor número como mayor prioridad. No hay envejecimiento de prioridades. `metrics` muestra los PCB aún no reutilizados. La detección cubre ciclos de los dos mutex, no recursos arbitrarios. El teclado usa distribución US básica; el puerto serie es otra opción.

## Entregables

- `src/`: kernel y arranque; `Makefile`: compilación reproducible.
- `build/mistios.elf`: ejecutable invitado.
- `assets/`: logo SVG y PNG.
- `docs/`: informe, manual, presentación, guion y plan de pruebas.
- `tests/`: validación estática, integración QEMU y pruebas del VFS persistente.
- `MistiOS.git.bundle`: repositorio Git local exportado. Para clonarlo: `git clone MistiOS.git.bundle MistiOS-repo`.

## Estado de verificación

El ELF se recompiló con GCC y LD y pasó la validación estática. `make test` ejecuta la
suite original y las pruebas de edición de consola, directorios y persistencia en QEMU.
Las pruebas usan una imagen temporal independiente de los archivos del usuario.

El informe técnico y el manual de `docs/` cubren la versión actual. El informe
incluye la matriz de los nueve requisitos del docente y las referencias al código.
El manual registra los 44 comandos. El plan de pruebas y el registro de verificación
describen cómo se comprobaron las funciones. Consulte la carpeta `Evidencia/` del ZIP
completo para ver los resultados. La presentación actualizada se conserva en Slides.
