// =============================================================================
// dijkstra.cpp — Las dos implementaciones del algoritmo de Dijkstra
// =============================================================================
#include "dijkstra.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

// -----------------------------------------------------------------------------
// Versión O(n²): diapositivas 58–59
//
//   Inicialización: para v:= 2, ..., n hacer
//       D[v]:= C[1, v];  P[v]:= 1;  S[v]:= FALSE
//   finpara
//   para i:= 1, ..., n-1 hacer
//       v:= nodo con S[v]==FALSE y mínimo D[v]
//       S[v]:= TRUE
//       para cada nodo w adyacente a v hacer
//           si (NOT S[w]) AND (D[v]+C[v,w]<D[w]) entonces
//               D[w]:= D[v] + C[v, w]
//               P[w]:= v
//           finsi
//       finpara
//   finpara
//
// Con el nodo ficticio como «nodo 1», los n nodos reales son los «2..n» de los
// apuntes, así que el bucle da n vueltas. La inicialización «D[v]:= C[1, v]» es
// D = 0 para los hospitales (coste 0 desde el ficticio) e INFINITO para el resto.
// -----------------------------------------------------------------------------
ResultadoDijkstra dijkstraN2(const Grafo& g, const std::vector<int>& origenes) {
    const int n = g.numVertices();
    ResultadoDijkstra r;
    r.D.assign(n, INFINITO);
    r.P.assign(n, SIN_NODO);
    std::vector<char> S(n, false);
    for (int o : origenes) r.D[o] = 0.0;  // D[v]:= C[1, v] = 0;  P[v]:= ficticio

    for (int i = 0; i < n; ++i) {
        // v:= nodo con S[v]==FALSE y mínimo D[v]   — O(n)
        int v = SIN_NODO;
        for (int x = 0; x < n; ++x)
            if (!S[x] && (v == SIN_NODO || r.D[x] < r.D[v])) v = x;
        if (v == SIN_NODO) break;  // no ocurre (quedan n - i nodos sin escoger); evita un aviso del compilador
        S[v] = true;
        // para cada nodo w adyacente a v hacer ...
        for (const Arco& a : g.adyacentes(v)) {
            const int w = a.destino;
            if (!S[w] && r.D[v] + a.tiempo < r.D[w]) {
                r.D[w] = r.D[v] + a.tiempo;
                r.P[w] = v;
            }
        }
    }
    return r;
}

// -----------------------------------------------------------------------------
// Versión O(n²) con matriz de costes: el mismo pseudocódigo, con C[v, w] leído
// de la matriz. Los nodos adyacentes a v son los w con C[v, w] < INFINITO.
// -----------------------------------------------------------------------------
ResultadoDijkstra dijkstraMatriz(const std::vector<double>& C, int n, const std::vector<int>& origenes) {
    const std::size_t N = static_cast<std::size_t>(n);
    ResultadoDijkstra r;
    r.D.assign(n, INFINITO);
    r.P.assign(n, SIN_NODO);
    std::vector<char> S(n, false);
    for (int o : origenes) r.D[o] = 0.0;
    for (int i = 0; i < n; ++i) {
        int v = SIN_NODO;
        for (int x = 0; x < n; ++x)
            if (!S[x] && (v == SIN_NODO || r.D[x] < r.D[v])) v = x;
        if (v == SIN_NODO) break;  // no ocurre (quedan n - i nodos sin escoger); evita un aviso del compilador
        S[v] = true;
        const double* fila = &C[v * N];
        for (int w = 0; w < n; ++w) {
            if (fila[w] == INFINITO) continue;  // w no es adyacente a v
            if (!S[w] && r.D[v] + fila[w] < r.D[w]) {
                r.D[w] = r.D[v] + fila[w];
                r.P[w] = v;
            }
        }
    }
    return r;
}

// -----------------------------------------------------------------------------
// Versión O(a·log n): el mismo algoritmo, cambiando solo cómo se elige v.
//
// En lugar de recorrer los n nodos buscando el mínimo D[v], los candidatos se
// guardan en una cola de prioridad (montículo de mínimos) ordenada por D.
// std::priority_queue no permite rebajar la prioridad de un elemento que ya
// está dentro, así que cuando D[w] mejora se inserta otra entrada (D[w], w) y,
// al sacar una entrada de un nodo que ya está en S, se descarta. La cola tiene
// como mucho a + n entradas: cada operación cuesta O(log a) = O(log n), porque
// a < n², y en total O(a·log n).
// -----------------------------------------------------------------------------
ResultadoDijkstra dijkstraMonticulo(const Grafo& g, const std::vector<int>& origenes) {
    const int n = g.numVertices();
    ResultadoDijkstra r;
    r.D.assign(n, INFINITO);
    r.P.assign(n, SIN_NODO);
    std::vector<char> S(n, false);

    using Entrada = std::pair<double, int>;  // (D[v], v)
    std::priority_queue<Entrada, std::vector<Entrada>, std::greater<Entrada>> candidatos;
    for (int o : origenes) {
        r.D[o] = 0.0;
        candidatos.push({0.0, o});
    }

    while (!candidatos.empty()) {
        // v:= nodo con S[v]==FALSE y mínimo D[v]   — O(log n)
        const int v = candidatos.top().second;
        candidatos.pop();
        if (S[v]) continue;  // entrada antigua de un nodo ya escogido
        S[v] = true;
        for (const Arco& a : g.adyacentes(v)) {
            const int w = a.destino;
            if (!S[w] && r.D[v] + a.tiempo < r.D[w]) {
                r.D[w] = r.D[v] + a.tiempo;
                r.P[w] = v;
                candidatos.push({r.D[w], w});
            }
        }
    }
    // Los nodos sin camino nunca entran en la cola: se quedan con D = INFINITO,
    // igual que en la versión O(n²).
    return r;
}

std::vector<int> origenDelCamino(const ResultadoDijkstra& r) {
    const int n = static_cast<int>(r.P.size());
    std::vector<int> origen(n, SIN_NODO);
    std::vector<int> pendientes;
    for (int v = 0; v < n; ++v) {
        if (r.D[v] == INFINITO || origen[v] != SIN_NODO) continue;
        // Retroceder por P hasta el origen o hasta un nodo ya resuelto
        int x = v;
        while (origen[x] == SIN_NODO && r.P[x] != SIN_NODO) {
            pendientes.push_back(x);
            x = r.P[x];
        }
        const int o = origen[x] != SIN_NODO ? origen[x] : x;  // x sin anterior: es un origen
        origen[x] = o;
        for (int y : pendientes) origen[y] = o;
        pendientes.clear();
    }
    return origen;
}

std::vector<int> caminoHasta(const ResultadoDijkstra& r, int v) {
    std::vector<int> camino;
    if (r.D[v] == INFINITO) return camino;
    for (int x = v; x != SIN_NODO; x = r.P[x]) camino.push_back(x);
    std::reverse(camino.begin(), camino.end());
    return camino;
}
