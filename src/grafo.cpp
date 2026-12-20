// =============================================================================
// grafo.cpp — Construcción del grafo y lectura de los ficheros del preprocesado
// =============================================================================
#include "grafo.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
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

Grafo Grafo::sinTramos(const std::vector<char>& cortado) const {
    Grafo g(numVertices());
    for (int v = 0; v < numVertices(); ++v)
        for (const Arco& a : ady_[v])
            if (a.tramo < 0 || a.tramo >= static_cast<int>(cortado.size()) || !cortado[a.tramo])
                g.insertarArco(v, a.destino, a.tiempo, a.tramo);
    return g;
}

Grafo Grafo::inducido(const std::vector<int>& vertices) const {
    std::vector<int> nuevo(numVertices(), -1);
    for (int i = 0; i < static_cast<int>(vertices.size()); ++i) nuevo[vertices[i]] = i;
    Grafo g(static_cast<int>(vertices.size()));
    for (int i = 0; i < static_cast<int>(vertices.size()); ++i)
        for (const Arco& a : ady_[vertices[i]])
            if (nuevo[a.destino] >= 0) g.insertarArco(i, nuevo[a.destino], a.tiempo, a.tramo);
    return g;
}

std::vector<double> matrizDeCostes(const Grafo& g) {
    const std::size_t n = static_cast<std::size_t>(g.numVertices());
    std::vector<double> C(n * n, std::numeric_limits<double>::infinity());
    for (std::size_t i = 0; i < n; ++i)
        for (const Arco& a : g.adyacentes(static_cast<int>(i)))
            C[i * n + a.destino] = std::min(C[i * n + a.destino], a.tiempo);
    return C;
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

Grafo leerGrafo(const std::string& carpeta, double factorSupuesta) {
    // Número de vértices = número de filas de nodos.csv (ids 0, 1, ..., n-1)
    std::ifstream fn(carpeta + "/nodos.csv");
    if (!fn) throw std::runtime_error("no se puede abrir " + carpeta + "/nodos.csv");
    std::string linea;
    std::getline(fn, linea);  // cabecera
    int n = 0;
    while (std::getline(fn, linea))
        if (!linea.empty()) ++n;

    // arcos.csv: origen,destino,longitud_m,velocidad_kmh,tiempo_s,clase,tramo,ref[,velocidad_supuesta]
    std::ifstream fa(carpeta + "/arcos.csv");
    if (!fa) throw std::runtime_error("no se puede abrir " + carpeta + "/arcos.csv");
    std::getline(fa, linea);
    int colSupuesta = -1;
    {
        std::vector<std::string> cab = separarCSV(linea);
        for (int i = 0; i < static_cast<int>(cab.size()); ++i)
            if (cab[i] == "velocidad_supuesta") colSupuesta = i;
    }
    if (factorSupuesta <= 0) throw std::runtime_error("el factor de velocidad debe ser positivo");
    if (factorSupuesta != 1.0 && colSupuesta < 0)
        throw std::runtime_error(carpeta + "/arcos.csv no tiene la columna velocidad_supuesta");
    Grafo g(n);
    while (std::getline(fa, linea)) {
        if (linea.empty()) continue;
        std::vector<std::string> c = separarCSV(linea);
        int u = std::stoi(c.at(0)), v = std::stoi(c.at(1));
        double tiempo = std::stod(c.at(4));
        int tramo = std::stoi(c.at(6));
        if (colSupuesta >= 0 && factorSupuesta != 1.0 && c.at(colSupuesta) == "1")
            tiempo /= factorSupuesta;  // velocidad × factor  =>  tiempo / factor
        if (u < 0 || u >= n || v < 0 || v >= n)
            throw std::runtime_error("arcos.csv tiene un vértice fuera de rango: " + linea);
        if (tiempo <= 0)  // Dijkstra exige pesos positivos (diapositiva 53)
            throw std::runtime_error("arcos.csv tiene un peso no positivo: " + linea);
        g.insertarArco(u, v, tiempo, tramo);
    }
    return g;
}
