# Plan de pruebas y experimentación

**Estado:** la compilación y verificación estática pasaron. Todos los escenarios QEMU están pendientes de ejecución; la tabla contiene resultados esperados, no mediciones reales.

| ID | Prueba | Procedimiento | Resultado esperado |
|---|---|---|---|
| E01 | ELF y arranque | `python3 tests/static_test.py`; `./ejecutar.sh` | ELF32, cabecera Multiboot válida; prompt misti> |
| E02 | Shell/E/S | `help`, teclado VGA y serie | lista y eco de comandos |
| E03 | PCB | `spawn demo 500 2`, `ps`, `pause PID`, `resume PID`, `kill PID` | READY/PAUSED/DEAD y PID válido |
| E04 | Threads | `thread PID`, `group PID`, `group TID` | misma página, distintas pilas/PID |
| E05 | RR/FCFS/SJF/PRIO | `sched POLICY`, `bench`, esperar, `metrics` | tres PCB DEAD, métricas en ticks |
| E06 | Semáforo | `syncdemo`, esperar, `counter` | 20 incrementos |
| E07 | Paginación | `alloc`, `pages`, `free SLOT`, repetir free | dirección VA/PA, liberación, rechazo doble |
| E08 | VFS | `write nota texto`, `cat nota`, `ls`, `rm nota` | contenido, listado y ausencia tras borrar |
| E09 | Deadlock | `sched rr`, `deadlock`, esperar, `detect`, `recover`, `detect` | ciclo, víctima terminada, ciclo ausente |
| E10 | Extras | `top`, `log`, `theme amber`, `uptime`, `selftest` | datos, eventos, color, segundos y 3/3 |
| E11 | Capacidad | crear 16 archivos incluyendo welcome.txt, intentar uno adicional | rechazo sin desbordamiento |
| E12 | Marco protegido | crear proceso, `pages`, `free SLOT` de GROUP | rechazo; no se libera página de tarea |

## Experimento comparativo de planificación

Arrancar desde cero para cada política; seleccionar política; ejecutar `bench` (90, 20 y 45 ticks de CPU con prioridades 8, 5 y 1 respectivamente); esperar a que finalicen; ejecutar `metrics`. Repetir tres veces. Registrar los ticks por PID; convertir a segundos dividiendo entre 100. No ejecutar otros trabajos durante la medición. La shell reserva aproximadamente la mitad de los ticks cuando hay trabajo disponible.

| Política | Respuesta promedio (ticks) | Retorno promedio (ticks) | CPU total (ticks) | Observaciones |
|---|---|---|---|---|
| RR | Pendiente | Pendiente | Pendiente | Distribución por turnos esperada |
| FCFS | Pendiente | Pendiente | Pendiente | Orden de llegada esperado |
| SJF | Pendiente | Pendiente | Pendiente | Trabajo corto primero esperado |
| PRIO | Pendiente | Pendiente | Pendiente | Prioridad numérica menor primero |

Respuesta = primer despacho − llegada. Retorno = finalización − llegada. CPU = ticks efectivos de servicio (no tiempo de espera). No comparar las métricas como si fueran de un SO comercial. La reserva de shell, los tiempos de interrupción y QEMU pueden alterar el tiempo de pared.

## Evidencia

Ejecutar `make test`, guardar el transcript generado y capturar la consola VGA en los pasos E01, E04, E06, E07, E08 y E09. Anotar fecha, versión de QEMU, anfitrión y resultados. Si un caso falla, incluir el error y reproducirlo; no marcarlo como aprobado sin verificar.
