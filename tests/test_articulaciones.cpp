// =============================================================================
// test_articulaciones.cpp — Comprobación de puntos de articulación, puentes y BPA
//
// 1) Ejemplo hecho a mano, con dos tramos paralelos.
// 2) 400 grafos no dirigidos aleatorios (con aristas paralelas y lazos):
//    - puntos de articulación frente al «posible algoritmo» de la diapositiva 86:
//      eliminar los nodos uno a uno y comprobar con BPA si aumenta el número de
//      componentes conexas;
//    - puentes frente a la definición: al quitar la arista, sus extremos dejan
//      de estar conectados (comprobado con BPA);
//    - versión recursiva frente a iterativa;
//    - experimento E2: accidentes que quedan sin hospital al cortar cada puente
//      o eliminar cada punto de articulación, frente a hacerlo de verdad y
//      buscar con BPA las partes que quedan.
// =============================================================================
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <vector>

#include "articulaciones.hpp"
#include "bpa.hpp"

namespace {

int fallos = 0;
void comprobar(bool cond, const char* que) {
    if (!cond) { ++fallos; std::cerr << "FALLO: " << que << '\n'; }
}

void arista(Grafo& g, int u, int v, int tramo) {
    g.insertarArco(u, v, 1.0, tramo);
    if (u != v) g.insertarArco(v, u, 1.0, tramo);
}

// Componentes conexas sin contar el nodo 'quitado' (-1: ninguno), con BPA.
int componentes(const Grafo& g, int quitado) {
    std::vector<char> marca(g.numVertices(), 0);
    if (quitado >= 0) marca[quitado] = 1;
    int c = 0;
    for (int v = 0; v < g.numVertices(); ++v)
        if (!marca[v]) { ++c; bpa(g, v, marca); }
    return c;
}

std::set<int> tramosPuente(const ResultadoArticulaciones& r) {
    std::set<int> s;
    for (const Puente& p : r.puentes) s.insert(p.tramo);
    return s;
}

}  // namespace

int main() {
    // 1) Ejemplo: triángulo 0-1-2, puente 2-3, triángulo 3-4-5,
    //    dos tramos paralelos 5-6 (no son puente) y puente 6-7.
    Grafo g(8);
    int aristas[][2] = {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 5}, {5, 3}, {5, 6}, {5, 6}, {6, 7}};
    int t = 0;
    for (auto& e : aristas) arista(g, e[0], e[1], t++);
    for (VersionBpp ver : {VersionBpp::Recursiva, VersionBpp::Iterativa}) {
        ResultadoArticulaciones r = puntosDeArticulacion(g, ver);
        std::vector<char> esperado = {0, 0, 1, 1, 0, 1, 1, 0};
        comprobar(r.esArticulacion == esperado, "ejemplo: puntos de articulación 2, 3, 5 y 6");
        comprobar(tramosPuente(r) == std::set<int>({3, 9}), "ejemplo: puentes 2-3 y 6-7 (los tramos paralelos 5-6 no)");
        comprobar(r.numArboles == 1, "ejemplo: una componente conexa");
    }

    // 2) Grafos aleatorios
    std::mt19937 rng(2026);
    for (int prueba = 0; prueba < 400; ++prueba) {
        const int n = 1 + static_cast<int>(rng() % 25);
        const int a = static_cast<int>(rng() % (2 * n + 1));
        Grafo h(n);
        std::vector<std::pair<int, int>> ext;
        for (int i = 0; i < a; ++i) {
            int u = rng() % n, v = rng() % n;
            arista(h, u, v, i);
            ext.push_back({u, v});
        }
        ResultadoArticulaciones rec = puntosDeArticulacion(h, VersionBpp::Recursiva);
        ResultadoArticulaciones ite = puntosDeArticulacion(h, VersionBpp::Iterativa);
        comprobar(rec.esArticulacion == ite.esArticulacion && rec.bajo == ite.bajo && rec.nbpp == ite.nbpp,
                  "aleatorio: recursiva e iterativa coinciden");
        comprobar(tramosPuente(rec) == tramosPuente(ite), "aleatorio: mismos puentes en las dos versiones");

        // Diapositiva 86: eliminar los nodos uno a uno
        const int c0 = componentes(h, -1);
        bool artOk = true;
        for (int v = 0; v < n; ++v)
            artOk = artOk && ((componentes(h, v) > c0) == static_cast<bool>(ite.esArticulacion[v]));
        comprobar(artOk, "aleatorio: articulaciones = eliminar nodos uno a uno (diap. 86)");

        // Puentes: quitar cada arista y ver si sus extremos siguen conectados
        std::set<int> esperados;
        for (int i = 0; i < a; ++i) {
            if (ext[i].first == ext[i].second) continue;  // un lazo nunca es puente
            std::vector<char> marca(n, 0);
            bpa(h, ext[i].first, marca, i);
            if (!marca[ext[i].second]) esperados.insert(i);
        }
        comprobar(tramosPuente(ite) == esperados, "aleatorio: puentes = definición");

        // E2: accidentes y hospitales aleatorios en los vértices
        std::vector<int> acc(n), gra(n), hos(n);
        for (int v = 0; v < n; ++v) {
            acc[v] = rng() % 3;
            gra[v] = acc[v] ? static_cast<int>(rng() % (acc[v] + 1)) : 0;
            hos[v] = (rng() % 6 == 0) ? 1 : 0;
        }
        DependenciaAccidentes dep = accidentesSinHospital(ite, acc, gra, hos);
        // Suma de accidentes de las partes sin hospital, buscando las partes con BPA
        auto perdidos = [&](std::vector<char> marca, int tramo, const std::vector<int>& inicios, bool graves) {
            int total = 0;
            for (int x : inicios) {
                if (marca[x]) continue;
                std::vector<int> parte;
                bpa(h, x, marca, tramo, &parte);
                int a2 = 0, h2 = 0;
                for (int y : parte) { a2 += graves ? gra[y] : acc[y]; h2 += hos[y]; }
                if (h2 == 0) total += a2;
            }
            return total;
        };
        bool e2ok = true;
        for (std::size_t i = 0; i < ite.puentes.size(); ++i) {
            const Puente& p = ite.puentes[i];
            std::vector<char> marca(n, 0);
            e2ok = e2ok && perdidos(marca, p.tramo, {p.w, p.v}, false) == dep.perdidosPuente[i] &&
                   perdidos(marca, p.tramo, {p.w, p.v}, true) == dep.gravesPuente[i];
        }
        for (int v = 0; v < n; ++v) {
            if (!ite.esArticulacion[v]) { e2ok = e2ok && dep.perdidosArticulacion[v] == 0; continue; }
            std::vector<char> marca(n, 0);
            marca[v] = 1;  // el cruce eliminado
            std::vector<int> vecinos;
            for (const Arco& a : h.adyacentes(v)) vecinos.push_back(a.destino);
            e2ok = e2ok && perdidos(marca, -1, vecinos, false) == dep.perdidosArticulacion[v] &&
                   perdidos(marca, -1, vecinos, true) == dep.gravesArticulacion[v];
        }
        comprobar(e2ok, "aleatorio: E2 = cortar de verdad y buscar las partes con BPA");
    }

    if (fallos == 0) std::cout << "test_articulaciones: todas las pruebas correctas (ejemplo + 400 grafos aleatorios)\n";
    return fallos == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
