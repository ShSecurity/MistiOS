# Guion de exposición

1. Buenos días, ingeniero y compañeros. Presentamos MistiOS, un kernel educativo inspirado en Arequipa. Nuestro objetivo es demostrar los conceptos del curso mediante un sistema que arranca en una máquina virtual.
2. La guía establece nueve módulos. Nuestro diseño usa Assembly para el arranque e interrupciones, C para la lógica, GCC y QEMU. El anfitrión no ejecuta los comandos como procesos propios: QEMU ejecuta el kernel invitado.
3. Primero, Multiboot carga el ELF en memoria; configuramos la GDT, una pila, la tabla de interrupciones y el temporizador. Mostramos el prompt con `help`.
4. A continuación, un PCB conserva PID, estado, prioridad, ticks y pila. Con `spawn` creamos un trabajo y con `ps` observamos su estado. Con `thread` creamos otro contexto del mismo grupo y verificamos su página compartida.
5. En planificación se cambia entre Round Robin, primero en llegar, trabajo más corto y prioridad. El temporizador guarda y restaura registros; mostramos `bench` y `metrics`. La shell conserva una reserva de tiempo para que la demostración siga siendo interactiva.
6. En sincronización, dos hilos incrementan un contador protegido por un semáforo. Mostramos el valor esperado de veinte cuando ambos finalizan.
7. En memoria configuramos el directorio de páginas y activamos paginación real. Con `alloc` y `pages` vemos la traducción; con `free` liberamos el marco.
8. La entrada y salida utiliza VGA, teclado, serie y temporizador. El sistema de archivos está en RAM: creamos un archivo con `write` y comprobamos con `cat`.
9. Finalmente, dos tareas intentan adquirir mutex en orden opuesto. `detect` busca un ciclo y `recover` termina una víctima para liberar el recurso. Repetimos `detect` y comprobamos que no queda el ciclo.
10. Además, incluimos monitor, métricas, bitácora, temas y autodiagnóstico. Nuestro sistema es educativo: no ofrece aislamiento de usuario ni persistencia en disco. Presentamos el estado real de pruebas, sin confundir resultados esperados con observados. Muchas gracias; quedamos atentos a sus preguntas.

## Preguntas probables
- ¿Es un sistema operativo o una aplicación? Kernel freestanding que inicia en QEMU sin un SO invitado previo.
- ¿Por qué no tiene aislamiento? Todos los contextos están en ring 0 y comparten CR3; implementar ring 3 requeriría TSS, llamadas al sistema y directorios por proceso.
- ¿Qué hace el PCB? Conserva el contexto y metadatos para cambiar de tarea.
- ¿Qué diferencia hay entre proceso e hilo? Un proceso lógico tiene un grupo y página de datos; el hilo comparte ese grupo y tiene pila y contexto propios.
- ¿Cómo se detecta un deadlock? Se sigue el enlace tarea bloqueada → dueño de mutex; repetir un nodo implica ciclo.
- ¿Qué ocurre al reiniciar? Se pierden los datos de RAM, incluido el VFS y los logs.
