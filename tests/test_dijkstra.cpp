// =============================================================================
// test_dijkstra.cpp — Comprobación de las dos versiones de Dijkstra
//
// 1) Ejemplo pequeño hecho a mano, con un origen y con dos orígenes.
// 2) 300 grafos aleatorios: las dos versiones dan los mismos D, y D cumple las
//    condiciones que definen los caminos mínimos (con pesos positivos):
//      a) D[origen] = 0;
//      b) para todo arco <v, w>: D[w] <= D[v] + C[v, w]  (ningún atajo posible);
//      c) para todo w con P[w] != SIN_NODO: D[w] = D[P[w]] + C[P[w], w]
//         (el camino que guarda P existe y cuesta exactamente D[w]).
//    Además, los nodos con D = INFINITO son justo los no alcanzables.
// 3) En los mismos grafos: la versión con matriz de costes da los mismos D, y
//    los subgrafos sin un tramo e inducido se construyen bien.
// =============================================================================
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "dijkstra.hpp"

namespace {

int fallos = 0;
void comprobar(bool cond, const char* que) {
    if (!cond) { ++fallos; std::cerr << "FALLO: " << que << '\n'; }
}

bool cerca(double a, double b) { return (std::isinf(a) && std::isinf(b)) || std::fabs(a - b) < 1e-9; }

bool cumpleCondiciones(const Grafo& g, const std::vector<int>& origenes, const ResultadoDijkstra& r) {
    const int n = g.numVertices();
    std::vector<char> esOrigen(n, 0), alcanzable(n, 0);
    for (int o : origenes) { esOrigen[o] = 1; if (r.D[o] != 0.0) return false; }       // a)
    // alcanzables por recorrido desde los orígenes
    std::vector<int> pila(origenes.begin(), origenes.end());
    for (int o : origenes) alcanzable[o] = 1;
    while (!pila.empty()) {
        int v = pila.back(); pila.pop_back();
        for (const Arco& a : g.adyacentes(v))
            if (!alcanzable[a.destino]) { alcanzable[a.destino] = 1; pila.push_back(a.destino); }
    }
    for (int v = 0; v < n; ++v) {
        if (std::isinf(r.D[v]) == static_cast<bool>(alcanzable[v])) return false;
        for (const Arco& a : g.adyacentes(v))                                            // b)
            if (r.D[a.destino] > r.D[v] + a.tiempo + 1e-9) return false;
        if (r.P[v] != SIN_NODO) {                                                         // c)
            double mejor = INFINITO;
            for (const Arco& a : g.adyacentes(r.P[v]))
                if (a.destino == v) mejor = std::min(mejor, a.tiempo);
            if (!cerca(r.D[v], r.D[r.P[v]] + mejor)) return false;
        } else if (!esOrigen[v] && !std::isinf(r.D[v])) {
            return false;
        }
    }
    return true;
}

}  // namespace

int main() {
    // 1) Ejemplo:  0->1 (7), 0->2 (9), 0->5 (14), 1->2 (10), 1->3 (15),
    //              2->3 (11), 2->5 (2), 3->4 (6), 5->4 (9)
    Grafo g(6);
    int arcos[][3] = {{0, 1, 7}, {0, 2, 9}, {0, 5, 14}, {1, 2, 10}, {1, 3, 15},
                      {2, 3, 11}, {2, 5, 2}, {3, 4, 6}, {5, 4, 9}};
    for (auto& e : arcos) g.insertarArco(e[0], e[1], e[2], 0);

    for (auto f : {dijkstraN2, dijkstraMonticulo}) {
        // Un origen (nodo 0): D = 0, 7, 9, 20, 20, 11
        ResultadoDijkstra r = f(g, {0});
        std::vector<double> D = {0, 7, 9, 20, 20, 11};
        std::vector<int> P = {SIN_NODO, 0, 0, 2, 5, 2};
        comprobar(r.D == D, "ejemplo: D con origen 0");
        comprobar(r.P == P, "ejemplo: P con origen 0");
        comprobar(caminoHasta(r, 4) == std::vector<int>({0, 2, 5, 4}), "ejemplo: camino hasta 4");
        // Dos orígenes (0 y 3), como los hospitales: el 4 pasa a depender del 3
        ResultadoDijkstra r2 = f(g, {0, 3});
        comprobar(r2.D[4] == 6 && r2.P[4] == 3 && r2.D[3] == 0, "ejemplo: dos orígenes");
        std::vector<int> o = origenDelCamino(r2);
        comprobar(o[4] == 3 && o[5] == 0 && o[1] == 0, "ejemplo: origen de cada camino");
    }

    // 2) Grafos aleatorios
    std::mt19937 rng(2026);
    std::uniform_real_distribution<double> peso(0.01, 100.0);
    for (int prueba = 0; prueba < 300; ++prueba) {
        int n = 1 + static_cast<int>(rng() % 60);
        int a = static_cast<int>(rng() % (4 * n + 1));
        Grafo h(n);
        for (int i = 0; i < a; ++i) h.insertarArco(rng() % n, rng() % n, peso(rng), i);
        std::vector<int> origenes;
        for (int k = 1 + static_cast<int>(rng() % 3); k > 0; --k) origenes.push_back(rng() % n);
        ResultadoDijkstra x = dijkstraN2(h, origenes), y = dijkstraMonticulo(h, origenes);
        bool iguales = true;
        for (int v = 0; v < n; ++v) iguales = iguales && cerca(x.D[v], y.D[v]);
        comprobar(iguales, "aleatorio: mismos D en las dos versiones");
        comprobar(cumpleCondiciones(h, origenes, x), "aleatorio: O(n²) cumple las condiciones");
        comprobar(cumpleCondiciones(h, origenes, y), "aleatorio: montículo cumple las condiciones");

        // Versión con matriz de costes (diapositivas 58–59 literales)
        ResultadoDijkstra z = dijkstraMatriz(matrizDeCostes(h), n, origenes);
        bool igualesMatriz = true;
        for (int v = 0; v < n; ++v) igualesMatriz = igualesMatriz && cerca(x.D[v], z.D[v]);
        comprobar(igualesMatriz, "aleatorio: la versión con matriz da los mismos D");

        // Subgrafo sin un tramo: desaparecen sus arcos y solo ellos
        if (a > 0) {
            const int t = static_cast<int>(rng() % a);
            std::vector<char> cortado(a, 0);
            cortado[t] = 1;
            Grafo s = h.sinTramos(cortado);
            int quedan = 0, conT = 0;
            for (int v = 0; v < n; ++v) {
                for (const Arco& arco : s.adyacentes(v)) quedan += arco.tramo != t;
                for (const Arco& arco : h.adyacentes(v)) conT += arco.tramo == t;
            }
            comprobar(s.numArcos() == h.numArcos() - conT && quedan == s.numArcos(), "aleatorio: sinTramos");
        }
        // Subgrafo inducido por todos los vértices en orden inverso: mismos costes
        std::vector<int> inverso(n);
        for (int v = 0; v < n; ++v) inverso[v] = n - 1 - v;
        Grafo ind = h.inducido(inverso);
        ResultadoDijkstra wInd = dijkstraMonticulo(ind, {n - 1 - origenes[0]});
        ResultadoDijkstra w0 = dijkstraMonticulo(h, {origenes[0]});
        bool igualesInd = ind.numArcos() == h.numArcos();
        for (int v = 0; v < n; ++v) igualesInd = igualesInd && cerca(w0.D[v], wInd.D[n - 1 - v]);
        comprobar(igualesInd, "aleatorio: subgrafo inducido renumerado");
    }

    if (fallos == 0) std::cout << "test_dijkstra: todas las pruebas correctas (ejemplo + 300 grafos aleatorios)\n";
    return fallos == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
