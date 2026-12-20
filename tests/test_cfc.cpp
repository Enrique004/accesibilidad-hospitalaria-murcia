// =============================================================================
// test_cfc.cpp — Comprobación de los componentes fuertemente conexos
//
// 1) Ejemplo pequeño hecho a mano, con la solución conocida.
// 2) 500 grafos aleatorios pequeños: se compara con la definición
//    (v y w están en el mismo componente si hay camino de v a w y de w a v),
//    calculada por fuerza bruta, y la versión recursiva con la iterativa.
// =============================================================================
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

#include "cfc.hpp"

namespace {

int fallos = 0;
void comprobar(bool cond, const char* que) {
    if (!cond) { ++fallos; std::cerr << "FALLO: " << que << '\n'; }
}

// alcanza[v][w] = hay camino de v a w (por definición, de v a v siempre)
std::vector<std::vector<char>> alcanzables(const Grafo& g) {
    int n = g.numVertices();
    std::vector<std::vector<char>> r(n, std::vector<char>(n, 0));
    for (int v = 0; v < n; ++v) {
        std::vector<int> pila{v};
        r[v][v] = 1;
        while (!pila.empty()) {
            int x = pila.back(); pila.pop_back();
            for (const Arco& a : g.adyacentes(x))
                if (!r[v][a.destino]) { r[v][a.destino] = 1; pila.push_back(a.destino); }
        }
    }
    return r;
}

bool coincideConDefinicion(const Grafo& g, const ResultadoCFC& c) {
    auto r = alcanzables(g);
    for (int v = 0; v < g.numVertices(); ++v)
        for (int w = 0; w < g.numVertices(); ++w)
            if ((c.componente[v] == c.componente[w]) != (r[v][w] && r[w][v])) return false;
    return true;
}

}  // namespace

int main() {
    // 1) Ejemplo: 0->1->2->0 forman un ciclo; 2->3; 3->4->3; 5 aislado.
    //    Componentes esperados: {0,1,2}, {3,4}, {5}.
    Grafo g(6);
    int aristas[][2] = {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 3}};
    for (auto& e : aristas) g.insertarArco(e[0], e[1], 1.0, 0);
    for (VersionBpp ver : {VersionBpp::Recursiva, VersionBpp::Iterativa}) {
        ResultadoCFC c = componentesFuertementeConexos(g, ver);
        comprobar(c.numComponentes == 3, "ejemplo: 3 componentes");
        comprobar(c.componente[0] == c.componente[1] && c.componente[1] == c.componente[2], "ejemplo: {0,1,2}");
        comprobar(c.componente[3] == c.componente[4] && c.componente[3] != c.componente[0], "ejemplo: {3,4}");
        comprobar(c.componente[5] != c.componente[0] && c.componente[5] != c.componente[3], "ejemplo: {5}");
    }

    // 2) Grafos aleatorios
    std::mt19937 rng(2026);
    for (int prueba = 0; prueba < 500; ++prueba) {
        int n = 1 + static_cast<int>(rng() % 30);
        int a = static_cast<int>(rng() % (2 * n + 1));
        Grafo h(n);
        for (int i = 0; i < a; ++i) h.insertarArco(rng() % n, rng() % n, 1.0, i);
        ResultadoCFC rec = componentesFuertementeConexos(h, VersionBpp::Recursiva);
        ResultadoCFC ite = componentesFuertementeConexos(h, VersionBpp::Iterativa);
        comprobar(rec.npost == ite.npost, "aleatorio: mismo npost en las dos versiones");
        comprobar(rec.componente == ite.componente, "aleatorio: mismas componentes en las dos versiones");
        comprobar(coincideConDefinicion(h, ite), "aleatorio: coincide con la definición");
    }

    if (fallos == 0) std::cout << "test_cfc: todas las pruebas correctas (1 ejemplo + 500 grafos aleatorios)\n";
    return fallos == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
