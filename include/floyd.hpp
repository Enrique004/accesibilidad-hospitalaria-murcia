// =============================================================================
// floyd.hpp — Caminos mínimos entre todos los pares: algoritmo de Floyd
//             (Tema 4, apartado 4.3.3.2, diapositivas 62–68)
//
//   D:= C;  P:= 0
//   para k:= 1, ..., n hacer
//       para i:= 1, ..., n hacer
//           para j:= 1, ..., n hacer
//               si D[i, k] + D[k, j] < D[i, j] entonces
//                   D[i, j]:= D[i, k] + D[k, j]
//                   P[i, j]:= k
//
// O(n³) en tiempo y O(n²) en memoria: solo se aplica a las redes reducidas F1
// y F2 (memoria, T2.2). Los nodos se numeran desde 0, así que «P = 0» (sin
// nodo intermedio) se representa con SIN_NODO.
// =============================================================================
#pragma once

#include <vector>

#include "dijkstra.hpp"  // INFINITO, SIN_NODO
#include "grafo.hpp"

struct ResultadoFloyd {
    int n = 0;
    std::vector<double> D;  // D[i*n + j]: coste del camino mínimo de i a j
    std::vector<int> P;     // P[i*n + j]: un nodo intermedio de ese camino (SIN_NODO si es directo)
    double d(int i, int j) const { return D[static_cast<std::size_t>(i) * n + j]; }
    int p(int i, int j) const { return P[static_cast<std::size_t>(i) * n + j]; }
};

// Matriz de costes C (diapositiva 62): C[i, i] = 0, C[i, j] = coste del arco
// <i, j> (el menor si hay varios) e INFINITO si no hay arco.
ResultadoFloyd floyd(const Grafo& g);

// operación camino (i, j) de la diapositiva 67: nodos intermedios del camino
// mínimo de i a j, en orden. El camino completo es i, intermedios..., j.
void camino(const ResultadoFloyd& r, int i, int j, std::vector<int>& intermedios);
