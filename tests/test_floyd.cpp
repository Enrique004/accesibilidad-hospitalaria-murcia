// =============================================================================
// test_floyd.cpp — Comprobación del algoritmo de Floyd
//
// 1) Ejemplo de la diapositiva 68 (grafo dirigido de 3 nodos), con sus
//    matrices D y P y el camino mínimo entre 1 y 2.
// 2) 200 grafos aleatorios: D de Floyd = D de Dijkstra desde cada origen, y
//    cada camino reconstruido con P (diapositiva 67) cuesta exactamente D[i, j].
// =============================================================================
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "floyd.hpp"

namespace {

int fallos = 0;
void comprobar(bool cond, const char* que) {
    if (!cond) { ++fallos; std::cerr << "FALLO: " << que << '\n'; }
}

double costeArco(const Grafo& g, int u, int v) {
    double m = INFINITO;
    for (const Arco& a : g.adyacentes(u)) if (a.destino == v) m = std::min(m, a.tiempo);
    return m;
}

}  // namespace

int main() {
    // 1) Diapositiva 68 (nodos 1, 2, 3 de los apuntes = 0, 1, 2 aquí):
    //    1->2 (8), 1->3 (5), 2->1 (3), 3->2 (2)
    //    D = | 0 7 5 |    P = | 0 3 0 |
    //        | 3 0 8 |        | 0 0 1 |
    //        | 5 2 0 |        | 2 0 0 |
    Grafo g(3);
    g.insertarArco(0, 1, 8, 0);
    g.insertarArco(0, 2, 5, 1);
    g.insertarArco(1, 0, 3, 2);
    g.insertarArco(2, 1, 2, 3);
    ResultadoFloyd f = floyd(g);
    std::vector<double> D = {0, 7, 5, 3, 0, 8, 5, 2, 0};
    const int S = SIN_NODO;
    std::vector<int> P = {S, 2, S, S, S, 0, 1, S, S};  // P de la diapositiva menos 1 (0 = SIN_NODO)
    comprobar(f.D == D, "diapositiva 68: matriz D");
    comprobar(f.P == P, "diapositiva 68: matriz P");
    std::vector<int> c;
    camino(f, 0, 1, c);
    comprobar(c == std::vector<int>({2}), "diapositiva 68: camino de 1 a 2 = 1, 3, 2");

    // 2) Grafos aleatorios
    std::mt19937 rng(2026);
    std::uniform_real_distribution<double> peso(0.01, 100.0);
    for (int prueba = 0; prueba < 200; ++prueba) {
        const int n = 1 + static_cast<int>(rng() % 40);
        const int a = static_cast<int>(rng() % (4 * n + 1));
        Grafo h(n);
        for (int i = 0; i < a; ++i) h.insertarArco(rng() % n, rng() % n, peso(rng), i);
        ResultadoFloyd r = floyd(h);
        bool iguales = true, caminosOk = true;
        for (int s = 0; s < n; ++s) {
            ResultadoDijkstra d = dijkstraMonticulo(h, {s});
            for (int j = 0; j < n; ++j) {
                const double x = r.d(s, j), y = d.D[j];
                if (std::isinf(x) != std::isinf(y) || (!std::isinf(x) && std::fabs(x - y) > 1e-9)) iguales = false;
                if (s == j || std::isinf(x)) continue;
                std::vector<int> cam{s};
                camino(r, s, j, cam);
                cam.push_back(j);
                double suma = 0;
                for (std::size_t k = 0; k + 1 < cam.size(); ++k) suma += costeArco(h, cam[k], cam[k + 1]);
                if (std::fabs(suma - x) > 1e-9) caminosOk = false;
            }
        }
        comprobar(iguales, "aleatorio: Floyd = Dijkstra desde cada origen");
        comprobar(caminosOk, "aleatorio: los caminos de P cuestan D[i, j]");
    }

    if (fallos == 0) std::cout << "test_floyd: todas las pruebas correctas (diapositiva 68 + 200 grafos aleatorios)\n";
    return fallos == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
