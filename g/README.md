*Este proyecto ha sido creado como parte del currículo de 42 por jcamarer.*
 
# Codexion
 
## Descripción
 
**Codexion** es una simulación de concurrencia escrita en C que representa a un grupo de personas programando ("coders") sentadas en un hub circular de co-working, compitiendo por un número limitado de **dongles USB** compartidos para poder compilar su código.
 
Cada persona alterna entre tres estados — **compilar**, **depurar** y **refactorizar** — y necesita dos dongles (el de su izquierda y el de su derecha) al mismo tiempo para poder compilar. El objetivo es que ninguna persona se quede sin compilar durante demasiado tiempo (lo que provocaría su "agotamiento" / *burnout*), mientras se evitan interbloqueos, inanición y condiciones de carrera.
 
Es una variante del clásico problema de los **filósofos comensales**, resuelto mediante hilos POSIX (`pthread`), mutexes, variables de condición y una cola de prioridad (heap) propia para arbitrar el acceso a los dongles según una política **FIFO** o **EDF** (*Earliest Deadline First*).
 
## Instrucciones
 
### Compilación
 
```bash
make            # compila el proyecto y genera el binario "codexion"
make clean      # elimina los archivos objeto
make fclean     # elimina los archivos objeto y el binario
make re         # recompila desde cero
```
 
El binario se compila con `cc` y las flags `-Wall -Wextra -Werror -pthread`.
 
### Ejecución
 
```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```
 
| Argumento | Descripción |
|---|---|
| `number_of_coders` | Número de personas que programan (y de dongles) |
| `time_to_burnout` | Milisegundos sin empezar a compilar antes de agotarse |
| `time_to_compile` | Milisegundos que dura la compilación |
| `time_to_debug` | Milisegundos que dura la depuración |
| `time_to_refactor` | Milisegundos que dura la refactorización |
| `number_of_compiles_required` | Nº de compilaciones que debe completar cada persona antes de parar la simulación |
| `dongle_cooldown` | Milisegundos de enfriamiento de un dongle tras ser liberado |
| `scheduler` | Política de arbitraje: `fifo` o `edf` |
 
Ejemplo:
 
```bash
./codexion 5 800 200 200 200 5 50 fifo
```
 
Cada cambio de estado se imprime por pantalla con el formato `timestamp_in_ms X <evento>` (p. ej. `402 1 is refactoring`).
 
## Recursos
 
- Documentación de la API de hilos POSIX (`pthread_create`, `pthread_mutex_t`, `pthread_cond_t`, `pthread_cond_wait`, `pthread_cond_broadcast`).
- El clásico problema de los **filósofos comensales** (Dijkstra) como base conceptual para el reparto de recursos compartidos entre vecinos.
- Documentación de `gettimeofday()` para la medición de tiempo en milisegundos.
- Conceptos de colas de prioridad (min-heap) para implementar la planificación FIFO/EDF.

**Uso de IA:** se ha utilizado una herramienta de IA como apoyo puntual para resolver dudas conceptuales sobre condiciones de carrera y variables de condición, y para revisar la lógica de algunas funciones ya escritas (por ejemplo, la implementación del heap y el manejo del cooldown de los dongles). La IA no ha generado directamente ninguna función del proyecto, sino que se ha usado para contrastar ideas y detectar posibles errores antes de probarlos manualmente.
 
## Blocking cases handled
 
- **Prevención de interbloqueos (condiciones de Coffman):** las personas con `id` par toman primero el dongle izquierdo y luego el derecho, mientras que las de `id` impar hacen lo contrario. Esto rompe la espera circular simétrica que causaría un interbloqueo si todas las personas solicitaran los dongles en el mismo orden.
- **Prevención de inanición:** el acceso a cada dongle se gestiona mediante una cola de prioridad (`t_heap`) en lugar de una simple señal de "quien llegue antes se lo lleva sin orden". Con `fifo` se respeta estrictamente el orden de llegada de las solicitudes; con `edf` se prioriza a quien tiene el deadline de agotamiento más cercano, evitando que una persona quede siempre relegada.
- **Gestión del cooldown:** tras liberar un dongle (`release_dongle`), este queda marcado como no disponible hasta que transcurre `dongle_cooldown`. La persona que lo solicita comprueba este tiempo dentro de la sección crítica y espera (liberando el mutex mientras lo hace) antes de poder tomarlo de nuevo.
- **Detección precisa del agotamiento:** un hilo `monitor` independiente recorre periódicamente a todas las personas comprobando `get_time() - last_compile_start` frente a `time_to_burnout`, con una espera corta (`usleep(1000)`) entre comprobaciones para cumplir el margen de 10 ms exigido.
- **Serialización del log:** toda salida por pantalla pasa por `print_status`, que protege el `printf` con `print_mutex`, garantizando que dos mensajes de estado nunca se entremezclen en una misma línea.
## Thread synchronization mechanisms
 
- **`pthread_mutex_t` por dongle (`dongle->mutex`):** protege el estado (`status`), la cola de solicitudes (`heap`) y el instante de última liberación (`last_release_time`) de cada dongle, evitando que dos personas lo tomen a la vez.
- **`pthread_cond_t` por dongle:** las personas que esperan un dongle quedan bloqueadas en `pthread_cond_wait` hasta que quien lo libera hace `pthread_cond_broadcast`, evitando *busy waiting* activo mientras se comprueba si les corresponde el turno según el heap.
- **`pthread_mutex_t` por persona (`coder->mutex`):** protege los datos propios de cada persona (`compile_counter`, `last_compile_start`), que son leídos tanto por el hilo de la propia persona como por el hilo `monitor`.
- **`print_mutex` compartido:** asegura una comunicación segura entre todas las personas y el monitor al escribir en la salida estándar, de forma que los mensajes de estado nunca se solapan.
- **`stop_mutex` + `stop_flag`:** mecanismo para comunicar el fin de la simulación entre `monitor` y el resto de hilos. Cada persona consulta `check_stop` antes de la espera de un dongle y mientras lo espera, y el monitor hace `pthread_cond_broadcast` sobre todos los dongles para despertar a quienes estén esperando y que puedan terminar limpiamente.
- **Ejemplo de evitación de condición de carrera:** en `request_dongle`, la inserción en el heap, la comprobación de si el dongle está disponible y la extracción del heap se realizan siempre dentro de la sección protegida por `dongle->mutex`, de modo que ninguna otra persona puede modificar el heap o el estado del dongle a mitad de la operación.
