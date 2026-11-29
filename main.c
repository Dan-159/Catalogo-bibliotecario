#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#include "libro.h"
#include "abb.h"
#include "avl.h"
#include "bplus.h"

#include "Opcion8/mostrarRecorridos.h"
#include "Opcion9/mostrarEstadisticas.h"
#include "Opcion10/demostrarCasoDegenerado.h"
#include "Opcion11/probarOperacionesYRotacionesAVL.h"
#include "Opcion12/mostrarHojasBPlus.h"
#include "Opcion13/probarOperacionesBPlus.h"

void mostrarMenu(void);
int leerOpcion(void);
void leerCadena(const char *mensaje, char *destino, int tamano);
int leerEntero(const char *mensaje);
void mostrarLibro(Libro *libro);

void registrarLibro(NodoABB **raizABB, NodoAVL **raizAVL,
                    NodoBPlus **raizBPlus, EstadisticasAVL *estadisticas);
void eliminarLibro(NodoABB **raizABB, NodoAVL **raizAVL,
                   NodoBPlus **raizBPlus, EstadisticasAVL *estadisticas);
void modificarLibro(NodoAVL *raizAVL, NodoBPlus **raizBPlus);
void consultarLibro(NodoAVL *raizAVL);
void consultarAutor(NodoABB *raizABB);

void consultarRango(NodoBPlus *raizBPlus);

void limpiarpantalla()
{
    #ifdef _WIN32
        system("cls");
    #else
        printf("\033[2J\033[H");
        fflush(stdout);
    #endif
}

int main(void) {
    NodoABB *raizABB;
    NodoAVL *raizAVL;
    NodoBPlus *raizBPlus;
    EstadisticasAVL estadisticas;
    int opcion;

    raizABB = NULL;
    raizAVL = NULL;
    raizBPlus = NULL;
    inicializarEstadisticasAVL(&estadisticas);

    do {
        mostrarMenu();
        opcion = leerOpcion(); // Arreglar aquí, cuando pulsas "Enter" sin introducir nada, se cierra el programa, se supone
                            // que debería suceder solo con "0"

        switch (opcion) {
            case 1:
                limpiarpantalla();
                registrarLibro(&raizABB, &raizAVL, &raizBPlus, &estadisticas);
                break;
            case 2:
                limpiarpantalla();
                eliminarLibro(&raizABB, &raizAVL, &raizBPlus, &estadisticas);
                break;
            case 3:
                limpiarpantalla();
                modificarLibro(raizAVL, &raizBPlus);
                break;
            case 4:
                limpiarpantalla();
                consultarLibro(raizAVL);
                break;
            case 5:
                limpiarpantalla();
                printf("\n--- LIBROS ORDENADOS POR ISBN (INDICE AVL) ---\n");
                if (raizAVL == NULL) {
                    printf("El catalogo esta vacio.\n");
                } else {
                    inordenAVL(raizAVL);
                }
                break;
            case 6:
                limpiarpantalla();
                consultarRango(raizBPlus);
                break;
            case 7:
                limpiarpantalla();
                consultarAutor(raizABB);
                break;
            case 8: //case 8, 9, 10, 11, 12, 13: ordenamiento del código hecho por Renzo
                // falta arreglar por qué se limpiar la pantalla después de imprimir los datos
                limpiarpantalla();
                mostrarRecorridos(raizABB, raizAVL);
                break;
            case 9:
                limpiarpantalla();
                mostrarEstadisticas(raizABB, raizAVL, raizBPlus, &estadisticas);
                break;
            case 10:
                limpiarpantalla();
                demostrarCasoDegenerado();
                break;
            case 11:
                limpiarpantalla();
                probarOperacionesYRotacionesAVL();
                break;
            case 12:
                // falta arreglar por qué se limpiar la pantalla después de imprimir los datos
                limpiarpantalla();
                mostrarHojasBPlus(raizBPlus);
                break;
            case 13:
                limpiarpantalla();
                probarOperacionesBPlus();
                break;
            case 0:
                limpiarpantalla();
                printf("\nCerrando el catalogo bibliotecario...\n");
                break;
            default:
                printf("\nOpcion no valida.\n");
        }
        if (opcion != 0) {
            printf("\nPresione ENTER para continuar...");
            {
                char pausa[8];
                fgets(pausa, sizeof(pausa), stdin);
            }
            limpiarpantalla();
        }
    } while (opcion != 0);

    /*
     * B+ y AVL liberan solo sus nodos indice.
     * El ABB es responsable de liberar los registros Libro compartidos.
     */
    liberarNodosBPlus(raizBPlus);
    liberarNodosAVL(raizAVL);
    liberarCatalogoABB(raizABB);

    return 0;
}

void mostrarMenu(void) {
    printf("\n==============================================\n");
    printf("          CATALOGO BIBLIOTECARIO\n");
    printf("==============================================\n");
    printf("\n--- GESTION DE LIBROS ---\n");
    printf("1. Registrar libro\n");
    printf("2. Eliminar libro\n");
    printf("3. Modificar libro\n");
    printf("4. Buscar libro por ISBN (AVL)\n");
    printf("\n--- CONSULTAS ---\n");
    printf("5. Mostrar libros ordenados por ISBN (AVL)\n");
    printf("6. Consultar libros por rango de anios (B+)\n");
    printf("7. Buscar libros por autor\n");
    printf("\n--- ESTRUCTURAS Y PRUEBAS ---\n");
    printf("8. Mostrar recorridos ABB y AVL\n");
    printf("9. Mostrar alturas y rotaciones\n");
    printf("10. Comparar caso degenerado ABB frente a AVL\n");
    printf("11. Probar insercion, busqueda, eliminacion y cuatro rotaciones AVL\n");
    printf("12. Mostrar hojas enlazadas del arbol B+\n");
    printf("13. Ejecutar pruebas automaticas del B+\n");
    printf("\n0. Salir\n");
    printf("==============================================\n");
}

int leerOpcion(void) {
    char entrada[100];
    char *fin;
    long numero;

    while (1) {
        printf("Seleccione una opcion: ");

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            return 0;
        }

        errno = 0;
        numero = strtol(entrada, &fin, 10);

        while (isspace((unsigned char)*fin)) {
            fin++;
        }

        if (fin == entrada || *fin != '\0' || errno == ERANGE ||
            numero < INT_MIN || numero > INT_MAX) {
            printf("Entrada no valida. Ingrese un numero.\n");
        } else {
            return (int)numero;
        }
    }
}

void leerCadena(const char *mensaje, char *destino, int tamano) {
    size_t longitud;
    int caracter;

    printf("%s", mensaje);

    if (fgets(destino, tamano, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }

    longitud = strlen(destino);

    if (longitud > 0 && destino[longitud - 1] == '\n') {
        destino[longitud - 1] = '\0';
    } else {
        while ((caracter = getchar()) != '\n' && caracter != EOF) {
            /* Descarta el resto de una linea demasiado larga. */
        }
    }
}

int leerEntero(const char *mensaje) {
    char entrada[100];
    char *fin;
    long numero;

    while (1) {
        printf("%s", mensaje);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            return -1;
        }

        errno = 0;
        numero = strtol(entrada, &fin, 10);

        while (isspace((unsigned char)*fin)) {
            fin++;
        }

        if (fin == entrada || *fin != '\0' || errno == ERANGE ||
            numero < INT_MIN || numero > INT_MAX) {
            printf("Ingrese un numero entero valido.\n");
        } else {
            return (int)numero;
        }
    }
}

void mostrarLibro(Libro *libro) {
    if (libro == NULL) {
        return;
    }

    printf("\nISBN: %s\n", libro->isbn);
    printf("Titulo: %s\n", libro->titulo);
    printf("Autor: %s\n", libro->autor);
    printf("Anio: %d\n", libro->anio);
}


static int esISBN13Valido(const char *isbn) {
    int digitos[13];
    int n = 0;
    int i;
    int suma = 0;
    int esperado;

    if (isbn == NULL) {
        return 0;
    }

    for (i = 0; isbn[i] != '\0'; i++) {
        unsigned char c = (unsigned char)isbn[i];
        if (isdigit(c)) {
            if (n >= 13) {
                return 0; /* Mas de 13 digitos */
            }
            digitos[n++] = c - '0';
        } else if (c != '-' && c != ' ') {
            return 0; /* Caracter no permitido */
        }
    }

    if (n != 13) {
        return 0;
    }

    /* Prefijo valido: 978 o 979 */
    if (!(digitos[0] == 9 && digitos[1] == 7 &&
          (digitos[2] == 8 || digitos[2] == 9))) {
        return 0;
    }

    for (i = 0; i < 12; i++) {
        suma += (i % 2 == 0) ? digitos[i] : digitos[i] * 3;
    }

    esperado = (10 - (suma % 10)) % 10;
    return digitos[12] == esperado;
}


/*
 * Inserta el mismo puntero Libro en ambos indices.
 * Si falla la insercion AVL, revierte la insercion ABB.
 */
void registrarLibro(
    NodoABB **raizABB,
    NodoAVL **raizAVL,
    NodoBPlus **raizBPlus,
    EstadisticasAVL *estadisticas
) {
	
    Libro *nuevo;
    Libro *descartado;

    nuevo = (Libro *)malloc(sizeof(Libro));
	
    if (nuevo == NULL) {
        printf("Error: no hay memoria disponible.\n");
        return;
    }

    printf("\n--- REGISTRAR LIBRO ---\n");
    leerCadena("ISBN: ", nuevo->isbn, ISBN_TAM);
    leerCadena("Titulo: ", nuevo->titulo, TITULO_TAM);
    leerCadena("Autor: ", nuevo->autor, AUTOR_TAM);
    nuevo->anio = leerEntero("Anio de publicacion: ");
	
    if (nuevo->isbn[0] == '\0' || nuevo->titulo[0] == '\0' ||
        nuevo->autor[0] == '\0' || nuevo->anio <= 0) {
        printf("Datos incompletos o anio no valido. Registro cancelado.\n");
        free(nuevo);
        return;
    }
	
	if (nuevo->isbn[0] == '\0' || nuevo->titulo[0] == '\0' ||
        nuevo->autor[0] == '\0' || nuevo->anio <= 0) {
        printf("Datos incompletos o anio no valido. Registro cancelado.\n");
        free(nuevo);
        return;
    }

    if (!esISBN13Valido(nuevo->isbn)) {
        printf("ISBN-13 no valido (debe iniciar en 978/979 y cumplir digito de control).\n");
        free(nuevo);
        return;
    }
	
    if (buscarABB(*raizABB, nuevo->isbn) != NULL ||
        buscarAVL(*raizAVL, nuevo->isbn) != NULL) {
        printf("Ya existe un libro con ese ISBN.\n");
        free(nuevo);
        return;
    }

    /* El B+ recibe la clave compuesta (anio, ISBN). */
    if (!insertarBPlus(raizBPlus, nuevo)) {
        printf("No se pudo insertar en el indice B+.\n");
        free(nuevo);
        return;
    }

    if (!insertarABB(raizABB, nuevo)) {
        eliminarBPlus(raizBPlus, nuevo->anio, nuevo->isbn);
        printf("No se pudo insertar el registro en el ABB.\n");
        free(nuevo);
        return;
    }

    if (!insertarAVL(raizAVL, nuevo, estadisticas)) {
        /* Revierte los dos indices ya actualizados. */
        descartado = NULL;
        eliminarABB(raizABB, nuevo->isbn, &descartado);
        eliminarBPlus(raizBPlus, nuevo->anio, nuevo->isbn);
        free(nuevo);
        printf("No se pudo insertar en el AVL. Se revirtio el registro.\n");
        return;
    }
	
    printf("\nLibro registrado correctamente en ABB, AVL y B+.\n");
}

/* Elimina la misma referencia de ambos indices y libera el Libro una sola vez. */
void eliminarLibro(
    NodoABB **raizABB,
    NodoAVL **raizAVL,
    NodoBPlus **raizBPlus,
    EstadisticasAVL *estadisticas
) {
    char isbn[ISBN_TAM];
    Libro *libroABB;
    Libro *libroAVL;
    Libro *libroBPlus;
    Libro *eliminadoABB;
    Libro *eliminadoAVL;
    int resultadoABB;
    int resultadoAVL;
    int resultadoBPlus;

    printf("\n--- ELIMINAR LIBRO ---\n");
    leerCadena("Ingrese el ISBN: ", isbn, ISBN_TAM);

    libroABB = buscarABB(*raizABB, isbn);
    libroAVL = buscarAVL(*raizAVL, isbn);

    if (libroABB == NULL || libroAVL == NULL || libroABB != libroAVL) {
        printf("El ISBN no existe o los indices ABB/AVL no estan sincronizados.\n");
        return;
    }

    libroBPlus = buscarBPlus(*raizBPlus, libroABB->anio, isbn);
    if (libroBPlus != libroABB) {
        printf("El indice B+ no esta sincronizado. No se elimina el registro.\n");
        return;
    }

    eliminadoABB = NULL;
    eliminadoAVL = NULL;

    /* Primero se retira la clave secundaria; el Libro sigue vivo. */
    resultadoBPlus = eliminarBPlus(raizBPlus, libroABB->anio, isbn);
    resultadoABB = eliminarABB(raizABB, isbn, &eliminadoABB);
    resultadoAVL = eliminarAVL(raizAVL, isbn, &eliminadoAVL, estadisticas);

    if (resultadoBPlus && resultadoABB && resultadoAVL &&
        eliminadoABB == eliminadoAVL && eliminadoABB == libroABB) {
        printf("Libro eliminado correctamente de ABB, AVL y B+:\n");
        mostrarLibro(eliminadoABB);
        free(eliminadoABB);
    } else {
        printf("Error de consistencia al eliminar. Revise los indices.\n");
        printf("No se libera el registro para evitar referencias colgantes.\n");
    }
}

/* El ISBN no se modifica porque es la clave de ambos arboles. */
void modificarLibro(NodoAVL *raizAVL, NodoBPlus **raizBPlus) {
    char isbn[ISBN_TAM];
    char nuevoTitulo[TITULO_TAM];
    char nuevoAutor[AUTOR_TAM];
    int nuevoAnio;
    int anioAnterior;
    Libro *libro;

    printf("\n--- MODIFICAR LIBRO ---\n");
    leerCadena("Ingrese el ISBN del libro: ", isbn, ISBN_TAM);

    libro = buscarAVL(raizAVL, isbn);

    if (libro == NULL) {
        printf("No existe un libro con ese ISBN.\n");
        return;
    }

    printf("\nDatos actuales:");
    mostrarLibro(libro);

    leerCadena("Nuevo titulo: ", nuevoTitulo, TITULO_TAM);
    leerCadena("Nuevo autor: ", nuevoAutor, AUTOR_TAM);
    nuevoAnio = leerEntero("Nuevo anio: ");

    if (nuevoTitulo[0] == '\0' || nuevoAutor[0] == '\0' || nuevoAnio <= 0) {
        printf("Datos no validos. No se modifico el libro.\n");
        return;
    }

    anioAnterior = libro->anio;

    if (buscarBPlus(*raizBPlus, anioAnterior, libro->isbn) != libro) {
        printf("El indice B+ no esta sincronizado. No se modifica el libro.\n");
        return;
    }

    if (nuevoAnio != anioAnterior) {
        /* Inserta primero la nueva clave: si falla, la antigua sigue intacta. */
        libro->anio = nuevoAnio;

        if (!insertarBPlus(raizBPlus, libro)) {
            libro->anio = anioAnterior;
            printf("No se pudo actualizar el indice B+. No se modifico el libro.\n");
            return;
        }

        if (!eliminarBPlus(raizBPlus, anioAnterior, libro->isbn)) {
            eliminarBPlus(raizBPlus, nuevoAnio, libro->isbn);
            libro->anio = anioAnterior;
            printf("No se pudo retirar la clave anterior. Se revirtio el cambio.\n");
            return;
        }
    }

    strcpy(libro->titulo, nuevoTitulo);
    strcpy(libro->autor, nuevoAutor);
    libro->anio = nuevoAnio;

    printf("Libro modificado correctamente.\n");
    if (nuevoAnio != anioAnterior) {
        printf("El indice B+ tambien se actualizo con el nuevo anio.\n");
    }
}

void consultarLibro(NodoAVL *raizAVL) {
    char isbn[ISBN_TAM];
    Libro *libro;

    printf("\n--- BUSCAR LIBRO POR ISBN (AVL) ---\n");
    leerCadena("Ingrese el ISBN: ", isbn, ISBN_TAM);

    libro = buscarAVL(raizAVL, isbn);

    if (libro == NULL) {
        printf("No se encontro el libro.\n");
    } else {
        mostrarLibro(libro);
    }
}

void consultarAutor(NodoABB *raizABB) {
    char autor[AUTOR_TAM];
    int cantidad;

    printf("\n--- BUSCAR POR AUTOR ---\n");
    leerCadena("Ingrese el nombre del autor: ", autor, AUTOR_TAM);

    cantidad = mostrarPorAutorABB(raizABB, autor);

    if (cantidad == 0) {
        printf("No se encontraron libros de ese autor.\n");
    } else {
        printf("\nTotal encontrado: %d libro(s).\n", cantidad);
    }
}



/* Consulta inclusiva por intervalo de anios mediante las hojas enlazadas. */
void consultarRango(NodoBPlus *raizBPlus) {
    int anioInicial;
    int anioFinal;

    printf("\n--- CONSULTA POR RANGO DE ANIOS (B+) ---\n");
    anioInicial = leerEntero("Anio inicial: ");
    anioFinal = leerEntero("Anio final: ");

    if (anioInicial <= 0 || anioFinal <= 0 || anioInicial > anioFinal) {
        printf("Intervalo no valido.\n");
        return;
    }

    if (raizBPlus == NULL) {
        printf("El catalogo esta vacio.\n");
        return;
    }

    printf("\nLibros publicados entre %d y %d (incluidos):\n",
           anioInicial, anioFinal);
    if (consultarRangoBPlus(raizBPlus, anioInicial, anioFinal) == 0) {
        printf("No se encontraron libros en ese intervalo.\n");
    }
}
