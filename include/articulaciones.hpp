// =============================================================================
// articulaciones.hpp — Puntos de articulación y puentes de un grafo no dirigido
//                      (Tema 4, apartado 4.3.5.1, diapositivas 84–89)
//
// Algoritmo de la diapositiva 87:
//  1. Realizar una BPP, numerando los nodos en el orden de recorrido en
//     profundidad: nbpp[1..N].
//  2. Al terminar la llamada recursiva de un nodo v, calcular
//        bajo[v]:= mínimo { nbpp[v],
//                           nbpp[z] | siendo (v, z) un arco de retroceso,
//                           bajo[y] | siendo y hijo de v en el árbol }
//  3. La raíz es un punto de articulación si y sólo si tiene dos o más hijos.
//  4. Un nodo v es un punto de articulación si y sólo si tiene algún hijo w en
//     el árbol tal que bajo[w] >= nbpp[v].
//
// Puentes (memoria, T2.2): con el mismo recorrido, la arista del árbol (v, w),
// con w hijo de v, es un puente si bajo[w] > nbpp[v]: ni w ni sus
// descendientes pueden volver a v ni a sus antecesores sin pasar por (v, w).
//
// Aristas paralelas (decisión de T3.2): dos vértices pueden estar unidos por
// dos tramos distintos. Un arco de retroceso es cualquier arista a un nodo ya
// visitado SALVO el mismo tramo por el que se llegó al nodo desde su padre; un
// segundo tramo hacia el padre sí es un arco de retroceso, y por eso esa
// arista no es un puente.
//
// Dos versiones de la BPP, con el mismo resultado (decisión de T3.2, opción C):
// la recursiva de los apuntes y una iterativa con pila explícita para la red
// real (la recursión puede desbordar la pila en Windows).
// =============================================================================
#pragma once

#include <vector>

#include "cfc.hpp"  // VersionBpp
#include "grafo.hpp"

struct Puente {
    int v;      // padre en el árbol de la BPP
    int w;      // hijo: al cortar el puente, w y sus descendientes quedan separados
    int tramo;  // tramo físico de la arista
};

struct ResultadoArticulaciones {
    std::vector<int> nbpp;        // orden de visita en profundidad, de 1 a N (0 = no visitado)
    std::vector<int> bajo;        // camino alternativo (paso 2)
    std::vector<int> padre;       // padre en el árbol (SIN_PADRE en las raíces)
    std::vector<int> tramoPadre;  // tramo por el que se llegó desde el padre
    std::vector<int> descendientes;  // nodos del subárbol de v, incluido v (para verificar con BPA)
    std::vector<char> esArticulacion;
    std::vector<Puente> puentes;
    int numArboles = 0;           // árboles del bosque = componentes conexas
};

constexpr int SIN_PADRE = -1;

// El grafo debe ser no dirigido: cada arista en las listas de sus dos extremos
// con el mismo identificador de tramo (Grafo::noDirigidoPorTramos).
ResultadoArticulaciones puntosDeArticulacion(const Grafo& g, VersionBpp version);

// -----------------------------------------------------------------------------
// Experimento E2 (P3, H3): accidentes que se quedan sin ningún hospital
// alcanzable cuando se corta un puente o un punto de articulación.
//
// Se usa el árbol de la BPP ya calculado:
//  - Al cortar el puente (v, w), la componente se parte en dos: el subárbol de
//    w y el resto. Los accidentes de una parte sin hospital quedan aislados.
//  - Al eliminar el punto de articulación v, se separan los subárboles de los
//    hijos w con bajo[w] >= nbpp[v] (todos los hijos si v es la raíz) y queda
//    el resto de la componente. El hospital o los accidentes situados en el
//    propio v no cuentan: ese cruce es el que falla.
//  - Los descendientes de un nodo w tienen números nbpp consecutivos:
//    de nbpp[w] a nbpp[w] + descendientes[w] - 1 (orden de la BPP). Así se
//    suman los accidentes y hospitales de cada subárbol sin recorrerlo.
// Es un análisis del grafo no dirigido: supone que, mientras haya conexión
// física, se puede llegar al hospital.
// -----------------------------------------------------------------------------
struct DependenciaAccidentes {
    std::vector<int> perdidosPuente, gravesPuente;              // por puente (mismo orden que r.puentes)
    std::vector<int> perdidosArticulacion, gravesArticulacion;  // por vértice (0 si no es articulación)
    std::vector<char> dependeDeUnPuente;  // por vértice: queda sin hospital al cortar algún puente
};

// accidentes[v], graves[v] y hospitales[v]: cuántos hay en el vértice v.
DependenciaAccidentes accidentesSinHospital(const ResultadoArticulaciones& r, const std::vector<int>& accidentes,
                                            const std::vector<int>& graves, const std::vector<int>& hospitales);
