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
//
//   aedgrafos articulaciones [--datos DIR] [--salida DIR] [--recursiva]
//       Puntos de articulación y puentes del grafo no dirigido de los tramos
//       (diapositivas 84–89), y verificación de cada puente con una BPA
//       (diapositivas 33–36). Escribe en la carpeta de salida:
//         puntos_articulacion.csv  vertice,accidentes_sin_hospital,graves_sin_hospital
//         puentes.csv              v,w,tramo,vertices_lado_hijo,vertices_lado_menor,verificado_bpa,
//                                  accidentes_sin_hospital,graves_sin_hospital
//         bpp_no_dirigido.csv      vertice,nbpp,bajo,padre,tramo_padre,descendientes,articulacion
//         articulaciones_resumen.csv
//
//   aedgrafos floyd --red F1|F2 [--datos DIR] [--salida DIR]
//       Caminos mínimos entre todos los pares de la red reducida (diapositivas
//       62–68) y comparación con n ejecuciones de Dijkstra (diapositiva 62).
//       Por defecto lee data/processed/red_<RED>/reducida y escribe en
//       resultados/floyd_<RED>:
//         tiempos_municipios.csv   matriz de tiempos (minutos) entre los 45 centros municipales
//         floyd_resumen.csv        tiempos de ejecución, memoria y comprobaciones
//
//   Experimentos de T4 (experimentos.hpp); escriben en resultados/experimentos:
//   aedgrafos cortes [--top N]                E3: corte de los N grupos de tramos más usados (50)
//   aedgrafos cierres                         E4: cierre de cada hospital
//   aedgrafos sensibilidad [--factores 0.8,1.2]   E6: velocidades supuestas × factor
//   aedgrafos escalabilidad [--tamanos 1000,2000,...] [--max-matriz N] [--repeticiones R]
//                                             E5: tiempo y memoria frente al tamaño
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

#include "articulaciones.hpp"
#include "bpa.hpp"
#include "cfc.hpp"
#include "dijkstra.hpp"
#include "experimentos.hpp"
#include "floyd.hpp"
#include "grafo.hpp"
#include "utilidades.hpp"

namespace {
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

// -----------------------------------------------------------------------------
int comandoArticulaciones(const std::string& datos, const std::string& salida, VersionBpp version) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== Puntos de articulacion y puentes (grafo no dirigido de los tramos) ===\n";
    Grafo g = leerGrafo(datos);
    Grafo gnd = g.noDirigidoPorTramos();
    const int n = gnd.numVertices();
    std::cout << "Grafo no dirigido: n = " << n << " vertices, " << gnd.numArcos() / 2 << " aristas (tramos)\n";

    auto t0 = Reloj::now();
    ResultadoArticulaciones r = puntosDeArticulacion(gnd, version);
    const double msArt = msDesde(t0);
    const int numArt = static_cast<int>(std::count(r.esArticulacion.begin(), r.esArticulacion.end(), 1));
    std::cout << "BPP " << (version == VersionBpp::Recursiva ? "recursiva" : "iterativa") << " con nbpp y bajo: "
              << msArt << " ms\n\n"
              << "Componentes conexas (arboles del bosque): " << r.numArboles << '\n'
              << "Puntos de articulacion:                   " << numArt << '\n'
              << "Puentes:                                  " << r.puentes.size() << '\n';

    // Al cortar un puente la componente se parte en dos: el subárbol de w
    // (descendientes[w]) y el resto. Se informa del lado menor. El tamaño de la
    // componente es el número de descendientes de la raíz de su árbol; los
    // nodos se recorren por nbpp creciente, así que el padre va antes que el hijo.
    std::vector<int> porNbpp(n), raiz(n);
    for (int v = 0; v < n; ++v) porNbpp[r.nbpp[v] - 1] = v;
    for (int v : porNbpp) raiz[v] = r.padre[v] == SIN_PADRE ? v : raiz[r.padre[v]];
    auto ladoMenor = [&](const Puente& p) {
        return std::min(r.descendientes[p.w], r.descendientes[raiz[p.w]] - r.descendientes[p.w]);
    };
    int haciaCallejon = 0, maxSeparados = 0;
    for (const Puente& p : r.puentes) {
        if (ladoMenor(p) == 1) ++haciaCallejon;
        maxSeparados = std::max(maxSeparados, ladoMenor(p));
    }
    std::cout << "  separan un unico vertice (callejon sin salida): " << haciaCallejon << '\n'
              << "  mayor lado separado por un puente (vertices):     " << maxSeparados << "\n\n";

    // Verificación con BPA de TODOS los puentes: sin el tramo del puente, la BPA
    // desde w alcanza exactamente los descendientes de w y no llega a v.
    std::cout << "Verificacion con BPA de los " << r.puentes.size() << " puentes ... " << std::flush;
    t0 = Reloj::now();
    std::vector<char> marca(n);
    std::vector<char> verificado(r.puentes.size(), 0);
    int correctos = 0;
    for (std::size_t i = 0; i < r.puentes.size(); ++i) {
        const Puente& p = r.puentes[i];
        std::fill(marca.begin(), marca.end(), 0);  // BorraMarcas
        const int alcanzados = bpa(gnd, p.w, marca, p.tramo);
        verificado[i] = alcanzados == r.descendientes[p.w] && !marca[p.v];
        correctos += verificado[i];
    }
    // Contraprueba: aristas del árbol que NO son puentes. Al cortarlas, la BPA
    // desde el hijo debe seguir llegando al padre (se prueba una de cada 20).
    std::vector<char> esPuente(n, 0);
    for (const Puente& p : r.puentes) esPuente[p.w] = 1;
    int noPuentesProbados = 0, noPuentesCorrectos = 0, k = 0;
    for (int w = 0; w < n; ++w) {
        if (r.padre[w] == SIN_PADRE || esPuente[w] || (k++ % 20) != 0) continue;
        std::fill(marca.begin(), marca.end(), 0);
        bpa(gnd, w, marca, r.tramoPadre[w]);
        ++noPuentesProbados;
        noPuentesCorrectos += marca[r.padre[w]] ? 1 : 0;
    }
    const double msBpa = msDesde(t0);
    const bool todoBien = correctos == static_cast<int>(r.puentes.size()) && noPuentesCorrectos == noPuentesProbados;
    std::cout << msBpa << " ms\n"
              << "  puentes confirmados:                 " << correctos << " de " << r.puentes.size() << '\n'
              << "  aristas que no son puente, siguen conectadas: " << noPuentesCorrectos << " de "
              << noPuentesProbados << " probadas\n"
              << "  resultado: " << (todoBien ? "CORRECTO" : "HAY DISCREPANCIAS") << '\n';

    // Experimento E2: accidentes que se quedan sin hospital al cortar cada
    // puente o cruce (articulaciones.hpp, accidentesSinHospital)
    std::vector<int> acc(n, 0), gra(n, 0), hos(n, 0);
    Hospitales hospitales = leerHospitales(datos);
    Accidentes accidentes = leerAccidentes(datos);
    for (int v : hospitales.vertice) ++hos[v];
    for (int i = 0; i < accidentes.numero(); ++i) {
        ++acc[accidentes.vertice[i]];
        if (accidentes.gravedad[i] <= 2) ++gra[accidentes.vertice[i]];
    }
    DependenciaAccidentes dep = accidentesSinHospital(r, acc, gra, hos);
    int puentesConPerdidas = 0, articConPerdidas = 0, maxPuente = 0, maxArtic = 0;
    for (int x : dep.perdidosPuente) { puentesConPerdidas += x > 0; maxPuente = std::max(maxPuente, x); }
    for (int v = 0; v < n; ++v)
        if (r.esArticulacion[v]) {
            articConPerdidas += dep.perdidosArticulacion[v] > 0;
            maxArtic = std::max(maxArtic, dep.perdidosArticulacion[v]);
        }
    int dependientes = 0, gravesDependientes = 0;
    for (int i = 0; i < accidentes.numero(); ++i)
        if (dep.dependeDeUnPuente[accidentes.vertice[i]]) {
            ++dependientes;
            gravesDependientes += accidentes.gravedad[i] <= 2;
        }
    std::cout << "\nE2: accidentes que se quedan sin hospital (" << accidentes.numero() << " accidentes situados)\n"
              << "  puentes cuyo corte deja accidentes sin hospital:      " << puentesConPerdidas
              << " (maximo " << maxPuente << " accidentes)\n"
              << "  cruces (articulaciones) con el mismo efecto:          " << articConPerdidas
              << " (maximo " << maxArtic << " accidentes)\n"
              << "  accidentes que dependen de al menos un puente:        " << dependientes << " ("
              << gravesDependientes << " con fallecidos u hospitalizados)\n";

    std::filesystem::create_directories(salida);
    {
        std::ofstream f(salida + "/puntos_articulacion.csv");
        f << "vertice,accidentes_sin_hospital,graves_sin_hospital\n";
        for (int v = 0; v < n; ++v)
            if (r.esArticulacion[v])
                f << v << ',' << dep.perdidosArticulacion[v] << ',' << dep.gravesArticulacion[v] << '\n';
    }
    {
        std::ofstream f(salida + "/puentes.csv");
        f << "v,w,tramo,vertices_lado_hijo,vertices_lado_menor,verificado_bpa,accidentes_sin_hospital,graves_sin_hospital\n";
        for (std::size_t i = 0; i < r.puentes.size(); ++i) {
            const Puente& p = r.puentes[i];
            f << p.v << ',' << p.w << ',' << p.tramo << ',' << r.descendientes[p.w] << ',' << ladoMenor(p) << ','
              << static_cast<int>(verificado[i]) << ',' << dep.perdidosPuente[i] << ',' << dep.gravesPuente[i] << '\n';
        }
    }
    {
        std::ofstream f(salida + "/bpp_no_dirigido.csv");
        f << "vertice,nbpp,bajo,padre,tramo_padre,descendientes,articulacion\n";
        for (int v = 0; v < n; ++v)
            f << v << ',' << r.nbpp[v] << ',' << r.bajo[v] << ',' << r.padre[v] << ',' << r.tramoPadre[v] << ','
              << r.descendientes[v] << ',' << static_cast<int>(r.esArticulacion[v]) << '\n';
    }
    {
        std::ofstream f(salida + "/articulaciones_resumen.csv");
        f << "metrica,valor\n"
          << "version," << (version == VersionBpp::Recursiva ? "recursiva" : "iterativa") << '\n'
          << "vertices," << n << "\naristas," << gnd.numArcos() / 2 << '\n'
          << "componentes_conexas," << r.numArboles << '\n'
          << "puntos_articulacion," << numArt << "\npuentes," << r.puentes.size() << '\n'
          << "puentes_hacia_callejon," << haciaCallejon << '\n'
          << "max_vertices_lado_menor," << maxSeparados << '\n'
          << "puentes_verificados_bpa," << correctos << '\n'
          << "no_puentes_probados," << noPuentesProbados << "\nno_puentes_correctos," << noPuentesCorrectos << '\n'
          << "tiempo_ms_articulaciones," << msArt << "\ntiempo_ms_verificacion_bpa," << msBpa << '\n'
          << "accidentes_situados," << accidentes.numero() << '\n'
          << "puentes_con_accidentes_sin_hospital," << puentesConPerdidas << '\n'
          << "max_accidentes_sin_hospital_puente," << maxPuente << '\n'
          << "articulaciones_con_accidentes_sin_hospital," << articConPerdidas << '\n'
          << "max_accidentes_sin_hospital_articulacion," << maxArtic << '\n'
          << "accidentes_dependen_de_un_puente," << dependientes << '\n'
          << "graves_dependen_de_un_puente," << gravesDependientes << '\n';
    }
    std::cout << "\nResultados en " << salida << "/\n";
    return todoBien ? 0 : 3;
}

// -----------------------------------------------------------------------------
int comandoFloyd(const std::string& red, const std::string& datos, const std::string& salida) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== Floyd sobre la red reducida " << red << " (caminos minimos entre todos los pares) ===\n";
    Grafo g = leerGrafo(datos);
    const int n = g.numVertices();
    const double mb = static_cast<double>(n) * n * (sizeof(double) + sizeof(int)) / (1024.0 * 1024.0);
    std::cout << "Grafo: n = " << n << " vertices, a = " << g.numArcos() << " arcos;  matrices D y P: "
              << mb << " MB\n\n";

    // Floyd
    std::cout << "Floyd O(n^3)            (diap. 65)     ... " << std::flush;
    auto t0 = Reloj::now();
    ResultadoFloyd f = floyd(g);
    const double msFloyd = msDesde(t0);
    std::cout << std::setw(10) << msFloyd << " ms\n";

    // n ejecuciones de Dijkstra, una por origen (diapositiva 62), comparando
    // cada fila con la de Floyd
    std::cout << "n x Dijkstra O(a log n) (diap. 61-62)  ... " << std::flush;
    double msDijkstra = 0.0, difMax = 0.0;
    bool mismosInfinitos = true;
    for (int s = 0; s < n; ++s) {
        t0 = Reloj::now();
        ResultadoDijkstra r = dijkstraMonticulo(g, {s});
        msDijkstra += msDesde(t0);
        for (int j = 0; j < n; ++j) {
            if (std::isinf(r.D[j]) != std::isinf(f.d(s, j))) { mismosInfinitos = false; continue; }
            if (!std::isinf(r.D[j])) difMax = std::max(difMax, std::fabs(r.D[j] - f.d(s, j)));
        }
    }
    std::cout << std::setw(10) << msDijkstra << " ms\n";
    const bool iguales = mismosInfinitos && difMax < 1e-6;
    std::cout << "Comprobacion: Floyd y n x Dijkstra dan la misma matriz: " << (iguales ? "SI" : "NO")
              << " (diferencia maxima " << std::scientific << difMax << std::fixed << " s)\n";

    // Centros municipales y reconstrucción de caminos con P (diapositiva 67)
    TablaCSV mun = leerCSV(datos + "/municipios.csv");
    const int m = static_cast<int>(mun.filas.size());
    std::vector<int> vm(m);
    for (int i = 0; i < m; ++i) vm[i] = std::stoi(mun.at(i, "vertice"));
    int caminosOk = 0, caminos = 0;
    for (int a = 0; a < m; ++a)
        for (int b = 0; b < m; ++b) {
            if (vm[a] == vm[b]) continue;
            std::vector<int> c{vm[a]};
            camino(f, vm[a], vm[b], c);
            c.push_back(vm[b]);
            double suma = 0.0;  // coste del camino recorriendo sus arcos
            for (std::size_t x = 0; x + 1 < c.size(); ++x) {
                double mejor = INFINITO;
                for (const Arco& arco : g.adyacentes(c[x]))
                    if (arco.destino == c[x + 1]) mejor = std::min(mejor, arco.tiempo);
                suma += mejor;
            }
            ++caminos;
            caminosOk += std::fabs(suma - f.d(vm[a], vm[b])) < 1e-6 ? 1 : 0;
        }
    std::cout << "Caminos reconstruidos con P entre centros municipales: " << caminosOk << " de " << caminos
              << " cuestan exactamente D[i, j]\n";

    std::filesystem::create_directories(salida);
    {
        std::ofstream fm(salida + "/tiempos_municipios.csv");
        fm << "ine,nombre";
        for (int b = 0; b < m; ++b) fm << ',' << mun.at(b, "ine");
        fm << '\n' << std::fixed << std::setprecision(2);
        for (int a = 0; a < m; ++a) {
            fm << mun.at(a, "ine") << ',' << mun.at(a, "nombre");
            for (int b = 0; b < m; ++b) fm << ',' << f.d(vm[a], vm[b]) / 60.0;
            fm << '\n';
        }
    }
    {
        std::ofstream fr(salida + "/floyd_resumen.csv");
        fr << "metrica,valor\n" << "red," << red << "\nvertices," << n << "\narcos," << g.numArcos() << '\n'
           << "memoria_mb_D_y_P," << mb << '\n'
           << "tiempo_ms_floyd," << msFloyd << "\ntiempo_ms_n_dijkstra," << msDijkstra << '\n'
           << "matrices_iguales," << (iguales ? "si" : "no") << '\n'
           << "caminos_municipios_correctos," << caminosOk << "\ncaminos_municipios," << caminos << '\n';
    }
    std::cout << "\nResultados en " << salida << "/\n";
    return iguales && caminosOk == caminos ? 0 : 3;
}

}  // namespace

int main(int argc, char** argv) {
    std::string comando = argc > 1 ? argv[1] : "";
    std::string datos = "data/processed", salida = "resultados", version = "ambas", red;
    bool datosDados = false, salidaDada = false;
    int top = 50, maxMatriz = 4000, repeticiones = 3;
    std::vector<double> factores{0.8, 1.2};
    std::vector<int> tamanos{1000, 2000, 4000, 8000, 16000, 32000, 64000};
    auto lista = [](const std::string& texto) {  // "a,b,c" -> {"a","b","c"}
        return separarCSV(texto);
    };
    VersionBpp bpp = VersionBpp::Iterativa;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--datos" && i + 1 < argc) { datos = argv[++i]; datosDados = true; }
        else if (a == "--salida" && i + 1 < argc) { salida = argv[++i]; salidaDada = true; }
        else if (a == "--red" && i + 1 < argc) red = argv[++i];
        else if (a == "--top" && i + 1 < argc) top = std::stoi(argv[++i]);
        else if (a == "--max-matriz" && i + 1 < argc) maxMatriz = std::stoi(argv[++i]);
        else if (a == "--repeticiones" && i + 1 < argc) repeticiones = std::stoi(argv[++i]);
        else if (a == "--factores" && i + 1 < argc) {
            factores.clear();
            for (const std::string& x : lista(argv[++i])) factores.push_back(std::stod(x));
        } else if (a == "--tamanos" && i + 1 < argc) {
            tamanos.clear();
            for (const std::string& x : lista(argv[++i])) tamanos.push_back(std::stoi(x));
        }
        else if (a == "--version" && i + 1 < argc) version = argv[++i];
        else if (a == "--recursiva") bpp = VersionBpp::Recursiva;
    }
    try {
        if (comando == "cfc") return comandoCFC(datos, bpp);
        if (comando == "articulaciones") return comandoArticulaciones(datos, salida, bpp);
        const std::string salidaExp = salidaDada ? salida : "resultados/experimentos";
        if (comando == "cortes") return comandoCortes(datos, salidaExp, top);
        if (comando == "cierres") return comandoCierres(datos, salidaExp);
        if (comando == "sensibilidad") return comandoSensibilidad(datos, salidaExp, factores);
        if (comando == "escalabilidad")
            return comandoEscalabilidad(datos, salidaExp, tamanos, maxMatriz, repeticiones);
        if (comando == "floyd" && !red.empty())
            return comandoFloyd(red, datosDados ? datos : "data/processed/red_" + red + "/reducida",
                                salidaDada ? salida : "resultados/floyd_" + red);
        if (comando == "dijkstra" && (version == "n2" || version == "monticulo" || version == "ambas"))
            return comandoDijkstra(datos, salida, version);
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
    std::cerr << "Uso: aedgrafos cfc [--datos DIR] [--recursiva]\n"
                 "     aedgrafos dijkstra [--datos DIR] [--salida DIR] [--version n2|monticulo|ambas]\n"
                 "     aedgrafos articulaciones [--datos DIR] [--salida DIR] [--recursiva]\n"
                 "     aedgrafos floyd --red F1|F2 [--datos DIR] [--salida DIR]\n"
                 "     aedgrafos cortes [--top N]\n"
                 "     aedgrafos cierres\n"
                 "     aedgrafos sensibilidad [--factores 0.8,1.2]\n"
                 "     aedgrafos escalabilidad [--tamanos 1000,2000,...] [--max-matriz N] [--repeticiones R]\n";
    return 1;
}
