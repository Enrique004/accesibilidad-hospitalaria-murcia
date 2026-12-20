// =============================================================================
// bpa.cpp — Búsqueda primero en anchura (diapositivas 33–36)
// =============================================================================
#include "bpa.hpp"

#include <queue>

int bpa(const Grafo& g, int v, std::vector<char>& marca, int tramoCortado) {
    std::queue<int> C;                       // var C: Cola[Nodo]
    marca[v] = 1;                            // marca[v]:= visitado
    C.push(v);                               // InsertaCola (v, C)
    int visitados = 1;
    while (!C.empty()) {                     // mientras NOT EsVacíaCola (C)
        const int x = C.front();             // x:= FrenteCola (C)
        C.pop();                             // SuprimirCola (C)
        for (const Arco& a : g.adyacentes(x)) {   // para cada nodo y adyacente a x
            if (a.tramo == tramoCortado) continue;  // el tramo cortado no se puede usar
            const int y = a.destino;
            if (!marca[y]) {                 // si marca[y] == noVisitado
                marca[y] = 1;
                C.push(y);
                ++visitados;
            }
        }
    }
    return visitados;
}
