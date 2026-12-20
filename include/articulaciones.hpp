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
