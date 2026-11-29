#include <stdio.h>

#include "abb.h"
#include "avl.h"
#include "demostrarCasoDegenerado.h"

/* Compara dos estructuras temporales, sin modificar el catalogo principal. */
void demostrarCasoDegenerado(void) {
    Libro datos[7] = {
        {"0000000001", "Libro 1", "Autor A", 2001},
        {"0000000002", "Libro 2", "Autor A", 2002},
        {"0000000003", "Libro 3", "Autor A", 2003},
        {"0000000004", "Libro 4", "Autor A", 2004},
        {"0000000005", "Libro 5", "Autor A", 2005},
        {"0000000006", "Libro 6", "Autor A", 2006},
        {"0000000007", "Libro 7", "Autor A", 2007}
    };
    NodoABB *abbPrueba;
    NodoAVL *avlPrueba;
    EstadisticasAVL estadisticasPrueba;
    int i;

    abbPrueba = NULL;
    avlPrueba = NULL;
    inicializarEstadisticasAVL(&estadisticasPrueba);

    printf("\n--- CASO DEGENERADO: ISBN ASCENDENTES ---\n");
    printf("Se insertan los mismos 7 ISBN en ABB y AVL.\n");

    for (i = 0; i < 7; i++) {
        if (!insertarABB(&abbPrueba, &datos[i])) {
            printf("Error al construir el ABB temporal.\n");
            liberarNodosABB(abbPrueba);
            liberarNodosAVL(avlPrueba);
            return;
        }

        if (!insertarAVL(&avlPrueba, &datos[i], &estadisticasPrueba)) {
            printf("Error al construir el AVL temporal.\n");
            liberarNodosABB(abbPrueba);
            liberarNodosAVL(avlPrueba);
            return;
        }
    }

    printf("\nABB (girado 90 grados):\n");
    mostrarEstructuraABB(abbPrueba, 0);

    printf("\nAVL (girado 90 grados; se indica altura y FE):\n");
    mostrarEstructuraAVL(avlPrueba, 0);

    printf("\nResultado ABB: %d nodos, altura %d.\n",
           contarNodosABB(abbPrueba), alturaABB(abbPrueba));
    printf("Resultado AVL: %d nodos, altura %d.\n",
           contarNodosAVL(avlPrueba), alturaAVL(avlPrueba));
    printf("Rotaciones primitivas del AVL: %lu.\n",
           totalRotacionesPrimitivasAVL(&estadisticasPrueba));

    printf("\nEn el ABB la altura llega a n porque las claves se insertan ordenadas.\n");
    printf("El AVL reorganiza los nodos para conservar una altura O(log n).\n");

    /* Los libros son un arreglo local; solo se liberan nodos de los arboles. */
    liberarNodosABB(abbPrueba);
    liberarNodosAVL(avlPrueba);
}