// =============================================================================
// dijkstra.hpp — Caminos mínimos desde un origen: algoritmo de Dijkstra
//                (Tema 4, apartado 4.3.3.1, diapositivas 53–61)
//
// Uso en el proyecto (memoria, T2.2):
//   - Se ejecuta sobre el GRAFO INVERTIDO G' (diapositiva 74). Un camino de w a
//     v en G' es un camino de v a w en G, así que D[v] en G' es el tiempo
//     mínimo PARA IR desde v hasta el hospital en la red real.
//   - Varios orígenes: los 10 hospitales. Equivale a añadir un nodo ficticio
//     unido a cada hospital con coste 0 y usarlo como el «nodo 1» de los
//     apuntes: los hospitales empiezan con D = 0 y P = SIN_NODO (el ficticio).
//
// Dos versiones (decisión de T2.2, opción C):
//   - dijkstraN2:  pseudocódigo de las diapositivas 58–59 con listas de
//                  adyacencia: O(n²) (diapositiva 61).
//   - dijkstraMonticulo: la «modificación» de la diapositiva 61 que da
//                  O(a·log n) cuando a << n². El nodo de T con mínimo D[v] se
//                  saca de una cola de prioridad (std::priority_queue).
//
// Los pesos deben ser positivos (diapositiva 53): lo comprueba leerGrafo().
// =============================================================================
#pragma once

#include <limits>
#include <vector>

#include "grafo.hpp"

constexpr double INFINITO = std::numeric_limits<double>::infinity();
constexpr int SIN_NODO = -1;

struct ResultadoDijkstra {
    std::vector<double> D;  // D[v]: coste del camino mínimo (segundos); INFINITO si no hay camino
    std::vector<int> P;     // P[v]: último nodo antes de v en el camino mínimo (diapositiva 56)
};

ResultadoDijkstra dijkstraN2(const Grafo& g, const std::vector<int>& origenes);

// La versión O(n²) con MATRIZ de costes, literal de las diapositivas 58–59
// («C: array [1..n, 1..n] de real»). «Para cada nodo w adyacente a v» recorre
// la fila v entera de la matriz. Solo para grafos pequeños (experimento E5).
ResultadoDijkstra dijkstraMatriz(const std::vector<double>& C, int n, const std::vector<int>& origenes);
ResultadoDijkstra dijkstraMonticulo(const Grafo& g, const std::vector<int>& origenes);

// Origen del camino mínimo de cada nodo, siguiendo P hacia atrás como en la
// diapositiva 57 (… P[P[w]], P[w], w) hasta llegar a un nodo sin anterior.
// Devuelve SIN_NODO para los nodos sin camino.
std::vector<int> origenDelCamino(const ResultadoDijkstra& r);

// Camino mínimo hasta v reconstruido con P (diapositiva 57), desde el origen hasta v.
std::vector<int> caminoHasta(const ResultadoDijkstra& r, int v);
