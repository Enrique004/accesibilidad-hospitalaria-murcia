// =============================================================================
// cfc.hpp — Componentes fuertemente conexos (Tema 4, apartado 4.3.4.1,
//           diapositivas 72–76; en los apuntes, «algoritmo de R. Tarjan»)
//
//  1. Realizar una BPP de G, numerando los vértices en orden posterior (npost).
//  2. Construir el grafo invertido G'.
//  3. Realizar una BPP en G' empezando en el nodo con mayor npost. Si no se
//     visitan todos los nodos, continuar con el no visitado de mayor npost.
//  4. Cada árbol del bosque resultante del paso 3 es un componente
//     fuertemente conexo de G.
//
// La búsqueda primero en profundidad (bpp, diapositiva 29) tiene dos versiones
// (decisión de T3.2, opción C):
//   - RECURSIVA: el código de los apuntes. Es la referencia y se comprueba en
//     las pruebas con grafos pequeños.
//   - ITERATIVA: la recursión se sustituye por una pila explícita. Visita los
//     nodos en el mismo orden y termina sus llamadas en el mismo orden, así que
//     da los mismos npost y las mismas componentes. Es la que se usa con la red
//     real: allí la recursión llega a 16.540 llamadas anidadas, demasiadas para
//     la pila de 1 MB que tiene un programa en Windows.
// =============================================================================
#pragma once

#include <functional>
#include <vector>

#include "grafo.hpp"

enum class VersionBpp { Recursiva, Iterativa };

// bpp(v) de los apuntes. 'marca' indica los nodos ya visitados. Cuando termina
// la llamada de un nodo (orden posterior) se llama a alTerminar(nodo).
void bpp(const Grafo& g, int v, std::vector<char>& marca,
         const std::function<void(int)>& alTerminar, VersionBpp version);

struct ResultadoCFC {
    std::vector<int> npost;        // orden posterior en G (paso 1), de 0 a n-1
    std::vector<int> componente;   // componente[v] = número de su componente (paso 4)
    int numComponentes = 0;
};

ResultadoCFC componentesFuertementeConexos(const Grafo& g, VersionBpp version);
