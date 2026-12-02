# Tarea 3 - Sistemas Operativos
## Simulador de almacenamiento secundario

### Descripción
Este programa simula la administración del almacenamiento secundario de un disco mediante tres mecanismos de asignación de archivos: contigua, enlazada e indexada.

El simulador permite crear y eliminar archivos, acceder a posiciones lógicas, observar los bloques físicos utilizados y calcular estadísticas del almacenamiento.

### Requisitos
- Sistema operativo Linux.
- Compilador G++.
- Compatibilidad con C++17.
- Biblioteca pthread.

### Compilación

Desde la carpeta del proyecto, ejecutar:

```bash
g++ -Wall -Wextra -std=c++17 main.cpp -o tarea3 -lpthread
```

### Ejecución

Ejecutar el programa mediante:

```bash
./tarea3
```

### Parámetros de entrada

Al iniciar, el programa solicita:

1. Tamaño del disco en MB.
2. Tamaño de cada bloque en KB.
3. Mecanismo de asignación:
   - 1: Contigua.
   - 2: Enlazada.
   - 3: Indexada.
4. Tamaño mínimo de los archivos en KB.
5. Tamaño máximo de los archivos en KB.

Los valores ingresados se utilizan para calcular la cantidad de bloques disponibles y generar archivos simulados de tamaños aleatorios dentro del rango indicado.

### Mecanismos de asignación

**1. Asignación contigua**

Los bloques de cada archivo se almacenan en posiciones consecutivas del disco. Para crear un archivo se busca un espacio libre suficientemente grande y continuo.

Este mecanismo puede presentar fragmentación externa cuando existen bloques libres separados que no permiten almacenar un archivo completo.

**2. Asignación enlazada**

Los bloques de un archivo pueden encontrarse en distintas posiciones del disco. Cada bloque reserva 4 bytes para almacenar la dirección del siguiente bloque.

El último bloque contiene el valor -1, indicando el final de la cadena.

**3. Asignación indexada**

Cada archivo utiliza un bloque adicional como bloque índice. Este se reserva como ocupado en el disco y contiene las direcciones físicas de los bloques de datos mediante una tabla auxiliar en memoria.

Para acceder a un dato se consulta primero el bloque índice y luego el bloque de datos.

### Funcionamiento de la simulación

- Se intenta crear un archivo nuevo cada 2 segundos.
- El tamaño de cada archivo se selecciona aleatoriamente dentro del rango ingresado.
- Desde los primeros 30 segundos, cada 5 segundos se realiza un mantenimiento.
- Durante el mantenimiento se elimina un archivo aleatorio y se accede a una posición lógica aleatoria de otro archivo.
- Se informa la ubicación física del bloque y la cantidad de accesos realizados.
- Se calcula la fragmentación externa del disco.
- La fragmentación externa solamente impide nuevas asignaciones cuando se utiliza el mecanismo contiguo.
- La simulación termina cuando no existe espacio suficiente para crear otro archivo o cuando la fragmentación externa impide una asignación contigua.

### Estadísticas finales

Al finalizar, el programa muestra:

- Porcentaje de utilización del disco.
- Cantidad de archivos creados.
- Cantidad de archivos eliminados.
- Cantidad de archivos restantes.
- Bloques ocupados y libres.
- Fragmentación externa.
- Total de accesos a bloques.
- Cantidad de operaciones de acceso.
- Promedio de accesos por operación.

### Decisiones de diseño

- El disco se representa mediante un vector de bloques, donde cada posición indica si está libre u ocupada.
- Los archivos se representan mediante una estructura que almacena su identificador, tamaño, bloques asignados y cantidad de accesos.
- Se utilizan estructuras auxiliares para representar los enlaces y las tablas de índices.
- Los archivos son simulados en memoria; no se crean archivos físicos en el sistema operativo.
- Se utiliza generación de números aleatorios para determinar los tamaños de los archivos y las operaciones de mantenimiento.
- Se consideran los 4 bytes utilizados por los punteros en la asignación enlazada y el bloque adicional requerido por la asignación indexada.
