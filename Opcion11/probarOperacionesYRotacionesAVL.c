#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "avl.h"
#include "libro.h"
#include "probarOperacionesYRotacionesAVL.h"

static void demostrarCasoRotacion(const char *nombre, Libro datos[3], int secuencia[3]);

/* Pruebas autocontenidas: usan Libros locales y no afectan al catalogo. */
void probarOperacionesYRotacionesAVL(void) {
    Libro datos[5] = {
        {"0000000030", "Libro 30", "Autor T", 2000},
        {"0000000020", "Libro 20", "Autor T", 2001},
        {"0000000040", "Libro 40", "Autor T", 2002},
        {"0000000010", "Libro 10", "Autor T", 2003},
        {"0000000025", "Libro 25", "Autor T", 2004}
    };
    Libro duplicado;
    Libro *encontrado;
    Libro *eliminado;
    NodoAVL *raiz;
    EstadisticasAVL estadisticas;
    int secuenciaLL[3] = {2, 1, 0};
    int secuenciaRR[3] = {0, 1, 2};
    int secuenciaLR[3] = {2, 0, 1};
    int secuenciaRL[3] = {0, 2, 1};
    int insercionesCorrectas;

    printf("\n--- PRUEBAS AUTOMATICAS DEL AVL ---\n");

    /* Las secuencias producen respectivamente LL, RR, LR y RL. */
    {
        Libro ll[3] = {
            {"0000000010", "10", "Prueba", 2000},
            {"0000000020", "20", "Prueba", 2000},
            {"0000000030", "30", "Prueba", 2000}
        };
        Libro rr[3] = {
            {"0000000010", "10", "Prueba", 2000},
            {"0000000020", "20", "Prueba", 2000},
            {"0000000030", "30", "Prueba", 2000}
        };
        Libro lr[3] = {
            {"0000000010", "10", "Prueba", 2000},
            {"0000000020", "20", "Prueba", 2000},
            {"0000000030", "30", "Prueba", 2000}
        };
        Libro rl[3] = {
            {"0000000010", "10", "Prueba", 2000},
            {"0000000020", "20", "Prueba", 2000},
            {"0000000030", "30", "Prueba", 2000}
        };

        demostrarCasoRotacion("LL", ll, secuenciaLL);
        demostrarCasoRotacion("RR", rr, secuenciaRR);
        demostrarCasoRotacion("LR", lr, secuenciaLR);
        demostrarCasoRotacion("RL", rl, secuenciaRL);
    }

    printf("\n--- PRUEBA DE INSERCION, BUSQUEDA Y ELIMINACION ---\n");
    raiz = NULL;
    inicializarEstadisticasAVL(&estadisticas);
    insercionesCorrectas = 1;

    if (!insertarAVL(&raiz, &datos[0], &estadisticas) ||
        !insertarAVL(&raiz, &datos[1], &estadisticas) ||
        !insertarAVL(&raiz, &datos[2], &estadisticas) ||
        !insertarAVL(&raiz, &datos[3], &estadisticas) ||
        !insertarAVL(&raiz, &datos[4], &estadisticas)) {
        insercionesCorrectas = 0;
    }

    printf("Insercion de 5 libros: %s\n",
           insercionesCorrectas ? "CORRECTA" : "FALLIDA");

    strcpy(duplicado.isbn, "0000000020");
    strcpy(duplicado.titulo, "Duplicado");
    strcpy(duplicado.autor, "Autor T");
    duplicado.anio = 2020;

    printf("Rechazo de ISBN duplicado: %s\n",
           !insertarAVL(&raiz, &duplicado, &estadisticas) ? "CORRECTO" : "FALLIDO");

    encontrado = buscarAVL(raiz, "0000000025");
    printf("Busqueda de ISBN existente: %s\n",
           encontrado == &datos[4] ? "CORRECTA" : "FALLIDA");

    eliminado = NULL;
    printf("Eliminacion de nodo con dos hijos: ");
    if (eliminarAVL(&raiz, "0000000020", &eliminado, &estadisticas) &&
        eliminado == &datos[1] &&
        buscarAVL(raiz, "0000000020") == NULL &&
        buscarAVL(raiz, "0000000025") == &datos[4]) {
        printf("CORRECTA\n");
    } else {
        printf("FALLIDA\n");
    }

    eliminado = NULL;
    printf("Eliminacion de nodo hoja: ");
    if (eliminarAVL(&raiz, "0000000010", &eliminado, &estadisticas) &&
        eliminado == &datos[3] &&
        buscarAVL(raiz, "0000000010") == NULL) {
        printf("CORRECTA\n");
    } else {
        printf("FALLIDA\n");
    }

    printf("Cantidad final esperada de nodos: 3; cantidad real: %d.\n",
           contarNodosAVL(raiz));
    printf("Altura final del arbol de prueba: %d.\n", alturaAVL(raiz));

    liberarNodosAVL(raiz);
}

/* Prueba cada uno de los cuatro casos de reequilibrio. */
static void demostrarCasoRotacion(
    const char *nombre,
    Libro datos[3],
    int secuencia[3]
) {
    NodoAVL *raiz;
    EstadisticasAVL estadisticas;
    int i;

    raiz = NULL;
    inicializarEstadisticasAVL(&estadisticas);

    for (i = 0; i < 3; i++) {
        if (!insertarAVL(&raiz, &datos[secuencia[i]], &estadisticas)) {
            printf("No se pudo completar la prueba %s.\n", nombre);
            liberarNodosAVL(raiz);
            return;
        }
    }

    printf("\nCaso %s: raiz final %s, altura %d.\n",
           nombre, raiz->libro->isbn, alturaAVL(raiz));
    printf("  LL=%lu, RR=%lu, LR=%lu, RL=%lu; primitivas=%lu.\n",
           estadisticas.casosLL, estadisticas.casosRR,
           estadisticas.casosLR, estadisticas.casosRL,
           totalRotacionesPrimitivasAVL(&estadisticas));
    mostrarEstructuraAVL(raiz, 0);

    liberarNodosAVL(raiz);
}