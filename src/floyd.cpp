// =============================================================================
// floyd.cpp — Algoritmo de Floyd con la matriz P de nodos intermedios
// =============================================================================
#include "floyd.hpp"

#include <algorithm>

ResultadoFloyd floyd(const Grafo& g) {
    const int n = g.numVertices();
    const std::size_t N = static_cast<std::size_t>(n);
    ResultadoFloyd r;
    r.n = n;

    // D:= C
    r.D.assign(N * N, INFINITO);
    for (int i = 0; i < n; ++i) {
        r.D[i * N + i] = 0.0;
        for (const Arco& a : g.adyacentes(i))
            r.D[i * N + a.destino] = std::min(r.D[i * N + a.destino], a.tiempo);
    }
    // P:= 0
    r.P.assign(N * N, SIN_NODO);

    // En el paso k, el nodo k actúa de pivote (diapositiva 64)
    for (int k = 0; k < n; ++k) {
        const double* filaK = &r.D[k * N];
        for (int i = 0; i < n; ++i) {
            double* filaI = &r.D[i * N];
            int* filaP = &r.P[i * N];
            const double dik = filaI[k];
            for (int j = 0; j < n; ++j) {
                if (dik + filaK[j] < filaI[j]) {  // si D[i, k] + D[k, j] < D[i, j]
                    filaI[j] = dik + filaK[j];
                    filaP[j] = k;
                }
            }
        }
    }
    return r;
}

// operación camino (i, j: entero)          (diapositiva 67)
//     k:= P[i, j]
//     si k ≠ 0 entonces
//         camino (i, k);  escribe (k);  camino (k, j)
void camino(const ResultadoFloyd& r, int i, int j, std::vector<int>& intermedios) {
    const int k = r.p(i, j);
    if (k != SIN_NODO) {
        camino(r, i, k, intermedios);
        intermedios.push_back(k);
        camino(r, k, j, intermedios);
    }
}
