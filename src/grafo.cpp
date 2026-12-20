// =============================================================================
// grafo.cpp — Construcción del grafo y lectura de los ficheros del preprocesado
// =============================================================================
#include "grafo.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

Grafo Grafo::invertido() const {
    Grafo g(numVertices());
    for (int v = 0; v < numVertices(); ++v)
        for (const Arco& a : ady_[v])
            g.insertarArco(a.destino, v, a.tiempo, a.tramo);
    return g;
}

Grafo Grafo::noDirigidoPorTramos() const {
    Grafo g(numVertices());
    std::vector<char> visto;  // tramos ya insertados (los de doble sentido tienen dos arcos)
    for (int v = 0; v < numVertices(); ++v)
        for (const Arco& a : ady_[v]) {
            if (a.tramo >= static_cast<int>(visto.size())) visto.resize(a.tramo + 1, 0);
            if (visto[a.tramo]) continue;
            visto[a.tramo] = 1;
            g.insertarArco(v, a.destino, a.tiempo, a.tramo);
            g.insertarArco(a.destino, v, a.tiempo, a.tramo);
        }
    return g;
}

// Separa una línea de un CSV sin comillas.
std::vector<std::string> separarCSV(const std::string& linea) {
    std::vector<std::string> c;
    std::string actual;
    for (char ch : linea) {
        if (ch == ',') { c.push_back(actual); actual.clear(); }
        else if (ch != '\r') actual += ch;
    }
    c.push_back(actual);
    return c;
}

Grafo leerGrafo(const std::string& carpeta) {
    // Número de vértices = número de filas de nodos.csv (ids 0, 1, ..., n-1)
    std::ifstream fn(carpeta + "/nodos.csv");
    if (!fn) throw std::runtime_error("no se puede abrir " + carpeta + "/nodos.csv");
    std::string linea;
    std::getline(fn, linea);  // cabecera
    int n = 0;
    while (std::getline(fn, linea))
        if (!linea.empty()) ++n;

    // arcos.csv: origen,destino,longitud_m,velocidad_kmh,tiempo_s,clase,tramo,ref
    std::ifstream fa(carpeta + "/arcos.csv");
    if (!fa) throw std::runtime_error("no se puede abrir " + carpeta + "/arcos.csv");
    std::getline(fa, linea);
    Grafo g(n);
    while (std::getline(fa, linea)) {
        if (linea.empty()) continue;
        std::vector<std::string> c = separarCSV(linea);
        int u = std::stoi(c.at(0)), v = std::stoi(c.at(1));
        double tiempo = std::stod(c.at(4));
        int tramo = std::stoi(c.at(6));
        if (u < 0 || u >= n || v < 0 || v >= n)
            throw std::runtime_error("arcos.csv tiene un vértice fuera de rango: " + linea);
        if (tiempo <= 0)  // Dijkstra exige pesos positivos (diapositiva 53)
            throw std::runtime_error("arcos.csv tiene un peso no positivo: " + linea);
        g.insertarArco(u, v, tiempo, tramo);
    }
    return g;
}
