// =============================================================================
// grafo.hpp — Representación del grafo con listas de adyacencia
//             (Tema 4, apartado 4.2.2, diapositivas 23–25)
//
// Proyecto AED1, Tema 4: Accesibilidad a hospitales y vulnerabilidad de la red
// viaria en los puntos de siniestralidad de la Región de Murcia.
//
// Modelo (memoria, apartado 1.2):
//   vértice = cruce o extremo de vía;  arco = sentido de circulación de un tramo;
//   peso    = tiempo de recorrido en segundos.
//
// Los vértices se numeran desde 0 (en los apuntes, desde 1), porque los arrays
// de C++ empiezan en 0.
// =============================================================================
#pragma once

#include <string>
#include <vector>

// Un arco de la lista de adyacencia de un vértice.
struct Arco {
    int destino;    // vértice al que llega el arco
    double tiempo;  // peso: segundos de recorrido
    int tramo;      // tramo físico al que pertenece (los dos sentidos comparten tramo)
};

class Grafo {
public:
    explicit Grafo(int n = 0) : ady_(n) {}

    int numVertices() const { return static_cast<int>(ady_.size()); }
    int numArcos() const { return numArcos_; }

    void insertarArco(int origen, int destino, double tiempo, int tramo) {
        ady_[origen].push_back(Arco{destino, tiempo, tramo});
        ++numArcos_;
    }

    // Lista de adyacencia del vértice v: los arcos <v, w>.
    const std::vector<Arco>& adyacentes(int v) const { return ady_[v]; }

    // Grafo invertido G' (diapositiva 74): para todo arco <v, w> de G,
    // G' tiene el arco <w, v>, con el mismo peso.
    Grafo invertido() const;

    // Grafo NO dirigido de los tramos (memoria, T1.2): una arista por tramo
    // físico, guardada en las listas de sus dos extremos con el mismo
    // identificador de tramo. Un corte físico de la vía no depende del sentido
    // de circulación. Se usa para los puntos de articulación y los puentes.
    Grafo noDirigidoPorTramos() const;

    // Subgrafo (apartado 4.1) sin los tramos marcados en 'cortado': se quitan
    // los arcos de esos tramos en los dos sentidos. Sirve para simular el
    // corte de una vía (experimento E3).
    Grafo sinTramos(const std::vector<char>& cortado) const;

    // Subgrafo inducido por 'vertices': esos vértices, renumerados 0..k-1 en
    // el orden dado, y los arcos que unen dos de ellos (experimento E5).
    Grafo inducido(const std::vector<int>& vertices) const;

private:
    std::vector<std::vector<Arco>> ady_;
    int numArcos_ = 0;
};

// Separa una línea de los CSV del proyecto (sin comillas: lo garantiza el preprocesado).
std::vector<std::string> separarCSV(const std::string& linea);

// Lee data/processed/nodos.csv (solo para saber n) y data/processed/arcos.csv.
// factorSupuesta multiplica la velocidad de los arcos cuya velocidad es
// supuesta (columna velocidad_supuesta = 1: la vía no tiene 'maxspeed' en OSM),
// así que su tiempo se divide por ese factor (experimento E6). Con 1, los
// pesos son los de arcos.csv.
Grafo leerGrafo(const std::string& carpeta, double factorSupuesta = 1.0);

// Matriz de costes C (apartado 4.2.1, diapositivas 20–22): C[i*n + j] es el
// coste del arco <i, j> (el menor si hay varios) e INFINITO si no hay arco.
// Ocupa n² reales: solo es viable para grafos pequeños.
std::vector<double> matrizDeCostes(const Grafo& g);
