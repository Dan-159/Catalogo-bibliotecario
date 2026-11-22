#include <stdio.h>

#include <abb.h>
#include <avl.h>
#include <bplus.h>

void mostrarEstadisticas(
    NodoABB *raizABB,
    NodoAVL *raizAVL,
    NodoBPlus *raizBPlus,
    EstadisticasAVL *estadisticas
) {
    printf("\n--- COMPARACION DE ESTADISTICAS ---\n");
    printf("Cantidad de libros ABB: %d\n", contarNodosABB(raizABB));
    printf("Altura ABB: %d nivel(es)\n", alturaABB(raizABB));
    printf("Cantidad de libros AVL: %d\n", contarNodosAVL(raizAVL));
    printf("Altura AVL: %d nivel(es)\n", alturaAVL(raizAVL));

    printf("\n--- ROTACIONES ACUMULADAS DEL AVL ---\n");
    printf("Casos LL: %lu\n", estadisticas->casosLL);
    printf("Casos RR: %lu\n", estadisticas->casosRR);
    printf("Casos LR: %lu\n", estadisticas->casosLR);
    printf("Casos RL: %lu\n", estadisticas->casosRL);
    printf("Reequilibrios simples: %lu\n", estadisticas->rotacionesSimples);
    printf("Reequilibrios dobles: %lu\n", estadisticas->rotacionesDobles);
    printf("Rotaciones primitivas ejecutadas: %lu\n",
           totalRotacionesPrimitivasAVL(estadisticas));
    printf("Nota: una rotacion doble equivale a dos rotaciones primitivas.\n");

    printf("\n--- ESTADISTICAS DEL B+ (INDICE POR ANIO) ---\n");
    printf("Libros indexados: %d\n", contarLibrosBPlus(raizBPlus));
    printf("Altura B+: %d nivel(es)\n", alturaBPlus(raizBPlus));
    printf("Nodos B+: %d\n", contarNodosBPlus(raizBPlus));
    printf("Hojas B+: %d\n", contarHojasBPlus(raizBPlus));
    printf("Validacion estructural: %s\n",
           validarBPlus(raizBPlus) ? "CORRECTA" : "ERROR");
}
