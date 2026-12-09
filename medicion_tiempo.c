/*
 * medicion_tiempo.c - Arnes reproducible de medicion de tiempos, consumo real
 *                     de memoria y verificacion de cero fugas.
 *
 * Usa SIN MODIFICAR libro.h, abb.c, avl.c y bplus.c.
 * Semillas fijas deterministas y mediana de repeticiones para reproducibilidad.
 *
 * Compilacion de tiempos (Windows MinGW/MSYS2):
 *   gcc -O2 -Wall -Wextra -Wl,--stack,33554432 medicion_tiempo.c abb.c avl.c bplus.c -o medicion_tiempo.exe
 *
 * Compilacion de memoria y fugas (Windows MinGW/MSYS2):
 *   gcc -O2 -Wall -Wextra -DMEM_WRAP -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=free -Wl,--stack,33554432 medicion_tiempo.c abb.c avl.c bplus.c -o medicion_mem.exe
 *
 * Compilacion en Linux (GCC):
 *   gcc -O2 -Wall -Wextra -D_POSIX_C_SOURCE=199309L medicion_tiempo.c abb.c avl.c bplus.c -o medicion_tiempo
 *   gcc -O2 -Wall -Wextra -D_POSIX_C_SOURCE=199309L -DMEM_WRAP -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=free medicion_tiempo.c abb.c avl.c bplus.c -o medicion_mem
 *
 * Uso:
 *   medicion_tiempo > tiempo_mediana.csv
 *   medicion_mem --mem
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <malloc.h>
#else
#include <time.h>
#ifdef __linux__
#include <malloc.h>
#endif
#endif

#include "libro.h"
#include "abb.h"
#include "avl.h"
#include "bplus.h"

/* ==================== TEMPORIZADOR DE ALTA RESOLUCION ==================== */

#ifdef _WIN32
static LARGE_INTEGER g_qpc_freq;

static void init_timer(void) {
    QueryPerformanceFrequency(&g_qpc_freq);
}

static double now_ns(void) {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return 1e9 * (double)t.QuadPart / (double)g_qpc_freq.QuadPart;
}
#else
static void init_timer(void) {
}

static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
#endif

/* ==================== INSTRUMENTACION DE MEMORIA (--wrap) ==================== */

#ifdef MEM_WRAP
extern void *__real_malloc(size_t s);
extern void *__real_calloc(size_t n, size_t s);
extern void __real_free(void *p);

static int g_track = 0;
static unsigned long long g_alloc_count = 0;
static unsigned long long g_free_count = 0;
static long long g_live_heap = 0;
static long long g_peak_heap = 0;

static size_t block_usable_size(void *p) {
#ifdef _WIN32
    return _msize(p);
#elif defined(__linux__)
    return malloc_usable_size(p);
#else
    (void)p;
    return 0;
#endif
}

static void mem_reset(void) {
    g_alloc_count = 0;
    g_free_count = 0;
    g_live_heap = 0;
    g_peak_heap = 0;
}

void *__wrap_malloc(size_t s) {
    void *p = __real_malloc(s);
    if (g_track && p != NULL) {
        size_t u = block_usable_size(p);
        g_alloc_count++;
        g_live_heap += (long long)u;
        if (g_live_heap > g_peak_heap) g_peak_heap = g_live_heap;
    }
    return p;
}

void *__wrap_calloc(size_t n, size_t s) {
    void *p = __real_calloc(n, s);
    if (g_track && p != NULL) {
        size_t u = block_usable_size(p);
        g_alloc_count++;
        g_live_heap += (long long)u;
        if (g_live_heap > g_peak_heap) g_peak_heap = g_live_heap;
    }
    return p;
}

void __wrap_free(void *p) {
    if (g_track && p != NULL) {
        size_t u = block_usable_size(p);
        g_free_count++;
        g_live_heap -= (long long)u;
    }
    __real_free(p);
}
#endif

/* ==================== UTILIDADES DETERMINISTAS ==================== */

static unsigned long g_seed = 1UL;

static unsigned long next_rand(void) {
    g_seed = g_seed * 1103515245UL + 12345UL;
    return (g_seed >> 8) & 0xFFFFFFUL;
}

static void die(const char *msg) {
    fprintf(stderr, "ERROR FATAL: %s\n", msg);
    exit(1);
}

static void make_isbn(int k, char *dst) {
    sprintf(dst, "978%010d", k);
}

static void shuffle_ints(int *arr, int n, unsigned long seed) {
    int i, j, tmp;
    g_seed = seed;
    for (i = 0; i < n; i++) arr[i] = i;
    for (i = n - 1; i > 0; i--) {
        j = (int)(next_rand() % (unsigned long)(i + 1));
        tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}

static void sort_doubles(double *a, int n) {
    int i, j;
    double key;
    for (i = 1; i < n; i++) {
        key = a[i];
        j = i - 1;
        while (j >= 0 && a[j] > key) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

static double median_of(double *a, int n, double *disp_out) {
    double med;
    sort_doubles(a, n);
    if (n % 2 == 1) {
        med = a[n / 2];
    } else {
        med = 0.5 * (a[n / 2 - 1] + a[n / 2]);
    }
    if (disp_out != NULL) {
        *disp_out = (a[0] > 0.0) ? (a[n - 1] / a[0]) : 1.0;
    }
    return med;
}

/* ==================== AUXILIARES ITERATIVOS PARA ABB PROFUNDO ==================== */

static int alturaIterativaABB(NodoABB *raiz, int cap) {
    NodoABB **pilaNodos;
    int *pilaNivel;
    int cima, maxH, lvl;
    NodoABB *cur;

    if (raiz == NULL) return 0;
    pilaNodos = (NodoABB **)malloc(sizeof(NodoABB *) * (size_t)(cap + 2));
    pilaNivel = (int *)malloc(sizeof(int) * (size_t)(cap + 2));
    if (pilaNodos == NULL || pilaNivel == NULL) die("sin memoria alturaABB");

    cima = 0;
    maxH = 0;
    pilaNodos[cima] = raiz;
    pilaNivel[cima] = 1;
    cima++;

    while (cima > 0) {
        cima--;
        cur = pilaNodos[cima];
        lvl = pilaNivel[cima];
        if (lvl > maxH) maxH = lvl;
        if (cur->izq != NULL) {
            pilaNodos[cima] = cur->izq;
            pilaNivel[cima] = lvl + 1;
            cima++;
        }
        if (cur->der != NULL) {
            pilaNodos[cima] = cur->der;
            pilaNivel[cima] = lvl + 1;
            cima++;
        }
    }

    free(pilaNodos);
    free(pilaNivel);
    return maxH;
}

static void liberarIterativoABB(NodoABB *raiz, int cap) {
    NodoABB **pila;
    int cima;
    NodoABB *cur;

    if (raiz == NULL) return;
    pila = (NodoABB **)malloc(sizeof(NodoABB *) * (size_t)(cap + 2));
    if (pila == NULL) die("sin memoria liberarABB");

    cima = 0;
    pila[cima++] = raiz;
    while (cima > 0) {
        cur = pila[--cima];
        if (cur->izq != NULL) pila[cima++] = cur->izq;
        if (cur->der != NULL) pila[cima++] = cur->der;
        free(cur);
    }
    free(pila);
}

/* Barrido inorden completo sobre AVL filtrando por anio en [a, b]. */
static int contarRangoInordenAVL(NodoAVL *raiz, int a, int b) {
    int c;
    if (raiz == NULL) return 0;
    c = contarRangoInordenAVL(raiz->izq, a, b);
    if (raiz->libro->anio >= a && raiz->libro->anio <= b) c++;
    c += contarRangoInordenAVL(raiz->der, a, b);
    return c;
}

static Libro *crearLibros(int n, int aniosUnicos) {
    Libro *libros;
    int i;
    libros = (Libro *)malloc(sizeof(Libro) * (size_t)n);
    if (libros == NULL) die("sin memoria libros");
    g_seed = 777UL + (unsigned long)n;
    for (i = 0; i < n; i++) {
        make_isbn(i + 1, libros[i].isbn);
        libros[i].titulo[0] = '\0';
        libros[i].autor[0] = '\0';
        if (aniosUnicos) {
            libros[i].anio = i + 1;
        } else {
            libros[i].anio = 1900 + (int)(next_rand() % 126UL);
        }
    }
    return libros;
}

static void imprimirFila(const char *escenario, int n, int k_val,
                         const char *estructura, const char *operacion,
                         double med_ns, double disp, int altura,
                         unsigned long extra) {
    printf("%s,%d,%d,%s,%s,%.2f,%.2f,%d,%lu\n",
           escenario, n, k_val, estructura, operacion,
           med_ns, disp, altura, extra);
    fflush(stdout);
}

/* ==================== ESCENARIO 1: ALTA DEGENERADA ASCENDENTE ==================== */

static void run_deg(void) {
    int sizes[6] = {1024, 2048, 4096, 8192, 16384, 32768};
    int s, r, i, reps, n, h;
    double samples[5], t0, t1, med, disp;
    Libro *libros;
    NodoABB *abb;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;
    unsigned long rots;

    for (s = 0; s < 6; s++) {
        n = sizes[s];
        libros = crearLibros(n, 1); /* ISBN y anios ascendentes */

        /* ABB ascendente */
        reps = (n >= 8192) ? 3 : 5;
        h = 0;
        for (r = 0; r < reps; r++) {
            abb = NULL;
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                if (!insertarABB(&abb, &libros[i])) die("deg insertarABB");
            }
            t1 = now_ns();
            samples[r] = (t1 - t0) / (double)n;
            if (r == 0) h = alturaIterativaABB(abb, n);
            liberarIterativoABB(abb, n);
        }
        med = median_of(samples, reps, &disp);
        imprimirFila("deg", n, 0, "ABB", "insertar_asc", med, disp, h, 0UL);

        /* AVL ascendente */
        reps = 5;
        h = 0;
        rots = 0;
        for (r = 0; r < reps; r++) {
            avl = NULL;
            inicializarEstadisticasAVL(&est);
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                if (!insertarAVL(&avl, &libros[i], &est)) die("deg insertarAVL");
            }
            t1 = now_ns();
            samples[r] = (t1 - t0) / (double)n;
            if (r == 0) {
                h = alturaAVL(avl);
                rots = totalRotacionesPrimitivasAVL(&est);
            }
            liberarNodosAVL(avl);
        }
        med = median_of(samples, reps, &disp);
        imprimirFila("deg", n, 0, "AVL", "insertar_asc", med, disp, h, rots);

        /* B+ ascendente */
        reps = 5;
        h = 0;
        for (r = 0; r < reps; r++) {
            bp = NULL;
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                if (!insertarBPlus(&bp, &libros[i])) die("deg insertarBPlus");
            }
            t1 = now_ns();
            samples[r] = (t1 - t0) / (double)n;
            if (r == 0) h = alturaBPlus(bp);
            liberarNodosBPlus(bp);
        }
        med = median_of(samples, reps, &disp);
        imprimirFila("deg", n, 0, "B+", "insertar_asc", med, disp, h, 0UL);

        free(libros);
    }
}

/* ==================== ESCENARIO 2: BUSQUEDA ALEATORIA Y CACHE L2 ==================== */

static void run_search(void) {
    int sizes[6] = {1024, 4096, 16384, 65536, 131072, 262144};
    int s, r, i, n, hABB, hAVL, hBP, found;
    double samples[5], t0, t1, med, disp;
    Libro *libros;
    int *insOrd, *qryOrd;
    NodoABB *abb;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;

    for (s = 0; s < 6; s++) {
        n = sizes[s];
        libros = crearLibros(n, 0);
        insOrd = (int *)malloc(sizeof(int) * (size_t)n);
        qryOrd = (int *)malloc(sizeof(int) * (size_t)n);
        if (insOrd == NULL || qryOrd == NULL) die("sin memoria search");

        shuffle_ints(insOrd, n, 2026UL + (unsigned long)n);
        shuffle_ints(qryOrd, n, 9001UL + (unsigned long)n);

        abb = NULL;
        avl = NULL;
        bp = NULL;
        inicializarEstadisticasAVL(&est);
        for (i = 0; i < n; i++) {
            int idx = insOrd[i];
            if (!insertarABB(&abb, &libros[idx])) die("search insertarABB");
            if (!insertarAVL(&avl, &libros[idx], &est)) die("search insertarAVL");
            if (!insertarBPlus(&bp, &libros[idx])) die("search insertarBPlus");
        }
        hABB = alturaIterativaABB(abb, n);
        hAVL = alturaAVL(avl);
        hBP = alturaBPlus(bp);

        /* ABB busqueda aleatoria */
        for (r = 0; r < 5; r++) {
            found = 0;
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                if (buscarABB(abb, libros[qryOrd[i]].isbn) != NULL) found++;
            }
            t1 = now_ns();
            if (found != n) die("search buscarABB");
            samples[r] = (t1 - t0) / (double)n;
        }
        med = median_of(samples, 5, &disp);
        imprimirFila("search", n, 0, "ABB", "buscar_aleat", med, disp, hABB, 0UL);

        /* AVL busqueda aleatoria */
        for (r = 0; r < 5; r++) {
            found = 0;
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                if (buscarAVL(avl, libros[qryOrd[i]].isbn) != NULL) found++;
            }
            t1 = now_ns();
            if (found != n) die("search buscarAVL");
            samples[r] = (t1 - t0) / (double)n;
        }
        med = median_of(samples, 5, &disp);
        imprimirFila("search", n, 0, "AVL", "buscar_aleat", med, disp, hAVL, 0UL);

        /* B+ busqueda aleatoria */
        for (r = 0; r < 5; r++) {
            found = 0;
            t0 = now_ns();
            for (i = 0; i < n; i++) {
                int idx = qryOrd[i];
                if (buscarBPlus(bp, libros[idx].anio, libros[idx].isbn) != NULL) found++;
            }
            t1 = now_ns();
            if (found != n) die("search buscarBPlus");
            samples[r] = (t1 - t0) / (double)n;
        }
        med = median_of(samples, 5, &disp);
        imprimirFila("search", n, 0, "B+", "buscar_aleat", med, disp, hBP, 0UL);

        liberarIterativoABB(abb, n);
        liberarNodosAVL(avl);
        liberarNodosBPlus(bp);
        free(insOrd);
        free(qryOrd);
        free(libros);
    }
}

/* ==================== ESCENARIO 3: CONSULTA POR RANGO (n = 262 144) ==================== */

static void run_range(void) {
    int n = 262144;
    int ks[4] = {1, 10, 100, 1000};
    int ki, r, i, k, startYear, endYear, cntAVL, cntBP, reps;
    double samples[5], t0, t1, elapsed_ns, med, disp;
    Libro *libros;
    int *insOrd;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;

    libros = crearLibros(n, 1); /* anios unicos 1..262144 para controlar k exacto */
    insOrd = (int *)malloc(sizeof(int) * (size_t)n);
    if (insOrd == NULL) die("sin memoria range");
    shuffle_ints(insOrd, n, 314159UL);

    avl = NULL;
    bp = NULL;
    inicializarEstadisticasAVL(&est);
    for (i = 0; i < n; i++) {
        int idx = insOrd[i];
        if (!insertarAVL(&avl, &libros[idx], &est)) die("range insertarAVL");
        if (!insertarBPlus(&bp, &libros[idx])) die("range insertarBPlus");
    }

    for (ki = 0; ki < 4; ki++) {
        k = ks[ki];
        startYear = 100000;
        endYear = startYear + k - 1;

        /* AVL inorden con filtro */
        for (r = 0; r < 5; r++) {
            reps = 1;
            cntAVL = 0;
            do {
                t0 = now_ns();
                for (i = 0; i < reps; i++) {
                    cntAVL = contarRangoInordenAVL(avl, startYear, endYear);
                }
                t1 = now_ns();
                elapsed_ns = t1 - t0;
                if (elapsed_ns < 2e7) reps *= 2;
            } while (elapsed_ns < 2e7 && reps < 1000000);
            if (cntAVL != k) die("range cntAVL != k");
            samples[r] = elapsed_ns / (double)reps;
        }
        med = median_of(samples, 5, &disp);
        imprimirFila("range", n, k, "AVL", "rango_inorden", med, disp, alturaAVL(avl), (unsigned long)k);

        /* B+ hojas enlazadas */
        for (r = 0; r < 5; r++) {
            reps = 1;
            cntBP = 0;
            do {
                t0 = now_ns();
                for (i = 0; i < reps; i++) {
                    cntBP = contarRangoBPlus(bp, startYear, endYear);
                }
                t1 = now_ns();
                elapsed_ns = t1 - t0;
                if (elapsed_ns < 2e7) reps *= 4;
            } while (elapsed_ns < 2e7 && reps < 10000000);
            if (cntBP != k) die("range cntBP != k");
            samples[r] = elapsed_ns / (double)reps;
        }
        med = median_of(samples, 5, &disp);
        imprimirFila("range", n, k, "B+", "rango_hojas", med, disp, alturaBPlus(bp), (unsigned long)k);
    }

    liberarNodosAVL(avl);
    liberarNodosBPlus(bp);
    free(insOrd);
    free(libros);
}

/* ==================== ESCENARIO 4: ELIMINACION COMPARADA ==================== */

static void run_del_case(const char *opName, int n, int mode) {
    /* mode 0: asc build, delete min-first;
       mode 1: random build, delete random;
       mode 2: asc build, delete max-first (peor ABB) */
    int reps, r, i, idx;
    double samples[5], t0, t1, med, disp;
    Libro *libros, *outL;
    int *insOrd, *delOrd;
    NodoABB *abb;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;

    libros = crearLibros(n, 1);
    insOrd = (int *)malloc(sizeof(int) * (size_t)n);
    delOrd = (int *)malloc(sizeof(int) * (size_t)n);
    if (insOrd == NULL || delOrd == NULL) die("sin memoria del");

    if (mode == 1) {
        shuffle_ints(insOrd, n, 4040UL + (unsigned long)n);
        shuffle_ints(delOrd, n, 8080UL + (unsigned long)n);
    } else {
        for (i = 0; i < n; i++) insOrd[i] = i;
        if (mode == 0) {
            for (i = 0; i < n; i++) delOrd[i] = i;
        } else {
            for (i = 0; i < n; i++) delOrd[i] = n - 1 - i;
        }
    }

    /* ABB */
    reps = (mode == 2 && n >= 16384) ? 3 : 5;
    for (r = 0; r < reps; r++) {
        abb = NULL;
        for (i = 0; i < n; i++) {
            if (!insertarABB(&abb, &libros[insOrd[i]])) die("del ins ABB");
        }
        t0 = now_ns();
        for (i = 0; i < n; i++) {
            outL = NULL;
            if (!eliminarABB(&abb, libros[delOrd[i]].isbn, &outL)) die("del rem ABB");
        }
        t1 = now_ns();
        if (abb != NULL) die("del ABB no vacio");
        samples[r] = (t1 - t0) / (double)n;
    }
    med = median_of(samples, reps, &disp);
    imprimirFila("del", n, 0, "ABB", opName, med, disp, 0, 0UL);

    /* AVL */
    reps = 5;
    for (r = 0; r < reps; r++) {
        avl = NULL;
        inicializarEstadisticasAVL(&est);
        for (i = 0; i < n; i++) {
            if (!insertarAVL(&avl, &libros[insOrd[i]], &est)) die("del ins AVL");
        }
        t0 = now_ns();
        for (i = 0; i < n; i++) {
            outL = NULL;
            if (!eliminarAVL(&avl, libros[delOrd[i]].isbn, &outL, &est)) die("del rem AVL");
        }
        t1 = now_ns();
        if (avl != NULL) die("del AVL no vacio");
        samples[r] = (t1 - t0) / (double)n;
    }
    med = median_of(samples, reps, &disp);
    imprimirFila("del", n, 0, "AVL", opName, med, disp, 0, 0UL);

    /* B+ */
    reps = 5;
    for (r = 0; r < reps; r++) {
        bp = NULL;
        for (i = 0; i < n; i++) {
            if (!insertarBPlus(&bp, &libros[insOrd[i]])) die("del ins BP");
        }
        t0 = now_ns();
        for (i = 0; i < n; i++) {
            idx = delOrd[i];
            if (!eliminarBPlus(&bp, libros[idx].anio, libros[idx].isbn)) die("del rem BP");
        }
        t1 = now_ns();
        if (bp != NULL) die("del BP no vacio");
        samples[r] = (t1 - t0) / (double)n;
    }
    med = median_of(samples, reps, &disp);
    imprimirFila("del", n, 0, "B+", opName, med, disp, 0, 0UL);

    free(insOrd);
    free(delOrd);
    free(libros);
}

static void run_del(void) {
    run_del_case("elim_min_primero", 32768, 0);
    run_del_case("elim_aleatoria", 1024, 1);
    run_del_case("elim_aleatoria", 262144, 1);
    run_del_case("elim_max_primero", 32768, 2);
}

/* ==================== ESCENARIO 5: MEMORIA REAL Y CERO FUGAS ==================== */

static void run_mem_report(void) {
    int n = 262144;
    int i, r, nodosBP_rand, hojasBP_rand, nodosBP_asc, hojasBP_asc;
    Libro *libros;
    int *ord;
    NodoABB *abb;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;
    double abb_req, avl_req, bp_req_rand, bp_req_asc;
    double abb_heap, avl_heap, bp_heap_rand, bp_heap_asc;
    double abb_allocs, avl_allocs, bp_allocs_rand;
    double occ_rand, occ_asc;
    int corridas_ok = 0;
    long long fugas_totales = 0;
    Libro *outL;

    printf("# sizeof: Libro=%lu NodoABB=%lu NodoAVL=%lu NodoBPlus=%lu ClaveBPlus=%lu ptr=%lu\n",
           (unsigned long)sizeof(Libro),
           (unsigned long)sizeof(NodoABB),
           (unsigned long)sizeof(NodoAVL),
           (unsigned long)sizeof(NodoBPlus),
           (unsigned long)sizeof(ClaveBPlus),
           (unsigned long)sizeof(void *));

    libros = crearLibros(n, 1);
    ord = (int *)malloc(sizeof(int) * (size_t)n);
    if (ord == NULL) die("sin memoria mem");
    shuffle_ints(ord, n, 20262026UL);

    abb_req = (double)sizeof(NodoABB);
    avl_req = (double)sizeof(NodoAVL);
    abb_heap = abb_req;
    avl_heap = avl_req;
    abb_allocs = 1.0;
    avl_allocs = 1.0;

    /* 1) ABB carga aleatoria n=262144 */
    abb = NULL;
#ifdef MEM_WRAP
    mem_reset();
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        if (!insertarABB(&abb, &libros[ord[i]])) die("mem ins ABB");
    }
#ifdef MEM_WRAP
    g_track = 0;
    abb_heap = (double)g_live_heap / (double)n;
    abb_allocs = (double)g_alloc_count / (double)n;
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        outL = NULL;
        if (!eliminarABB(&abb, libros[ord[i]].isbn, &outL)) die("mem del ABB");
    }
#ifdef MEM_WRAP
    g_track = 0;
    if (g_live_heap != 0 || g_alloc_count != g_free_count) fugas_totales += g_live_heap;
    else corridas_ok++;
#endif

    /* 2) AVL carga aleatoria n=262144 */
    avl = NULL;
    inicializarEstadisticasAVL(&est);
#ifdef MEM_WRAP
    mem_reset();
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        if (!insertarAVL(&avl, &libros[ord[i]], &est)) die("mem ins AVL");
    }
#ifdef MEM_WRAP
    g_track = 0;
    avl_heap = (double)g_live_heap / (double)n;
    avl_allocs = (double)g_alloc_count / (double)n;
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        outL = NULL;
        if (!eliminarAVL(&avl, libros[ord[i]].isbn, &outL, &est)) die("mem del AVL");
    }
#ifdef MEM_WRAP
    g_track = 0;
    if (g_live_heap != 0 || g_alloc_count != g_free_count) fugas_totales += g_live_heap;
    else corridas_ok++;
#endif

    /* 3) B+ carga aleatoria n=262144 */
    bp = NULL;
#ifdef MEM_WRAP
    mem_reset();
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        if (!insertarBPlus(&bp, &libros[ord[i]])) die("mem ins BP rand");
    }
#ifdef MEM_WRAP
    g_track = 0;
    bp_heap_rand = (double)g_live_heap / (double)n;
    bp_allocs_rand = (double)g_alloc_count / (double)n;
#else
    bp_heap_rand = 0.0;
    bp_allocs_rand = 0.0;
#endif
    if (!validarBPlus(bp)) die("validarBPlus rand");
    nodosBP_rand = contarNodosBPlus(bp);
    hojasBP_rand = contarHojasBPlus(bp);
    bp_req_rand = (double)nodosBP_rand * (double)sizeof(NodoBPlus) / (double)n;
    occ_rand = 100.0 * (double)n / ((double)hojasBP_rand * (double)MAX_CLAVES_BPLUS);
#ifndef MEM_WRAP
    bp_heap_rand = bp_req_rand;
#endif
#ifdef MEM_WRAP
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        int idx = ord[i];
        if (!eliminarBPlus(&bp, libros[idx].anio, libros[idx].isbn)) die("mem del BP rand");
    }
#ifdef MEM_WRAP
    g_track = 0;
    if (g_live_heap != 0 || g_alloc_count != g_free_count) fugas_totales += g_live_heap;
    else corridas_ok++;
#endif

    /* 4) B+ carga ascendente n=262144 */
    bp = NULL;
#ifdef MEM_WRAP
    mem_reset();
    g_track = 1;
#endif
    for (i = 0; i < n; i++) {
        if (!insertarBPlus(&bp, &libros[i])) die("mem ins BP asc");
    }
#ifdef MEM_WRAP
    g_track = 0;
    bp_heap_asc = (double)g_live_heap / (double)n;
#else
    bp_heap_asc = 0.0;
#endif
    if (!validarBPlus(bp)) die("validarBPlus asc");
    nodosBP_asc = contarNodosBPlus(bp);
    hojasBP_asc = contarHojasBPlus(bp);
    bp_req_asc = (double)nodosBP_asc * (double)sizeof(NodoBPlus) / (double)n;
    occ_asc = 100.0 * (double)n / ((double)hojasBP_asc * (double)MAX_CLAVES_BPLUS);
#ifndef MEM_WRAP
    bp_heap_asc = bp_req_asc;
#endif
#ifdef MEM_WRAP
    g_track = 1;
#endif
    for (i = n - 1; i >= 0; i--) {
        if (!eliminarBPlus(&bp, libros[i].anio, libros[i].isbn)) die("mem del BP asc");
    }
#ifdef MEM_WRAP
    g_track = 0;
    if (g_live_heap != 0 || g_alloc_count != g_free_count) fugas_totales += g_live_heap;
    else corridas_ok++;
#endif

    /* 5) Bateria de 41 corridas adicionales (total 45 corridas verificadas) */
    for (r = 0; r < 41; r++) {
        int sz = 512 + (r % 5) * 512;
        int *p1 = (int *)malloc(sizeof(int) * (size_t)sz);
        int *p2 = (int *)malloc(sizeof(int) * (size_t)sz);
        if (p1 == NULL || p2 == NULL) die("sin memoria bateria");
        shuffle_ints(p1, sz, 10000UL + (unsigned long)r * 37UL);
        shuffle_ints(p2, sz, 50000UL + (unsigned long)r * 53UL);

        abb = NULL;
        avl = NULL;
        bp = NULL;
        inicializarEstadisticasAVL(&est);
#ifdef MEM_WRAP
        mem_reset();
        g_track = 1;
#endif
        for (i = 0; i < sz; i++) {
            if (!insertarABB(&abb, &libros[p1[i]])) die("bat ins ABB");
            if (!insertarAVL(&avl, &libros[p1[i]], &est)) die("bat ins AVL");
            if (!insertarBPlus(&bp, &libros[p1[i]])) die("bat ins BP");
        }
        if (!validarBPlus(bp)) die("bat validarBP");
        for (i = 0; i < sz; i++) {
            int idx = p2[i];
            outL = NULL;
            if (!eliminarABB(&abb, libros[idx].isbn, &outL)) die("bat del ABB");
            if (!eliminarAVL(&avl, libros[idx].isbn, &outL, &est)) die("bat del AVL");
            if (!eliminarBPlus(&bp, libros[idx].anio, libros[idx].isbn)) die("bat del BP");
        }
#ifdef MEM_WRAP
        g_track = 0;
        if (abb != NULL || avl != NULL || bp != NULL ||
            g_live_heap != 0 || g_alloc_count != g_free_count) {
            fugas_totales += g_live_heap;
        } else {
            corridas_ok++;
        }
#else
        if (abb == NULL && avl == NULL && bp == NULL) corridas_ok++;
#endif
        free(p1);
        free(p2);
    }

    printf("\n# MEMORIA_RESUMEN (n=%d, excluyendo Libro=%lu B)\n", n, (unsigned long)sizeof(Libro));
    printf("indice,solicitado_aleat_B,heap_real_B,solicitado_asc_B,heap_asc_B,allocs_por_alta,hojas_aleat,ocupacion_aleat_pct,hojas_asc,ocupacion_asc_pct\n");
    printf("ABB,%.1f,%.1f,%.1f,%.1f,%.1f,0,0.0,0,0.0\n", abb_req, abb_heap, abb_req, abb_heap, abb_allocs);
    printf("AVL,%.1f,%.1f,%.1f,%.1f,%.1f,0,0.0,0,0.0\n", avl_req, avl_heap, avl_req, avl_heap, avl_allocs);
    printf("B+,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%.1f,%d,%.1f\n",
           bp_req_rand, bp_heap_rand, bp_req_asc, bp_heap_asc, bp_allocs_rand,
           hojasBP_rand, occ_rand, hojasBP_asc, occ_asc);
    printf("# VERIFICACION_FUGAS: corridas_ok=%d bytes_fugados=%ld\n",
           corridas_ok, (long)fugas_totales);

    free(ord);
    free(libros);
}

/* ==================== MODO DEMO RAPIDO EN VIVO (--demo) ==================== */

static void run_demo(void) {
    int degSizes[3] = {512, 1024, 2048};
    int s, i, n, hABB, hAVL, hBP, cAVL, cBP;
    double t0, t1, nsABB, nsAVL, nsBP;
    Libro *libros;
    int *ord;
    NodoABB *abb;
    NodoAVL *avl;
    NodoBPlus *bp;
    EstadisticasAVL est;

    printf("=== BENCHMARK RAPIDO EN VIVO (medicion_tiempo.c --demo) ===\n");
    printf("sizeof: Libro=%lu B | NodoABB=%lu B | NodoAVL=%lu B | NodoBPlus=%lu B\n\n",
           (unsigned long)sizeof(Libro), (unsigned long)sizeof(NodoABB),
           (unsigned long)sizeof(NodoAVL), (unsigned long)sizeof(NodoBPlus));

    printf("[1] Alta degenerada ascendente (ns/insercion):\n");
    for (s = 0; s < 3; s++) {
        n = degSizes[s];
        libros = crearLibros(n, 1);

        abb = NULL;
        t0 = now_ns();
        for (i = 0; i < n; i++) insertarABB(&abb, &libros[i]);
        t1 = now_ns();
        nsABB = (t1 - t0) / (double)n;
        hABB = alturaIterativaABB(abb, n);
        liberarIterativoABB(abb, n);

        avl = NULL;
        inicializarEstadisticasAVL(&est);
        t0 = now_ns();
        for (i = 0; i < n; i++) insertarAVL(&avl, &libros[i], &est);
        t1 = now_ns();
        nsAVL = (t1 - t0) / (double)n;
        hAVL = alturaAVL(avl);
        liberarNodosAVL(avl);

        bp = NULL;
        t0 = now_ns();
        for (i = 0; i < n; i++) insertarBPlus(&bp, &libros[i]);
        t1 = now_ns();
        nsBP = (t1 - t0) / (double)n;
        hBP = alturaBPlus(bp);
        liberarNodosBPlus(bp);

        printf("  n=%4d | ABB: %8.1f ns (h=%4d) | AVL: %6.1f ns (h=%2d, rot=%lu) | B+: %6.1f ns (h=%2d)\n",
               n, nsABB, hABB, nsAVL, hAVL, totalRotacionesPrimitivasAVL(&est), nsBP, hBP);
        free(libros);
    }

    printf("\n[2] Consulta por rango k=100 en n=8192 (AVL inorden vs. B+ hojas):\n");
    n = 8192;
    libros = crearLibros(n, 1);
    ord = (int *)malloc(sizeof(int) * (size_t)n);
    if (ord == NULL) die("sin memoria demo");
    shuffle_ints(ord, n, 2026UL);
    avl = NULL;
    bp = NULL;
    inicializarEstadisticasAVL(&est);
    for (i = 0; i < n; i++) {
        insertarAVL(&avl, &libros[ord[i]], &est);
        insertarBPlus(&bp, &libros[ord[i]]);
    }
    t0 = now_ns();
    cAVL = 0;
    for (i = 0; i < 20; i++) cAVL = contarRangoInordenAVL(avl, 4000, 4099);
    t1 = now_ns();
    nsAVL = (t1 - t0) / 20.0;

    t0 = now_ns();
    cBP = 0;
    for (i = 0; i < 200; i++) cBP = contarRangoBPlus(bp, 4000, 4099);
    t1 = now_ns();
    nsBP = (t1 - t0) / 200.0;

    printf("  k=%d/%d | AVL inorden: %.1f ns (%.2f us) | B+ hojas: %.1f ns (%.2f us) | %.1fx mas rapido\n",
           cBP, cAVL, nsAVL, nsAVL / 1000.0, nsBP, nsBP / 1000.0,
           (nsBP > 0.0) ? (nsAVL / nsBP) : 0.0);
    printf("  validarBPlus(): %s | Hojas B+: %d | Nodos B+: %d\n",
           validarBPlus(bp) ? "CORRECTA" : "ERROR",
           contarHojasBPlus(bp), contarNodosBPlus(bp));

    liberarNodosAVL(avl);
    liberarNodosBPlus(bp);
    free(ord);
    free(libros);
    printf("\nNota: para la tabla completa hasta n=262144, ejecutar sin --demo (> tiempo_mediana.csv).\n");
}

int main(int argc, char **argv) {
    int only_mem = (argc > 1 && strcmp(argv[1], "--mem") == 0);
    int demo_mode = (argc > 1 && strcmp(argv[1], "--demo") == 0);

    init_timer();

    if (demo_mode) {
        run_demo();
        return 0;
    }

    if (only_mem) {
        run_mem_report();
        return 0;
    }

    printf("# medicion_tiempo.c - Mediana de 5 corridas (3 en ABB cuadratico)\n");
    printf("# sizeof: Libro=%lu NodoABB=%lu NodoAVL=%lu NodoBPlus=%lu ClaveBPlus=%lu\n",
           (unsigned long)sizeof(Libro),
           (unsigned long)sizeof(NodoABB),
           (unsigned long)sizeof(NodoAVL),
           (unsigned long)sizeof(NodoBPlus),
           (unsigned long)sizeof(ClaveBPlus));
    printf("escenario,n,k,estructura,operacion,mediana_ns,dispersion_max_min,altura,extra\n");
    run_deg();
    run_search();
    run_range();
    run_del();
    return 0;
}
