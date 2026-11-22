#include <stdio.h>

#include "abb.h"
#include "avl.h"
#include "mostrarRecorridos.h"

void mostrarRecorridos(NodoABB *raizABB, NodoAVL *raizAVL) {
    if (raizABB == NULL && raizAVL == NULL) {
        printf("Los indices estan vacios.\n");
        return;
    }

    printf("\n========== RECORRIDOS ABB ==========" );
    if (raizABB == NULL) {
        printf("\nABB vacio.\n");
    } else {
        printf("\n--- INORDEN ---\n");
        inordenABB(raizABB);
        printf("\n--- PREORDEN ---\n");
        preordenABB(raizABB);
        printf("\n--- POSTORDEN ---\n");
        postordenABB(raizABB);
    }

    printf("\n========== RECORRIDOS AVL ==========");
    if (raizAVL == NULL) {
        printf("\nAVL vacio.\n");
    } else {
        printf("\n--- INORDEN ---\n");
        inordenAVL(raizAVL);
        printf("\n--- PREORDEN ---\n");
        preordenAVL(raizAVL);
        printf("\n--- POSTORDEN ---\n");
        postordenAVL(raizAVL);
    }
}

