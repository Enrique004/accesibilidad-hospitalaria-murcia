// =============================================================================
// articulaciones.cpp — Puntos de articulación y puentes (diapositivas 84–89)
// =============================================================================
#include "articulaciones.hpp"

#include <algorithm>

namespace {

struct Estado {
    const Grafo& g;
    ResultadoArticulaciones& r;
    int contador = 0;  // último nbpp asignado

    // Comienzo de la llamada de v: paso 1 (numerar) y valor inicial de bajo[v].
    void entrar(int v, int padre, int tramo) {
        r.nbpp[v] = ++contador;
        r.bajo[v] = r.nbpp[v];  // bajo[v]:= mínimo { nbpp[v], ...
        r.padre[v] = padre;
        r.tramoPadre[v] = tramo;
        r.descendientes[v] = 1;
    }

    // Arista (v, z) hacia un nodo ya visitado: es un arco de retroceso salvo que
    // sea el mismo tramo por el que se llegó a v.
    void retroceso(int v, int z, int tramo) {
        if (tramo != r.tramoPadre[v]) r.bajo[v] = std::min(r.bajo[v], r.nbpp[z]);  // nbpp[z]
    }

    // Fin de la llamada del hijo w de v: bajo[y] y condiciones 4 y de puente.
    void terminarHijo(int v, int w) {
        r.bajo[v] = std::min(r.bajo[v], r.bajo[w]);  // bajo[y] | y hijo de v
        r.descendientes[v] += r.descendientes[w];
        if (r.padre[v] != SIN_PADRE && r.bajo[w] >= r.nbpp[v]) r.esArticulacion[v] = 1;  // condición 4
        if (r.bajo[w] > r.nbpp[v]) r.puentes.push_back({v, w, r.tramoPadre[w]});
    }
};

// ---------------------------------------------------------------------------
// Versión RECURSIVA: la bpp de la diapositiva 29 con los cálculos de la 87.
// ---------------------------------------------------------------------------
void bppRecursiva(Estado& e, int v, int padre, int tramo) {
    e.entrar(v, padre, tramo);
    for (const Arco& a : e.g.adyacentes(v)) {
        const int w = a.destino;
        if (e.r.nbpp[w] == 0) {        // marca[w] == noVisitado: w es hijo de v
            bppRecursiva(e, w, v, a.tramo);
            e.terminarHijo(v, w);
        } else {
            e.retroceso(v, w, a.tramo);
        }
    }
}

// ---------------------------------------------------------------------------
// Versión ITERATIVA: el mismo recorrido con una pila explícita. Cada elemento
// es una llamada pendiente (nodo y siguiente adyacente por mirar). Al
// desapilar un nodo termina su llamada y se actualiza su padre, igual que
// después de «bppRecursiva(e, w, ...)» en la versión recursiva.
// ---------------------------------------------------------------------------
void bppIterativa(Estado& e, int raiz) {
    struct Llamada { int v; std::size_t siguiente; };
    std::vector<Llamada> pila;
    e.entrar(raiz, SIN_PADRE, -1);
    pila.push_back({raiz, 0});
    while (!pila.empty()) {
        Llamada& actual = pila.back();
        const int v = actual.v;
        const std::vector<Arco>& ady = e.g.adyacentes(v);
        if (actual.siguiente < ady.size()) {
            const Arco& a = ady[actual.siguiente++];
            const int w = a.destino;
            if (e.r.nbpp[w] == 0) {
                e.entrar(w, v, a.tramo);
                pila.push_back({w, 0});  // llamada recursiva bpp(w)
            } else {
                e.retroceso(v, w, a.tramo);
            }
        } else {
            pila.pop_back();             // fin de la llamada de v
            if (e.r.padre[v] != SIN_PADRE) e.terminarHijo(e.r.padre[v], v);
        }
    }
}

}  // namespace

ResultadoArticulaciones puntosDeArticulacion(const Grafo& g, VersionBpp version) {
    const int n = g.numVertices();
    ResultadoArticulaciones r;
    r.nbpp.assign(n, 0);
    r.bajo.assign(n, 0);
    r.padre.assign(n, SIN_PADRE);
    r.tramoPadre.assign(n, -1);
    r.descendientes.assign(n, 0);
    r.esArticulacion.assign(n, 0);
    Estado e{g, r};

    // Como BúsquedaPrimeroEnProfundidad (diapositiva 29): una BPP desde cada
    // nodo aún no visitado; cada una es un árbol del bosque.
    for (int v = 0; v < n; ++v) {
        if (r.nbpp[v] != 0) continue;
        ++r.numArboles;
        if (version == VersionBpp::Recursiva) bppRecursiva(e, v, SIN_PADRE, -1);
        else bppIterativa(e, v);
        // Condición 3: la raíz es punto de articulación si tiene dos o más hijos.
        int hijos = 0;
        for (const Arco& a : g.adyacentes(v))
            if (r.padre[a.destino] == v && r.tramoPadre[a.destino] == a.tramo) ++hijos;
        r.esArticulacion[v] = hijos >= 2;
    }
    return r;
}
