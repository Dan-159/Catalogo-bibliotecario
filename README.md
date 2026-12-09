# Catálogo Bibliotecario (ABB, AVL y Árbol B+)

Sistema de catálogo bibliotecario desarrollado en **C (estilo C89)** sin dependencias de contenedores externos, diseñado para gestionar registros de libros y comparar el rendimiento entre un Árbol Binario de Búsqueda (ABB) sin balancear, un árbol **AVL** indexado por ISBN y un **árbol B+ de orden 4** indexado por clave compuesta `(año, ISBN)`.

## Características principales

* **Gestión integral en memoria:** Alta, baja, modificación y consulta de libros durante la ejecución, compartiendo un único registro `Libro` en memoria entre las tres estructuras para evitar duplicación de datos.
* **Validación normativa ISBN-13 (ISO 2108):** La función `esISBN13Valido()` verifica 13 dígitos (ignorando guiones y espacios), prefijo `978` o `979` y el dígito de control oficial en altas manuales y cargas masivas.
* **Carga masiva desde CSV:** La opción 14 importa lotes de libros desde un archivo CSV (por defecto `datos_prueba.csv` con 1 000 registros válidos) sincronizando los tres índices automáticamente.
* **Búsqueda y listado por ISBN (AVL):** Localización eficiente en $O(\log n)$ y listado ordenado lexicográficamente mediante recorrido inorden.
* **Consultas por rango de años (Árbol B+):** Búsqueda inclusiva en intervalos de años recorriendo las hojas enlazadas del árbol B+ de orden 4 en $\Theta(\log n + k)$.
* **Búsqueda por autor (ABB):** Recorrido completo del ABB en $\Theta(n)$ con coincidencia exacta (sensible a mayúsculas y minúsculas).
* **Métricas, caso degenerado y benchmark reproducible:** Visualización de recorridos (inorden, preorden y postorden), alturas, rotaciones acumuladas del AVL (LL, RR, LR y RL), caso degenerado con 7 ISBN ascendentes, pruebas automáticas integradas y arnés de medición empírica (`medicion_tiempo.c`).

> **Nota sobre el alcance actual:** Los cambios realizados durante la sesión viven en memoria (se admite importación desde CSV, pero no guardado de vuelta a disco ni base de datos), y la consulta por autor recorre el ABB de forma secuencial.

---

## Estructura del proyecto

* `libro.h` — Definición de la estructura `Libro` (`isbn`, `titulo`, `autor`, `anio`) y tamaños de búfer (`ISBN_TAM = 20`, `TITULO_TAM = 100`, `AUTOR_TAM = 100`).
* `abb.h` / `abb.c` — Índice de referencia por ISBN sin balancear (`insertarABB`, `buscarABB`, `eliminarABB`, recorridos, `contarNodosABB`, `alturaABB`, `mostrarPorAutorABB`, `liberarCatalogoABB`).
* `avl.h` / `avl.c` — Índice principal balanceado por ISBN con conteo de rotaciones (`insertarAVL`, `buscarAVL`, `eliminarAVL`, `reequilibrarAVL` para casos LL, RR, LR y RL, recorridos, estadísticas y liberación).
* `bplus.h` / `bplus.c` — Índice secundario por clave compuesta `(año, ISBN)` de orden 4 (`insertarBPlus`, `buscarBPlus`, `eliminarBPlus`, `consultarRangoBPlus`, `mostrarHojasBPlus`, métricas, `validarBPlus` y liberación).
* `main.c` — Menú interactivo de consola, validación ISBN-13, carga masiva desde CSV, sincronización entre los tres índices y liberación ordenada de memoria.
* `datos_prueba.csv` — Conjunto de prueba con 1 000 libros (formato `isbn,titulo,autor,anio`) y códigos ISBN-13 válidos ISO 2108.
* `medicion_tiempo.c` — Arnés reproducible e independiente (con su propio `main()`) para medir tiempos, consumo real de memoria y verificar cero fugas usando sin modificar `abb.c`, `avl.c` y `bplus.c`.
* `tiempo_mediana.csv` — Resultados empíricos generados por `medicion_tiempo.c` (mediana de 5 corridas, 3 en el ABB cuadrático, y resumen de memoria).

---

## Compilación y ejecución

### 1. Programa principal en Dev-C++ (Windows)
1. Abre **Dev-C++** y crea un proyecto de consola en **C** (`Archivo > Nuevo > Proyecto > Console Application > C Project`).
2. Guarda el proyecto (`.dev`) en la misma carpeta donde están los archivos fuente y `datos_prueba.csv`.
3. Elimina el `main.c` vacío inicial y agrega únicamente los 8 archivos del programa principal: `main.c`, `libro.h`, `abb.h`, `abb.c`, `avl.h`, `avl.c`, `bplus.h` y `bplus.c` (`Proyecto > Añadir al proyecto`).
4. **Importante:** No agregues `medicion_tiempo.c` ni los archivos `.csv` al proyecto (tiene su propio `main()` y causaría conflicto). Basta con dejar `datos_prueba.csv` en la misma carpeta del ejecutable.
5. Compila y ejecuta con `F11` (`Ejecutar > Compilar y ejecutar`).

### 2. Programa principal en consola con GCC (C89 estricto)
```bash
gcc -std=c89 -Wall -Wextra -pedantic main.c abb.c avl.c bplus.c -o catalogo
./catalogo
```

### 3. Arnés de medición reproducible (`medicion_tiempo.c`)
Compilación y ejecución aparte del programa principal (Windows MinGW/MSYS2):
```bash
gcc -O2 -Wall -Wextra -Wl,--stack,33554432 medicion_tiempo.c abb.c avl.c bplus.c -o medicion_tiempo.exe
medicion_tiempo.exe > tiempo_mediana.csv
```
Verificación de memoria y cero fugas:
```bash
gcc -O2 -Wall -Wextra -DMEM_WRAP -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=free -Wl,--stack,33554432 medicion_tiempo.c abb.c avl.c bplus.c -o medicion_mem.exe
medicion_mem.exe --mem
```

---

## Opciones del menú interactivo

* **1–4 (Gestión de libros):** Registrar libro (con validación ISBN-13), eliminar libro, modificar libro (reestructurando el B+ si cambia el año) y buscar libro por ISBN en el AVL.
* **5–7 (Consultas):** Listar libros ordenados por ISBN (inorden del AVL), consultar libros por rango de años inclusivo (B+) y buscar libros por autor (ABB).
* **8–13 (Estructuras y pruebas):** Mostrar recorridos de ABB y AVL, consultar alturas y rotaciones acumuladas del AVL, comparar caso degenerado (7 ISBN ascendentes), ejecutar pruebas automáticas del AVL, mostrar hojas enlazadas del B+ y ejecutar pruebas automáticas del B+.
* **14 (Carga masiva):** Cargar libros desde un archivo CSV (`datos_prueba.csv` por defecto, 1 000 libros).
* **0:** Salir y liberar todos los recursos de forma segura.

---

## Resumen de resultados empíricos y memoria (`tiempo_mediana.csv`)

* **Caso degenerado frente a balanceo:** Con 7 ISBN ascendentes, el ABB alcanza altura `7` y el AVL conserva altura `3` (4 rotaciones). En el arnés reproducible con `32 768` claves ascendentes, el ABB colapsa a altura `32 768` (`571,8 µs` por inserción y `1 001,7 µs` al eliminar desde el máximo), mientras que el AVL conserva altura `16` (`0,46 µs` por inserción, `32 752` rotaciones) y el B+ mantiene altura `14` (`4,18 µs` por inserción).
* **Búsquedas aleatorias y consultas por rango (`n = 262 144`):** En búsquedas aleatorias, el B+ (`2,27 µs`, altura `12`) supera al AVL (`3,79 µs`, altura `22`) y al ABB (`3,99 µs`, altura `48`) gracias a su localidad de caché. En consultas por rango inclusivo (`k = 1` a `k = 1 000`), el B+ recorre sus hojas enlazadas en `0,09 µs` a `8,58 µs` frente a `29–40 ms` del recorrido inorden con filtro en AVL.
* **Consumo de memoria y cero fugas:** `sizeof(Libro)` es `224 B`, y los tamaños base de estructuras son `24 B` (`NodoABB`), `32 B` (`NodoAVL` y `ClaveBPlus`) y `184 B` (`NodoBPlus`). Con `n = 262 144` registros (excluyendo `Libro`), el gasto por entrada es `24,0 B` en ABB, `32,0 B` en AVL y `119,2 B` aleatorios / `184,0 B` ascendentes en B+ (ocupación `77,8 %` y `66,7 %`). Las `45` corridas instrumentadas confirmaron `0 bytes` fugados.

---

## Autores

* **Abarca Guerrero, Lao Eduardo** (25200060)
* **Apari Malpartida, Juan Miguel** (25200062)
* **Barrios Cabrera, Daniel Emiliano** (25200186)
* **Flores Quiliche, Renzo** (25200189)
