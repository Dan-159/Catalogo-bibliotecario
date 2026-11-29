#include <stdio.h>

#include <bplus.h>

void mostrarHojasBPlus(NodoBPlus *raiz) {
    NodoBPlus *hoja;
    int i;

    if (raiz == NULL) {
        printf("El arbol B+ esta vacio.\n");
        return;
    }

    hoja = raiz;
    while (!hoja->esHoja) hoja = hoja->hijos[0];

    printf("\n--- HOJAS DEL ARBOL B+ (ORDEN ANIO, ISBN) ---\n");
    while (hoja != NULL) {
        printf("[ ");
        for (i = 0; i < hoja->cantidad; i++) {
            printf("(%d, %s) ", hoja->claves[i].anio, hoja->claves[i].isbn);
        }
        printf("] -> ");
        hoja = hoja->siguiente;
    }
    printf("NULL\n");
}