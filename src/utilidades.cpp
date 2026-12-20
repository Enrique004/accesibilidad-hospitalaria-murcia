// =============================================================================
// utilidades.cpp
// =============================================================================
#include "utilidades.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

#include "grafo.hpp"  // separarCSV

double msDesde(Reloj::time_point t0) {
    return std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
}

const std::string& TablaCSV::at(std::size_t fila, const std::string& nombre) const {
    auto it = col.find(nombre);
    if (it == col.end()) throw std::runtime_error("falta la columna " + nombre);
    return filas.at(fila).at(it->second);
}

TablaCSV leerCSV(const std::string& fichero) {
    std::ifstream f(fichero);
    if (!f) throw std::runtime_error("no se puede abrir " + fichero);
    TablaCSV t;
    std::string linea;
    std::getline(f, linea);
    std::vector<std::string> cab = separarCSV(linea);
    for (int i = 0; i < static_cast<int>(cab.size()); ++i) t.col[cab[i]] = i;
    while (std::getline(f, linea))
        if (!linea.empty()) t.filas.push_back(separarCSV(linea));
    return t;
}

double percentil(std::vector<double> v, double p) {
    if (v.empty()) return NAN;
    std::sort(v.begin(), v.end());
    return v[static_cast<std::size_t>(std::round(p * (v.size() - 1)))];
}

std::string ajustar(const std::string& s, std::size_t ancho) {
    std::size_t visibles = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++visibles;
    return s + std::string(ancho > visibles ? ancho - visibles : 0, ' ');
}

int Hospitales::indiceDeVertice(int v) const {
    for (int i = 0; i < numero(); ++i)
        if (vertice[i] == v) return i;
    return -1;
}

Hospitales leerHospitales(const std::string& datos) {
    TablaCSV t = leerCSV(datos + "/hospitales.csv");
    Hospitales h;
    for (std::size_t i = 0; i < t.filas.size(); ++i) {
        h.vertice.push_back(std::stoi(t.at(i, "vertice")));
        h.area.push_back(t.at(i, "area"));
        h.nombre.push_back(t.at(i, "nombre"));
    }
    return h;
}

Accidentes leerAccidentes(const std::string& datos) {
    TablaCSV t = leerCSV(datos + "/accidentes.csv");
    Accidentes a;
    for (std::size_t i = 0; i < t.filas.size(); ++i) {
        const int v = std::stoi(t.at(i, "vertice"));
        if (v < 0) continue;  // no situado en el preprocesado (T3.1)
        a.id.push_back(t.at(i, "id"));
        a.carretera.push_back(t.at(i, "carretera"));
        a.km.push_back(t.at(i, "km"));
        a.vertice.push_back(v);
        a.gravedad.push_back(std::stoi(t.at(i, "gravedad")));
    }
    return a;
}
