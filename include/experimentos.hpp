// =============================================================================
// experimentos.hpp — Órdenes de aedgrafos para los experimentos de T4.
//
// No añaden algoritmos: repiten los de los apuntes sobre grafos modificados.
//
//   cortes        E3 (P4): Dijkstra sobre el subgrafo sin un tramo, para los
//                 tramos que usan más rutas de accidentes al hospital (un
//                 tramo por grupo de tramos con los mismos accidentes).
//   cierres       E4 (P4, H4): Dijkstra multiorigen sin uno de los hospitales.
//   sensibilidad  E6: Dijkstra con las velocidades supuestas (vías sin
//                 'maxspeed' en OSM) multiplicadas por un factor.
//   escalabilidad E5 (P5, H5): subgrafos crecientes formados por los primeros
//                 k nodos de una BPA; en cada uno se miden Dijkstra O(n²) con
//                 listas y con matriz, Dijkstra O(a·log n), los componentes
//                 fuertemente conexos y los puntos de articulación, y la
//                 memoria de la matriz frente a las listas.
// =============================================================================
#pragma once

#include <string>
#include <vector>

int comandoCortes(const std::string& datos, const std::string& salida, int candidatos);
int comandoCierres(const std::string& datos, const std::string& salida);
int comandoSensibilidad(const std::string& datos, const std::string& salida, const std::vector<double>& factores);
int comandoEscalabilidad(const std::string& datos, const std::string& salida, const std::vector<int>& tamanos,
                         int maxMatriz, int repeticiones);
