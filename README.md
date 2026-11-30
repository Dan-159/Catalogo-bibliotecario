# Catálogo Bibliotecario (ABB, AVL y Árbol B+)

Sistema de catálogo bibliotecario desarrollado en **C (estilo C89)** sin dependencias de contenedores externos, diseñado para gestionar registros de libros y comparar el rendimiento entre un Árbol Binario de Búsqueda (ABB) sin balancear, un árbol **AVL** indexado por ISBN y un **árbol B+ de orden 4** indexado por clave compuesta `(año, ISBN)`.

## Características principales

* **Gestión integral en memoria:** Alta, baja, modificación y consulta de libros durante la ejecución, compartiendo un único registro `Libro` en memoria entre las tres estructuras para evitar duplicación de datos.
* **Búsqueda y listado por ISBN (AVL):** Localización eficiente en $O(\log n)$ y listado ordenado lexicográficamente mediante recorrido inorden.
* **Consultas por rango de años (Árbol B+):** Búsqueda inclusiva en intervalos de años recorriendo las hojas enlazadas del árbol B+ de orden 4 en $\Theta(\log n + k)$.
* **Búsqueda por autor (ABB):** Recorrido completo del ABB en $\Theta(n)$ con coincidencia exacta (sensible a mayúsculas y minúsculas).
* **Métricas, caso degenerado y pruebas:** Visualización de recorridos (inorden, preorden y postorden), alturas, conteo de nodos/hojas, rotaciones acumuladas del AVL (LL, RR, LR y RL), demostración del caso degenerado con 7 ISBN ascendentes y pruebas automáticas integradas para AVL y B+.

> **Nota sobre el alcance actual:** Los datos residen únicamente en memoria durante la ejecución (no hay persistencia en archivos ni base de datos), no se valida el dígito verificador normativo de ISBN-13 y la consulta por autor recorre el ABB de forma secuencial.

---

## Estructura del proyecto

* `libro.h` — Definición de la estructura `Libro` (`isbn`, `titulo`, `autor`, `anio`) y tamaños de búfer (`ISBN_TAM = 20`, `TITULO_TAM = 100`, `AUTOR_TAM = 100`).
* `abb.h` / `abb.c` — Índice de referencia por ISBN sin balancear (`insertarABB`, `buscarABB`, `eliminarABB`, recorridos, `contarNodosABB`, `alturaABB`, `mostrarPorAutorABB`, `liberarCatalogoABB`).
* `avl.h` / `avl.c` — Índice principal balanceado por ISBN con conteo de rotaciones (`insertarAVL`, `buscarAVL`, `eliminarAVL`, `reequilibrarAVL` para casos LL, RR, LR y RL, recorridos, estadísticas y liberación).
* `bplus.h` / `bplus.c` — Índice secundario por clave compuesta `(año, ISBN)` de orden 4 (`insertarBPlus`, `buscarBPlus`, `eliminarBPlus`, `consultarRangoBPlus`, `mostrarHojasBPlus`, métricas, `validarBPlus` y liberación).
* `main.c` — Menú interactivo de consola, validaciones de entrada, sincronización entre los tres índices y liberación ordenada de memoria.

---

## Compilación y ejecución

### 1. Dev-C++ (Windows)
1. Abre **Dev-C++** y crea un proyecto de consola en **C** (`Archivo > Nuevo > Proyecto > Console Application`).
2. Guarda el proyecto en la misma carpeta donde se encuentran los ocho archivos fuente y de cabecera (`.h` y `.c`).
3. Agrega `main.c`, `abb.c`, `avl.c` y `bplus.c` al proyecto (`Proyecto > Añadir al proyecto`).
4. Compila y ejecuta con `F11` (`Ejecutar > Compilar y ejecutar`).

### 2. Consola con GCC (C89 estricto)
```bash
gcc -std=c89 -Wall -Wextra -pedantic main.c abb.c avl.c bplus.c -o catalogo
./catalogo
```

---

## Opciones del menú interactivo

* **1–4 (Gestión de libros):** Registrar libro, eliminar libro, modificar libro (reestructurando el B+ si cambia el año) y buscar libro por ISBN en el AVL.
* **5–7 (Consultas):** Listar libros ordenados por ISBN (inorden del AVL), consultar libros por rango de años inclusivo (B+) y buscar libros por autor (ABB).
* **8–13 (Estructuras y pruebas):** Mostrar recorridos de ABB y AVL, consultar alturas y rotaciones acumuladas del AVL, comparar caso degenerado (7 ISBN ascendentes), ejecutar pruebas automáticas del AVL, mostrar hojas enlazadas del B+ y ejecutar pruebas automáticas del B+.
* **0:** Salir y liberar todos los recursos de forma segura.

---

## Resumen de resultados y memoria

* **Caso degenerado frente a balanceo:** Con 7 ISBN insertados en orden ascendente, el ABB alcanza altura `7` mientras que el AVL conserva altura `3` (con 4 rotaciones primitivas). En mediciones con `32 768` claves ascendentes, el ABB colapsa a altura `32 768` (~312 µs por inserción y ~502 µs en peor búsqueda), mientras que el AVL mantiene altura `16` (~0,11 µs por inserción).
* **Consultas y localidad de caché:** En búsquedas promedio sobre volúmenes grandes ($n \ge 1\,024$), el B+ supera al AVL gracias a su localidad de caché y acelera las consultas selectivas por rango entre 1 100x y 5 100x frente a un recorrido inorden con filtro.
* **Consumo de memoria:** `sizeof(Libro)` es de `224 B`, y el tamaño base de nodos/claves es `24 B` (`NodoABB`), `32 B` (`NodoAVL` / `ClaveBPlus`) y `184 B` (`NodoBPlus`). Las pruebas automatizadas y corridas de inserción/eliminación verificaron ausencia total de fugas de memoria (`0 bytes` pendientes al finalizar).

---

## Autores

* **Abarca Guerrero, Lao Eduardo** (25200060)
* **Apari Malpartida, Juan Miguel** (25200062)
* **Barrios Cabrera, Daniel Emiliano** (25200186)
* **Flores Quiliche, Renzo** (25200189)
