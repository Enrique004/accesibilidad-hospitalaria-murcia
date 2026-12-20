// =============================================================================
// main.cpp — Programa principal
//
//   aedgrafos cfc [--datos DIR] [--recursiva]
//       Componentes fuertemente conexos de la red (T3.1). Escribe
//       DIR/nodos_cfc.csv (nodo,componente,en_principal) y DIR/cfc_resumen.csv.
//       --recursiva usa la bpp recursiva de los apuntes (solo para comparar:
//       con la red completa puede desbordar la pila en Windows).
//
//   aedgrafos dijkstra [--datos DIR] [--salida DIR] [--version n2|monticulo|ambas]
//       Tiempo mínimo desde cada vértice hasta el hospital más cercano (T3.2):
//       Dijkstra sobre el grafo invertido con los 10 hospitales como origen.
//       Escribe en la carpeta de salida (por defecto, resultados/):
//         dijkstra_vertices.csv    vertice,tiempo_s,P,hospital
//         accidentes_tiempos.csv   un accidente interurbano situado por fila
//         dijkstra_resumen.csv     tiempos de ejecución y comprobaciones
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "cfc.hpp"
#include "dijkstra.hpp"
#include "grafo.hpp"

namespace {

using Reloj = std::chrono::steady_clock;

double msDesde(Reloj::time_point t0) {
    return std::chrono::duration<double, std::milli>(Reloj::now() - t0).count();
}

// Lee un CSV del preprocesado como tabla de texto: cabecera -> columna.
struct TablaCSV {
    std::map<std::string, int> col;
    std::vector<std::vector<std::string>> filas;
    const std::string& at(std::size_t fila, const std::string& nombre) const {
        auto it = col.find(nombre);
        if (it == col.end()) throw std::runtime_error("falta la columna " + nombre);
        return filas.at(fila).at(it->second);
    }
};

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

// Rellena con espacios hasta 'ancho' caracteres visibles (las tildes ocupan 2 bytes en UTF-8).
std::string ajustar(const std::string& s, std::size_t ancho) {
    std::size_t visibles = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++visibles;
    return s + std::string(ancho > visibles ? ancho - visibles : 0, ' ');
}

double percentil(std::vector<double> v, double p) {
    if (v.empty()) return NAN;
    std::sort(v.begin(), v.end());
    return v[static_cast<std::size_t>(std::round(p * (v.size() - 1)))];
}

// -----------------------------------------------------------------------------
int comandoCFC(const std::string& datos, VersionBpp version) {
    Grafo g = leerGrafo(datos);
    std::cout << "Grafo: " << g.numVertices() << " vertices, " << g.numArcos() << " arcos\n";

    auto t0 = Reloj::now();
    ResultadoCFC r = componentesFuertementeConexos(g, version);
    double ms = msDesde(t0);

    // Componente principal = la de más vértices
    std::vector<int> tam(r.numComponentes, 0);
    for (int c : r.componente) ++tam[c];
    const int principal = static_cast<int>(std::max_element(tam.begin(), tam.end()) - tam.begin());

    std::ofstream f(datos + "/nodos_cfc.csv");
    f << "nodo,componente,en_principal\n";
    for (int v = 0; v < g.numVertices(); ++v)
        f << v << ',' << r.componente[v] << ',' << (r.componente[v] == principal ? 1 : 0) << '\n';

    int deUno = static_cast<int>(std::count(tam.begin(), tam.end(), 1));
    std::ofstream res(datos + "/cfc_resumen.csv");
    res << "metrica,valor\n"
        << "version," << (version == VersionBpp::Recursiva ? "recursiva" : "iterativa") << '\n'
        << "vertices," << g.numVertices() << "\narcos," << g.numArcos() << '\n'
        << "componentes," << r.numComponentes << '\n'
        << "vertices_componente_principal," << tam[principal] << '\n'
        << "vertices_fuera_de_la_principal," << g.numVertices() - tam[principal] << '\n'
        << "componentes_de_un_solo_vertice," << deUno << '\n'
        << "tiempo_ms," << ms << '\n';

    std::cout << "Componentes fuertemente conexos: " << r.numComponentes << " (" << ms << " ms)\n"
              << "Componente principal: " << tam[principal] << " vertices ("
              << 100.0 * tam[principal] / g.numVertices() << " %)\n"
              << "Fuera de la principal: " << g.numVertices() - tam[principal] << " vertices; "
              << deUno << " componentes de un solo vertice\n";
    return 0;
}

// -----------------------------------------------------------------------------
int comandoDijkstra(const std::string& datos, const std::string& salida, const std::string& version) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== T3.2  Dijkstra: tiempo minimo hasta el hospital mas cercano ===\n";

    auto t0 = Reloj::now();
    Grafo g = leerGrafo(datos);
    Grafo gi = g.invertido();  // diapositiva 74
    std::cout << "Grafo: n = " << g.numVertices() << " vertices, a = " << g.numArcos()
              << " arcos  (a/n^2 = " << std::scientific << std::setprecision(2)
              << static_cast<double>(g.numArcos()) / (static_cast<double>(g.numVertices()) * g.numVertices())
              << std::fixed << std::setprecision(1) << ")  leido en " << msDesde(t0) << " ms\n";

    // Orígenes: los hospitales
    TablaCSV hosp = leerCSV(datos + "/hospitales.csv");
    std::vector<int> origenes;
    std::map<int, int> filaHospital;  // vértice -> fila de hospitales.csv
    for (std::size_t i = 0; i < hosp.filas.size(); ++i) {
        int v = std::stoi(hosp.at(i, "vertice"));
        origenes.push_back(v);
        filaHospital[v] = static_cast<int>(i);
    }
    std::cout << "Origenes (grafo invertido): " << origenes.size() << " hospitales\n\n";

    // Ejecución de las versiones pedidas
    ResultadoDijkstra rN2, rMon;
    double msN2 = NAN, msMon = NAN;
    if (version == "n2" || version == "ambas") {
        std::cout << "Version O(n^2)     (diap. 58-59) ... " << std::flush;
        auto t = Reloj::now();
        rN2 = dijkstraN2(gi, origenes);
        msN2 = msDesde(t);
        std::cout << std::setw(10) << msN2 << " ms\n";
    }
    if (version == "monticulo" || version == "ambas") {
        std::cout << "Version O(a log n) (diap. 61)    ... " << std::flush;
        auto t = Reloj::now();
        rMon = dijkstraMonticulo(gi, origenes);
        msMon = msDesde(t);
        std::cout << std::setw(10) << msMon << " ms\n";
    }
    const ResultadoDijkstra& r = rMon.D.empty() ? rN2 : rMon;

    // Comprobación: las dos versiones dan los mismos costes mínimos
    double difMax = 0.0;
    bool iguales = true;
    if (!rN2.D.empty() && !rMon.D.empty()) {
        for (int v = 0; v < g.numVertices(); ++v) {
            if (std::isinf(rN2.D[v]) != std::isinf(rMon.D[v])) { iguales = false; continue; }
            if (!std::isinf(rN2.D[v])) difMax = std::max(difMax, std::fabs(rN2.D[v] - rMon.D[v]));
        }
        iguales = iguales && difMax < 1e-6;
        std::cout << "Comprobacion: mismos D en las dos versiones: " << (iguales ? "SI" : "NO")
                  << " (diferencia maxima " << std::scientific << difMax << std::fixed << " s);  "
                  << "la version con monticulo es " << msN2 / msMon << " veces mas rapida\n";
    }

    // Hospital de destino de cada vértice: origen del camino en G' (diapositiva 57)
    std::vector<int> origen = origenDelCamino(r);
    int sinCamino = static_cast<int>(std::count(origen.begin(), origen.end(), SIN_NODO));

    std::filesystem::create_directories(salida);
    {
        std::ofstream f(salida + "/dijkstra_vertices.csv");
        f << "vertice,tiempo_s,P,hospital\n" << std::fixed << std::setprecision(3);
        for (int v = 0; v < g.numVertices(); ++v) {
            f << v << ',';
            if (std::isinf(r.D[v])) f << "inf"; else f << r.D[v];
            f << ',' << r.P[v] << ',' << (origen[v] == SIN_NODO ? -1 : filaHospital[origen[v]]) << '\n';
        }
    }

    // Accidentes interurbanos situados
    TablaCSV acc = leerCSV(datos + "/accidentes.csv");
    std::ofstream fa(salida + "/accidentes_tiempos.csv");
    fa << "id,gravedad,carretera,km,vertice,tiempo_min,area_hospital,hospital\n" << std::fixed;
    std::map<int, std::vector<double>> porGravedad;
    std::vector<int> accidentesPorHospital(hosp.filas.size(), 0);
    int situados = 0, sinRuta = 0;
    for (std::size_t i = 0; i < acc.filas.size(); ++i) {
        int v = std::stoi(acc.at(i, "vertice"));
        if (v < 0) continue;  // no situado en el preprocesado (T3.1)
        ++situados;
        if (std::isinf(r.D[v])) { ++sinRuta; continue; }
        int h = filaHospital[origen[v]];
        int grav = std::stoi(acc.at(i, "gravedad"));
        double min = r.D[v] / 60.0;
        porGravedad[grav].push_back(min);
        porGravedad[0].push_back(min);  // 0 = todos
        ++accidentesPorHospital[h];
        fa << acc.at(i, "id") << ',' << grav << ',' << acc.at(i, "carretera") << ',' << acc.at(i, "km") << ','
           << v << ',' << std::setprecision(2) << min << std::setprecision(1) << ',' << hosp.at(h, "area") << ','
           << hosp.at(h, "nombre") << '\n';
    }

    std::cout << "\nVertices desde los que no se llega a ningun hospital: " << sinCamino
              << " (todos fuera de la componente principal)\n";
    std::cout << "Accidentes interurbanos situados: " << situados << "  (sin ruta: " << sinRuta << ")\n\n";
    std::cout << "Tiempo hasta el hospital mas cercano (minutos)\n";
    std::cout << "  Gravedad              Accidentes   Mediana       P90    Maximo\n";
    const char* nombreGrav[] = {"Todos", "Con fallecidos", "Con hospitalizados", "Solo leves"};
    for (int k : {1, 2, 3, 0}) {
        const std::vector<double>& t = porGravedad[k];
        std::cout << "  " << std::left << std::setw(20) << nombreGrav[k] << std::right << std::setw(12)
                  << t.size() << std::setw(10) << percentil(t, 0.5) << std::setw(10) << percentil(t, 0.9)
                  << std::setw(10) << percentil(t, 1.0) << '\n';
    }
    std::cout << "\nAccidentes por hospital de destino\n";
    for (std::size_t h = 0; h < hosp.filas.size(); ++h)
        std::cout << "  Area " << hosp.at(h, "area") << "  " << ajustar(hosp.at(h, "nombre"), 38) << std::setw(5) << accidentesPorHospital[h] << '\n';

    std::ofstream fr(salida + "/dijkstra_resumen.csv");
    fr << "metrica,valor\n"
       << "vertices," << g.numVertices() << "\narcos," << g.numArcos() << '\n'
       << "hospitales," << origenes.size() << '\n'
       << "tiempo_ms_n2," << msN2 << "\ntiempo_ms_monticulo," << msMon << '\n'
       << "versiones_iguales," << (rN2.D.empty() || rMon.D.empty() ? "no_comparado" : (iguales ? "si" : "no")) << '\n'
       << "vertices_sin_camino," << sinCamino << '\n'
       << "accidentes_situados," << situados << '\n';
    std::cout << "\nResultados en " << salida << "/\n";
    return iguales ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
    std::string comando = argc > 1 ? argv[1] : "";
    std::string datos = "data/processed", salida = "resultados", version = "ambas";
    VersionBpp bpp = VersionBpp::Iterativa;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--datos" && i + 1 < argc) datos = argv[++i];
        else if (a == "--salida" && i + 1 < argc) salida = argv[++i];
        else if (a == "--version" && i + 1 < argc) version = argv[++i];
        else if (a == "--recursiva") bpp = VersionBpp::Recursiva;
    }
    try {
        if (comando == "cfc") return comandoCFC(datos, bpp);
        if (comando == "dijkstra" && (version == "n2" || version == "monticulo" || version == "ambas"))
            return comandoDijkstra(datos, salida, version);
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    std::cerr << "Uso: aedgrafos cfc [--datos DIR] [--recursiva]\n"
                 "     aedgrafos dijkstra [--datos DIR] [--salida DIR] [--version n2|monticulo|ambas]\n";
    return 1;
}
