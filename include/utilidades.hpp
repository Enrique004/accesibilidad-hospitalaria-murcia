// =============================================================================
// utilidades.hpp — Lectura de los CSV del preprocesado, medición de tiempos y
//                  estadística descriptiva básica (mediana y percentiles).
// No contiene algoritmos de grafos.
// =============================================================================
#pragma once

#include <chrono>
#include <map>
#include <string>
#include <vector>

using Reloj = std::chrono::steady_clock;
double msDesde(Reloj::time_point t0);

// Un CSV del preprocesado como tabla de texto: cabecera -> columna.
struct TablaCSV {
    std::map<std::string, int> col;
    std::vector<std::vector<std::string>> filas;
    const std::string& at(std::size_t fila, const std::string& nombre) const;
};
TablaCSV leerCSV(const std::string& fichero);

// Percentil p (0..1) por el método del rango más cercano: se ordenan los
// valores y se toma el de la posición p·(N-1), redondeada.
double percentil(std::vector<double> v, double p);

// Rellena con espacios hasta 'ancho' caracteres visibles (tildes en UTF-8).
std::string ajustar(const std::string& s, std::size_t ancho);

// Hospitales de hospitales.csv (orígenes de Dijkstra)
struct Hospitales {
    std::vector<int> vertice;
    std::vector<std::string> area, nombre;
    int numero() const { return static_cast<int>(vertice.size()); }
    int indiceDeVertice(int v) const;  // fila del hospital situado en el vértice v (-1 si ninguno)
};
Hospitales leerHospitales(const std::string& datos);

// Accidentes interurbanos situados (vertice >= 0) de accidentes.csv
struct Accidentes {
    std::vector<std::string> id, carretera, km;
    std::vector<int> vertice, gravedad;  // gravedad: 1 fallecidos, 2 hospitalizados, 3 solo leves
    int numero() const { return static_cast<int>(vertice.size()); }
};
Accidentes leerAccidentes(const std::string& datos);
