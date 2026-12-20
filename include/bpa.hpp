// =============================================================================
// bpa.hpp — Búsqueda primero en anchura (Tema 4, apartado 4.3.1.2,
//           diapositivas 33–36)
//
//   operación bpa (v: Nodo)
//       var C: Cola[Nodo]
//       marca[v]:= visitado
//       InsertaCola (v, C)
//       mientras NOT EsVacíaCola (C) hacer
//           x:= FrenteCola (C);  SuprimirCola (C)
//           para cada nodo y adyacente a x hacer
//               si marca[y] == noVisitado entonces
//                   marca[y]:= visitado;  InsertaCola (y, C)
//
// Uso en el proyecto (memoria, T2.2): comprobación independiente de los
// puentes. Al cortar un puente (v, w), la BPA desde w sin ese tramo debe
// alcanzar exactamente los descendientes de w en el árbol de la BPP y no v.
// =============================================================================
#pragma once

#include <vector>

#include "grafo.hpp"

// bpa(v) de los apuntes, sin pasar por el tramo 'tramoCortado' (-1: ninguno).
// Marca en 'marca' los nodos visitados y devuelve cuántos ha visitado. Si se
// da 'orden', guarda en él los nodos en el orden en que se visitan (E5).
int bpa(const Grafo& g, int v, std::vector<char>& marca, int tramoCortado = -1,
        std::vector<int>* orden = nullptr);
