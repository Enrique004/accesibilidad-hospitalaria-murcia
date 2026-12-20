// =============================================================================
// experimentos.cpp — Órdenes de los experimentos E3, E4, E5 y E6
// =============================================================================
#include "experimentos.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>

#include "articulaciones.hpp"
#include "bpa.hpp"
#include "cfc.hpp"
#include "dijkstra.hpp"
#include "grafo.hpp"
#include "utilidades.hpp"

namespace {

// Tiempo (s) y hospital de destino de cada accidente: Dijkstra multiorigen
// sobre el grafo invertido, como en la orden 'dijkstra'.
struct Tiempos {
    std::vector<double> seg;
    std::vector<int> hospital;  // fila de hospitales.csv; -1 si no hay camino
};

Tiempos tiemposAccidentes(const Grafo& gInvertido, const std::vector<int>& origenes, const Hospitales& h,
                          const Accidentes& a) {
    ResultadoDijkstra r = dijkstraMonticulo(gInvertido, origenes);
    std::vector<int> origen = origenDelCamino(r);
    Tiempos t;
    for (int i = 0; i < a.numero(); ++i) {
        const int v = a.vertice[i];
        t.seg.push_back(r.D[v]);
        t.hospital.push_back(origen[v] == SIN_NODO ? -1 : h.indiceDeVertice(origen[v]));
    }
    return t;
}

double media(const std::vector<double>& v) {
    return v.empty() ? NAN : std::accumulate(v.begin(), v.end(), 0.0) / v.size();
}

// Mediana de varias mediciones de una función, en milisegundos
template <class F>
double medir(F f, int repeticiones) {
    std::vector<double> ms;
    for (int i = 0; i < repeticiones; ++i) {
        auto t0 = Reloj::now();
        f();
        ms.push_back(msDesde(t0));
    }
    return percentil(ms, 0.5);
}

}  // namespace

// -----------------------------------------------------------------------------
// E3: corte de los tramos más usados por las rutas al hospital
//
// 1. Se recorre la ruta de cada accidente siguiendo P (diapositiva 57) y se
//    anota qué tramos usa.
// 2. Los tramos que usan exactamente los mismos accidentes (por ejemplo, los
//    tramos consecutivos de una autovía entre dos enlaces) son equivalentes
//    para este experimento: se agrupan y se corta solo uno de cada grupo.
// 3. Se cortan, de uno en uno, los 'candidatos' grupos más usados: Dijkstra
//    sobre el subgrafo sin ese tramo. Se ordenan por minutos extra totales.
// -----------------------------------------------------------------------------
int comandoCortes(const std::string& datos, const std::string& salida, int candidatos) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== E3: corte de los tramos mas usados por las rutas al hospital ===\n";
    Grafo g = leerGrafo(datos);
    Hospitales h = leerHospitales(datos);
    Accidentes a = leerAccidentes(datos);
    Grafo gi = g.invertido();
    ResultadoDijkstra r = dijkstraMonticulo(gi, h.vertice);
    Tiempos base = tiemposAccidentes(gi, h.vertice, h, a);

    // Extremos de cada tramo en G
    int numTramos = 0;
    for (int v = 0; v < g.numVertices(); ++v)
        for (const Arco& arco : g.adyacentes(v)) numTramos = std::max(numTramos, arco.tramo + 1);
    std::vector<int> tramoU(numTramos, -1), tramoV(numTramos, -1);
    for (int v = 0; v < g.numVertices(); ++v)
        for (const Arco& arco : g.adyacentes(v))
            if (tramoU[arco.tramo] < 0) { tramoU[arco.tramo] = v; tramoV[arco.tramo] = arco.destino; }

    // 1. Tramos de la ruta de cada accidente. En G', P[x] es el nodo anterior a
    //    x desde el hospital; en la red real es el siguiente nodo de x hacia el
    //    hospital. El tramo usado es el arco <P[x], x> de G' que cumple
    //    D[x] = D[P[x]] + C[P[x], x].
    std::vector<std::vector<int>> usuarios(numTramos);  // accidentes que usan cada tramo
    for (int i = 0; i < a.numero(); ++i) {
        for (int x = a.vertice[i]; r.P[x] != SIN_NODO; x = r.P[x]) {
            const int y = r.P[x];
            int tramo = -1;
            double mejor = INFINITO;
            for (const Arco& arco : gi.adyacentes(y))
                if (arco.destino == x && std::fabs(r.D[y] + arco.tiempo - r.D[x]) < mejor) {
                    mejor = std::fabs(r.D[y] + arco.tiempo - r.D[x]);
                    tramo = arco.tramo;
                }
            if (tramo >= 0) usuarios[tramo].push_back(i);
        }
    }

    // 2. Un representante por grupo de tramos con los mismos usuarios
    std::vector<int> orden;
    for (int t = 0; t < numTramos; ++t)
        if (!usuarios[t].empty()) orden.push_back(t);
    std::stable_sort(orden.begin(), orden.end(),
                     [&](int x, int y) { return usuarios[x].size() > usuarios[y].size(); });
    std::vector<int> elegidos, tamGrupo;
    std::vector<std::vector<int>> vistos;
    for (int t : orden) {
        auto it = std::find(vistos.begin(), vistos.end(), usuarios[t]);
        if (it != vistos.end()) { ++tamGrupo[it - vistos.begin()]; continue; }
        if (static_cast<int>(elegidos.size()) >= candidatos) continue;
        vistos.push_back(usuarios[t]);
        elegidos.push_back(t);
        tamGrupo.push_back(1);
    }

    // 3. Cortar cada representante
    struct Corte { int tramo, grupo, usan, afectados, sinAcceso; double total, med, mediana, mx; };
    std::vector<Corte> cortes;
    std::vector<char> cortado(numTramos, 0);
    for (std::size_t k = 0; k < elegidos.size(); ++k) {
        const int t = elegidos[k];
        cortado[t] = 1;
        Grafo gc = g.sinTramos(cortado).invertido();  // subgrafo sin el tramo t
        cortado[t] = 0;
        Tiempos nuevo = tiemposAccidentes(gc, h.vertice, h, a);
        std::vector<double> extra;
        int afectados = 0, sinAcceso = 0;
        for (int i = 0; i < a.numero(); ++i) {
            if (std::isinf(nuevo.seg[i]) && !std::isinf(base.seg[i])) { ++afectados; ++sinAcceso; continue; }
            if (nuevo.seg[i] > base.seg[i] + 1e-6) { ++afectados; extra.push_back((nuevo.seg[i] - base.seg[i]) / 60.0); }
        }
        Corte c{t, tamGrupo[k], static_cast<int>(usuarios[t].size()), afectados, sinAcceso,
                std::accumulate(extra.begin(), extra.end(), 0.0), extra.empty() ? 0.0 : media(extra),
                extra.empty() ? 0.0 : percentil(extra, 0.5),
                extra.empty() ? 0.0 : *std::max_element(extra.begin(), extra.end())};
        cortes.push_back(c);
    }
    std::stable_sort(cortes.begin(), cortes.end(), [](const Corte& x, const Corte& y) {
        return x.sinAcceso != y.sinAcceso ? x.sinAcceso > y.sinAcceso : x.total > y.total;
    });

    std::filesystem::create_directories(salida);
    std::ofstream f(salida + "/cortes.csv");
    f << "tramo,origen,destino,tramos_equivalentes,accidentes_que_lo_usan,afectados,sin_acceso,extra_total_min,"
         "extra_media_min,extra_mediana_min,extra_max_min\n" << std::fixed << std::setprecision(3);
    for (const Corte& c : cortes)
        f << c.tramo << ',' << tramoU[c.tramo] << ',' << tramoV[c.tramo] << ',' << c.grupo << ',' << c.usan << ','
          << c.afectados << ',' << c.sinAcceso << ',' << c.total << ',' << c.med << ',' << c.mediana << ',' << c.mx << '\n';

    std::cout << "Grupos de tramos evaluados: " << cortes.size() << " (los mas usados; un tramo por grupo)\n\n"
              << "   Tramo  Equivalentes  Lo usan  Sin acceso  Extra total  Extra medio  Extra max (min)\n";
    for (std::size_t k = 0; k < cortes.size() && k < 15; ++k) {
        const Corte& c = cortes[k];
        std::cout << std::setw(8) << c.tramo << std::setw(14) << c.grupo << std::setw(9) << c.usan << std::setw(12)
                  << c.sinAcceso << std::setw(13) << c.total << std::setw(13) << c.med << std::setw(17) << c.mx << '\n';
    }
    std::cout << "\nResultados en " << salida << "/cortes.csv\n";
    return 0;
}

// -----------------------------------------------------------------------------
// E4: cierre de cada hospital
// -----------------------------------------------------------------------------
int comandoCierres(const std::string& datos, const std::string& salida) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== E4: cierre de cada hospital (Dijkstra multiorigen sin ese hospital) ===\n";
    Grafo gi = leerGrafo(datos).invertido();
    Hospitales h = leerHospitales(datos);
    Accidentes a = leerAccidentes(datos);
    Tiempos base = tiemposAccidentes(gi, h.vertice, h, a);
    int mas30Base = 0;
    for (double s : base.seg) mas30Base += s > 30 * 60.0;

    std::filesystem::create_directories(salida);
    std::ofstream f(salida + "/cierres.csv"), fa(salida + "/cierres_accidentes.csv");
    f << "hospital,area,nombre,accidentes_asignados,extra_media_min,extra_mediana_min,extra_max_min,"
         "mas_de_30_min_antes,mas_de_30_min_despues,sin_acceso\n" << std::fixed << std::setprecision(3);
    fa << "id,gravedad,hospital_cerrado,tiempo_antes_min,tiempo_despues_min,hospital_nuevo\n"
       << std::fixed << std::setprecision(3);
    std::cout << "  #  Hospital cerrado                      Asignados  Extra medio  Extra max  >30 min antes/despues\n";
    for (int k = 0; k < h.numero(); ++k) {
        std::vector<int> origenes;
        for (int j = 0; j < h.numero(); ++j)
            if (j != k) origenes.push_back(h.vertice[j]);
        Tiempos nuevo = tiemposAccidentes(gi, origenes, h, a);
        std::vector<double> extra;
        int asignados = 0, sinAcceso = 0, mas30 = 0;
        for (int i = 0; i < a.numero(); ++i) {
            mas30 += nuevo.seg[i] > 30 * 60.0;
            if (base.hospital[i] != k) continue;  // solo cambian los que iban a este hospital
            ++asignados;
            if (std::isinf(nuevo.seg[i])) { ++sinAcceso; continue; }
            extra.push_back((nuevo.seg[i] - base.seg[i]) / 60.0);
            fa << a.id[i] << ',' << a.gravedad[i] << ',' << k << ',' << base.seg[i] / 60.0 << ','
               << nuevo.seg[i] / 60.0 << ',' << nuevo.hospital[i] << '\n';
        }
        const double mx = extra.empty() ? 0.0 : *std::max_element(extra.begin(), extra.end());
        f << k << ',' << h.area[k] << ',' << h.nombre[k] << ',' << asignados << ','
          << (extra.empty() ? 0.0 : media(extra)) << ',' << (extra.empty() ? 0.0 : percentil(extra, 0.5)) << ','
          << mx << ',' << mas30Base << ',' << mas30 << ',' << sinAcceso << '\n';
        std::cout << std::setw(3) << k << "  " << ajustar(h.nombre[k], 38) << std::setw(9) << asignados
                  << std::setw(13) << (extra.empty() ? 0.0 : media(extra)) << std::setw(11) << mx << std::setw(10)
                  << mas30Base << " / " << mas30 << '\n';
    }
    std::cout << "\nResultados en " << salida << "/cierres.csv y cierres_accidentes.csv\n";
    return 0;
}

// -----------------------------------------------------------------------------
// E6: sensibilidad a las velocidades supuestas
// -----------------------------------------------------------------------------
int comandoSensibilidad(const std::string& datos, const std::string& salida, const std::vector<double>& factores) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== E6: velocidades supuestas (vias sin 'maxspeed' en OSM) multiplicadas por un factor ===\n";
    Hospitales h = leerHospitales(datos);
    Accidentes a = leerAccidentes(datos);
    std::vector<double> lista{1.0};
    for (double x : factores) if (x != 1.0) lista.push_back(x);

    std::filesystem::create_directories(salida);
    std::ofstream f(salida + "/sensibilidad.csv"), fa(salida + "/sensibilidad_accidentes.csv");
    f << "factor,mediana_min,p90_min,max_min,mas_de_20_min,mas_de_30_min,cambian_de_hospital\n"
      << std::fixed << std::setprecision(3);
    fa << "id,gravedad,factor,tiempo_min,hospital\n" << std::fixed << std::setprecision(3);
    std::cout << "  Factor  Mediana    P90  Maximo  >20 min  >30 min  Cambian de hospital\n";
    Tiempos base;
    for (double fac : lista) {
        Grafo gi = leerGrafo(datos, fac).invertido();
        Tiempos t = tiemposAccidentes(gi, h.vertice, h, a);
        if (fac == 1.0) base = t;
        std::vector<double> minutos;
        int mas20 = 0, mas30 = 0, cambian = 0;
        for (int i = 0; i < a.numero(); ++i) {
            minutos.push_back(t.seg[i] / 60.0);
            mas20 += t.seg[i] > 20 * 60.0;
            mas30 += t.seg[i] > 30 * 60.0;
            cambian += t.hospital[i] != base.hospital[i];
            fa << a.id[i] << ',' << a.gravedad[i] << ',' << fac << ',' << t.seg[i] / 60.0 << ',' << t.hospital[i] << '\n';
        }
        const double p50 = percentil(minutos, 0.5), p90 = percentil(minutos, 0.9), mx = percentil(minutos, 1.0);
        f << fac << ',' << p50 << ',' << p90 << ',' << mx << ',' << mas20 << ',' << mas30 << ',' << cambian << '\n';
        std::cout << std::setw(8) << std::setprecision(2) << fac << std::setprecision(1) << std::setw(9) << p50
                  << std::setw(7) << p90 << std::setw(8) << mx << std::setw(9) << mas20 << std::setw(9) << mas30
                  << std::setw(21) << cambian << '\n';
    }
    std::cout << "\nResultados en " << salida << "/sensibilidad.csv y sensibilidad_accidentes.csv\n";
    return 0;
}

// -----------------------------------------------------------------------------
// E5: escalabilidad de los algoritmos y de las representaciones
// -----------------------------------------------------------------------------
int comandoEscalabilidad(const std::string& datos, const std::string& salida, const std::vector<int>& tamanos,
                         int maxMatriz, int repeticiones) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "=== E5: escalabilidad (subgrafos con los primeros k nodos de una BPA) ===\n";
    Grafo g = leerGrafo(datos);
    Hospitales h = leerHospitales(datos);
    const int origen = h.vertice[0];  // primer hospital de hospitales.csv (HCU Virgen de la Arrixaca)

    // BPA desde el origen (diapositivas 33–36): el orden de visita da los subgrafos
    std::vector<char> marca(g.numVertices(), 0);
    std::vector<int> orden;
    bpa(g, origen, marca, -1, &orden);
    const int alcanzables = static_cast<int>(orden.size());
    std::cout << "Origen: vertice " << origen << " (" << h.nombre[0] << "); la BPA alcanza " << alcanzables
              << " vertices\nMatriz de adyacencia solo hasta n = " << maxMatriz << "; " << repeticiones
              << " repeticiones (mediana)\n\n";

    std::vector<int> ks;
    for (int k : tamanos) ks.push_back(std::min(k, alcanzables));
    ks.push_back(alcanzables);
    std::sort(ks.begin(), ks.end());
    ks.erase(std::unique(ks.begin(), ks.end()), ks.end());

    std::filesystem::create_directories(salida);
    std::ofstream f(salida + "/escalabilidad.csv");
    f << "n,a,memoria_listas_mb,memoria_matriz_mb,ms_dijkstra_n2_listas,ms_dijkstra_n2_matriz,"
         "ms_dijkstra_monticulo,ms_cfc,ms_articulaciones,versiones_iguales\n" << std::fixed << std::setprecision(4);
    std::cout << "        n         a  Listas MB  Matriz MB  Dij n2 listas  Dij n2 matriz  Dij monticulo     CFC  Articul.  Iguales\n";
    for (int k : ks) {
        std::vector<int> vertices(orden.begin(), orden.begin() + k);
        Grafo sub = g.inducido(vertices);  // el origen es el vértice 0 del subgrafo
        const double mbListas = (static_cast<double>(k) * sizeof(std::vector<Arco>) +
                                 static_cast<double>(sub.numArcos()) * sizeof(Arco)) / (1024.0 * 1024.0);
        const double mbMatriz = static_cast<double>(k) * k * sizeof(double) / (1024.0 * 1024.0);

        ResultadoDijkstra rMon, rN2, rMat;
        const double msMon = medir([&] { rMon = dijkstraMonticulo(sub, {0}); }, repeticiones);
        const double msN2 = medir([&] { rN2 = dijkstraN2(sub, {0}); }, k <= 16000 ? repeticiones : 1);
        double msMat = NAN;
        if (k <= maxMatriz) {
            std::vector<double> C = matrizDeCostes(sub);
            msMat = medir([&] { rMat = dijkstraMatriz(C, k, {0}); }, repeticiones);
        }
        const double msCfc = medir([&] { componentesFuertementeConexos(sub, VersionBpp::Iterativa); }, repeticiones);
        Grafo und = sub.noDirigidoPorTramos();
        const double msArt = medir([&] { puntosDeArticulacion(und, VersionBpp::Iterativa); }, repeticiones);

        bool iguales = rMon.D == rN2.D && (rMat.D.empty() || rMat.D == rMon.D);
        f << k << ',' << sub.numArcos() << ',' << mbListas << ',' << mbMatriz << ',' << msN2 << ',';
        if (std::isnan(msMat)) f << ""; else f << msMat;
        f << ',' << msMon << ',' << msCfc << ',' << msArt << ',' << (iguales ? "si" : "no") << '\n';
        std::cout << std::setw(9) << k << std::setw(10) << sub.numArcos() << std::setw(11) << mbListas << std::setw(11)
                  << mbMatriz << std::setw(15) << msN2;
        if (std::isnan(msMat)) std::cout << std::setw(15) << "-"; else std::cout << std::setw(15) << msMat;
        std::cout << std::setw(15) << msMon << std::setw(8) << msCfc << std::setw(10) << msArt << std::setw(9)
                  << (iguales ? "si" : "NO") << '\n';
    }
    std::cout << "\nTiempos en ms. Resultados en " << salida << "/escalabilidad.csv\n";
    return 0;
}
