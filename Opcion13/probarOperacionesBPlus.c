#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "libro.h"
#include "bplus.h"


/* Prueba insercion, busqueda, duplicados, rangos, eliminacion y fusiones. */
void probarOperacionesBPlus(void) {
    Libro datos[40];
    Libro duplicado;
    NodoBPlus *raiz;
    int orden[40];
    int i;
    int indice;
    int correctas;
    int esperado;
    int real;
    Libro *encontrado;

    raiz = NULL;
    correctas = 1;

    printf("\n--- PRUEBAS AUTOMATICAS DEL ARBOL B+ ---\n");

    /* La permutacion 17*i mod 40 evita insertar en orden de clave. */
    for (i = 0; i < 40; i++) {
        sprintf(datos[i].isbn, "97800000%04d", i + 1);
        sprintf(datos[i].titulo, "Libro de prueba %d", i + 1);
        strcpy(datos[i].autor, "Autor de prueba");
        datos[i].anio = 1980 + ((i * 13) % 25);
        orden[i] = (i * 17) % 40;
    }

    for (i = 0; i < 40; i++) {
        indice = orden[i];
        if (!insertarBPlus(&raiz, &datos[indice]) || !validarBPlus(raiz)) {
            correctas = 0;
            break;
        }
    }

    printf("Insercion de 40 libros y validacion tras cada insercion: %s\n",
           correctas ? "CORRECTA" : "FALLIDA");
    printf("Cantidad de registros: %d; altura: %d; hojas: %d.\n",
           contarLibrosBPlus(raiz), alturaBPlus(raiz), contarHojasBPlus(raiz));

    encontrado = buscarBPlus(raiz, datos[19].anio, datos[19].isbn);
    printf("Busqueda por clave compuesta (anio, ISBN): %s\n",
           encontrado == &datos[19] ? "CORRECTA" : "FALLIDA");

    duplicado = datos[19];
    printf("Rechazo de clave compuesta duplicada: %s\n",
           !insertarBPlus(&raiz, &duplicado) ? "CORRECTO" : "FALLIDO");

    esperado = 0;
    for (i = 0; i < 40; i++) {
        if (datos[i].anio >= 1990 && datos[i].anio <= 2000) esperado++;
    }
    real = contarRangoBPlus(raiz, 1990, 2000);
    printf("Consulta de rango 1990-2000: %s (%d registros).\n",
           real == esperado ? "CORRECTA" : "FALLIDA", real);

    /* Elimina en orden distinto para ejercitar prestamos y fusiones. */
    for (i = 0; i < 40; i++) {
        indice = (i * 13) % 40;
        if (!eliminarBPlus(&raiz, datos[indice].anio, datos[indice].isbn) ||
            buscarBPlus(raiz, datos[indice].anio, datos[indice].isbn) != NULL ||
            !validarBPlus(raiz)) {
            correctas = 0;
            break;
        }
    }

    printf("Eliminacion de 40 registros y validacion tras cada eliminacion: %s\n",
           correctas && raiz == NULL ? "CORRECTA" : "FALLIDA");
    printf("Estado final: %d libros, altura %d.\n",
           contarLibrosBPlus(raiz), alturaBPlus(raiz));

    liberarNodosBPlus(raiz);
}