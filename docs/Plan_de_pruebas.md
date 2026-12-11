# Plan y resultados de pruebas de MistiOS 1.0.0

## Preparación

Desde MistiOS, ejecute `make all`, `python3 tests/static_test.py` y `make test`.
En Windows con WSL, use `Probar_WSL.bat` para la validación estática y las suites
de integración y persistencia. Las pruebas usan imágenes temporales. Para repetir
la demostración del manual, use el disco virtual de la sesión de QEMU.

## Casos y criterios de aceptación

| Caso | Acción | Resultado observado |
|---|---|---|
| T01 Arranque | Prueba estática y carga del kernel en QEMU | ELF32 i386 válido, Multiboot y prompt visible |
| T02 Shell y E/S | Ejecutar ayuda, editar una línea y usar teclado, VGA y serie | Se aceptaron entradas y se verificó la salida |
| T03 PCB | Crear una tarea larga, pausarla, consultar, reanudar y terminar | Se verificaron PID y cambios de estado |
| T04 Hilos | Crear un hilo y consultar ambos con group | Comparten la página de grupo |
| T05 Planificación | Ejecutar bench y metrics con RR, FCFS, SJF y PRIO | Las cuatro políticas terminaron los trabajos |
| T06 Semáforo | Ejecutar syncdemo y esperar a que termine | counter mostró 20 |
| T07 Paginación | Reservar, listar, verificar el límite y liberar | Se verificaron 64 marcos y restitución del slot |
| T08 VFS | Crear carpetas, escribir, añadir, copiar, mover, listar y eliminar | Se verificaron contenido, rutas y cambios |
| T09 Deadlock | Iniciar el escenario, detectar, recuperar y volver a detectar | Se detectó el ciclo y luego apareció No deadlock |
| T10 Diagnóstico | Ejecutar selftest, top, status, log, theme y uptime | Autodiagnóstico 3/3, estados y eventos visibles |
| T11 Persistencia | Escribir, reiniciar y leer con la misma imagen | El texto se mantuvo completo |
| T12 Recuperación del volumen | Dañar el banco más reciente en un disco de prueba | Se recuperó la instantánea previa |
| T13 Capacidad de archivos | Alcanzar el límite del VFS y verificar escritura de 255 caracteres | Capacidad limitada y contenido íntegro en pruebas |
| T14 Catálogo | Comparar los comandos ejecutados con commands[] del kernel | 44 de 44 nombres ejecutados |

## Experimento de CPU

El benchmark registró tres arranques limpios por política y tres trabajos en cada
corrida. La respuesta mide ticks desde la llegada al primer despacho. El retorno
mide desde la llegada al fin de la tarea. El conjunto de trabajos consumió 155
ticks de CPU por corrida.

| Política | Respuesta media (ticks) | Retorno medio (ticks) |
|---|---:|---:|
| RR | 3,00 | 220,00 |
| FCFS | 135,33 | 238,67 |
| SJF | 58,67 | 162,00 |
| PRIO | 75,33 | 178,67 |

## Evidencia

Consulte la carpeta Evidencia, junto a MistiOS en el ZIP completo. El archivo
prueba-todos-los-comandos.txt registra el barrido de la shell. pruebas-rutas-wsl.txt
y pruebas-rutas-windows.txt registran las pruebas de navegación y persistencia.
benchmark.tsv conserva las mediciones por PID. Las capturas muestran la salida real
de QEMU durante la demostración técnica.
