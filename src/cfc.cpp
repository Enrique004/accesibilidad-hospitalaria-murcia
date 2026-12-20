// =============================================================================
// cfc.cpp — Búsqueda primero en profundidad y componentes fuertemente conexos
// =============================================================================
#include "cfc.hpp"

#include <algorithm>

namespace {

// ---------------------------------------------------------------------------
// Versión RECURSIVA: diapositiva 29
//
//   operación bpp (v: nodo)
//       marca[v]:= visitado
//       para cada nodo w adyacente a v hacer
//           si marca[w] == noVisitado entonces bpp(w)
//       finpara
// ---------------------------------------------------------------------------
void bppRecursiva(const Grafo& g, int v, std::vector<char>& marca,
                  const std::function<void(int)>& alTerminar) {
    marca[v] = 1;
    for (const Arco& a : g.adyacentes(v))
        if (!marca[a.destino]) bppRecursiva(g, a.destino, marca, alTerminar);
    alTerminar(v);  // fin de la llamada de v: aquí se numera el orden posterior
}

// ---------------------------------------------------------------------------
// Versión ITERATIVA: el mismo algoritmo con una pila explícita.
// Cada elemento de la pila es una "llamada pendiente": el nodo v y por qué
// adyacente se iba (siguiente). Avanzar = seguir el bucle "para cada w";
// apilar = la llamada recursiva bpp(w); desapilar = terminar la llamada de v.
// ---------------------------------------------------------------------------
void bppIterativa(const Grafo& g, int origen, std::vector<char>& marca,
                  const std::function<void(int)>& alTerminar) {
    struct Llamada { int v; std::size_t siguiente; };
    std::vector<Llamada> pila;
    marca[origen] = 1;
    pila.push_back({origen, 0});
    while (!pila.empty()) {
        Llamada& actual = pila.back();
        const std::vector<Arco>& ady = g.adyacentes(actual.v);
        if (actual.siguiente < ady.size()) {
            int w = ady[actual.siguiente++].destino;
            if (!marca[w]) {               // "si marca[w] == noVisitado entonces bpp(w)"
                marca[w] = 1;
                pila.push_back({w, 0});
            }
        } else {                           // fin del bucle: termina la llamada de v
            int v = actual.v;
            pila.pop_back();
            alTerminar(v);
        }
    }
}

}  // namespace

void bpp(const Grafo& g, int v, std::vector<char>& marca,
         const std::function<void(int)>& alTerminar, VersionBpp version) {
    if (version == VersionBpp::Recursiva) bppRecursiva(g, v, marca, alTerminar);
    else bppIterativa(g, v, marca, alTerminar);
}

ResultadoCFC componentesFuertementeConexos(const Grafo& g, VersionBpp version) {
    const int n = g.numVertices();
    ResultadoCFC r;
    r.npost.assign(n, -1);
    r.componente.assign(n, -1);

    // Paso 1: BPP de G numerando en orden posterior (BúsquedaPrimeroEnProfundidad:
    // se lanza bpp(v) desde cada nodo aún no visitado, en orden 0, 1, ..., n-1).
    std::vector<char> marca(n, 0);
    int contador = 0;
    std::vector<int> nodoConNpost(n);  // nodoConNpost[k] = nodo cuyo npost es k
    for (int v = 0; v < n; ++v)
        if (!marca[v])
            bpp(g, v, marca, [&](int x) { r.npost[x] = contador; nodoConNpost[contador] = x; ++contador; },
                version);

    // Paso 2: grafo invertido G'.
    const Grafo gi = g.invertido();

    // Paso 3: BPP en G' empezando por el nodo de mayor npost; mientras queden
    // nodos sin visitar, se continúa con el no visitado de mayor npost.
    std::fill(marca.begin(), marca.end(), 0);
    for (int k = n - 1; k >= 0; --k) {
        int v = nodoConNpost[k];
        if (marca[v]) continue;
        // Paso 4: todo lo que alcanza esta BPP es un árbol = un componente.
        const int id = r.numComponentes++;
        bpp(gi, v, marca, [&](int x) { r.componente[x] = id; }, version);
    }
    return r;
}
