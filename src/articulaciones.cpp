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

DependenciaAccidentes accidentesSinHospital(const ResultadoArticulaciones& r, const std::vector<int>& accidentes,
                                            const std::vector<int>& graves, const std::vector<int>& hospitales) {
    const int n = static_cast<int>(r.nbpp.size());
    // Nodos en orden de nbpp: el padre siempre va antes que sus hijos
    std::vector<int> porNbpp(n);
    for (int v = 0; v < n; ++v) porNbpp[r.nbpp[v] - 1] = v;

    // Sumas de cada subárbol (se acumulan de los hijos hacia el padre)
    std::vector<long long> sa(accidentes.begin(), accidentes.end()), sg(graves.begin(), graves.end()),
        sh(hospitales.begin(), hospitales.end());
    for (int k = n - 1; k >= 0; --k) {
        const int v = porNbpp[k], p = r.padre[v];
        if (p != SIN_PADRE) { sa[p] += sa[v]; sg[p] += sg[v]; sh[p] += sh[v]; }
    }
    std::vector<int> raiz(n);
    for (int v : porNbpp) raiz[v] = r.padre[v] == SIN_PADRE ? v : raiz[r.padre[v]];

    DependenciaAccidentes d;
    d.perdidosPuente.assign(r.puentes.size(), 0);
    d.gravesPuente.assign(r.puentes.size(), 0);
    d.perdidosArticulacion.assign(n, 0);
    d.gravesArticulacion.assign(n, 0);
    std::vector<int> marcaRango(n + 2, 0);  // suma por diferencias sobre los números nbpp
    auto marcar = [&](int desde, int hasta) {  // nbpp de 'desde' a 'hasta', ambos incluidos
        if (desde <= hasta) { ++marcaRango[desde]; --marcaRango[hasta + 1]; }
    };

    // Puentes
    for (std::size_t i = 0; i < r.puentes.size(); ++i) {
        const int w = r.puentes[i].w, z = raiz[w];
        const long long aA = sa[w], gA = sg[w], hA = sh[w];                     // subárbol de w
        const long long aB = sa[z] - aA, gB = sg[z] - gA, hB = sh[z] - hA;      // resto
        if (hA == 0) { d.perdidosPuente[i] += aA; d.gravesPuente[i] += gA; marcar(r.nbpp[w], r.nbpp[w] + r.descendientes[w] - 1); }
        if (hB == 0) {
            d.perdidosPuente[i] += aB; d.gravesPuente[i] += gB;
            marcar(r.nbpp[z], r.nbpp[w] - 1);
            marcar(r.nbpp[w] + r.descendientes[w], r.nbpp[z] + r.descendientes[z] - 1);
        }
    }
    d.dependeDeUnPuente.assign(n, 0);
    int acumulado = 0;
    for (int k = 1; k <= n; ++k) {
        acumulado += marcaRango[k];
        d.dependeDeUnPuente[porNbpp[k - 1]] = acumulado > 0;
    }

    // Puntos de articulación
    std::vector<long long> pa(n, 0), pg(n, 0), ph(n, 0);  // suma de las partes separadas de cada v
    for (int w = 0; w < n; ++w) {
        const int v = r.padre[w];
        if (v == SIN_PADRE || !r.esArticulacion[v]) continue;
        if (r.padre[v] != SIN_PADRE && r.bajo[w] < r.nbpp[v]) continue;  // w no se separa de v
        pa[v] += sa[w]; pg[v] += sg[w]; ph[v] += sh[w];
        if (sh[w] == 0) { d.perdidosArticulacion[v] += sa[w]; d.gravesArticulacion[v] += sg[w]; }
    }
    for (int v = 0; v < n; ++v) {
        if (!r.esArticulacion[v] || r.padre[v] == SIN_PADRE) continue;  // la raíz no tiene «resto»
        const int z = raiz[v];
        const long long aR = sa[z] - accidentes[v] - pa[v], gR = sg[z] - graves[v] - pg[v],
                        hR = sh[z] - hospitales[v] - ph[v];
        if (hR == 0) { d.perdidosArticulacion[v] += aR; d.gravesArticulacion[v] += gR; }
    }
    return d;
}
