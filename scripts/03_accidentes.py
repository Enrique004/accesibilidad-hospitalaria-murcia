"""T3.1 (paso 3) — Cada accidente interurbano de 2024, a un vértice del grafo.

Entrada:
  data/raw/dgt/TABLA_ACCIDENTES_24.XLSX   (D2, microdatos de la DGT)
  data/raw/ign/pk_ign_murcia.csv          (D3, puntos kilométricos del IGN)
  data/processed/nodos.csv, arcos.csv, nodos_cfc.csv, municipios_osm.csv

Salida en data/processed/:
  accidentes.csv
      id,municipio,carretera,km,gravedad,muertos,hosp_graves,leves,lat,lon,dist_via_m,vertice,dist_m,metodo
      dist_via_m: distancia del punto al trazado de su carretera en OSM.
      dist_m: distancia en línea recta del punto al vértice asignado.
      Accidentes interurbanos (ZONA_AGRUPADA = 1) de la Región de Murcia.
      gravedad: 1 con fallecidos, 2 con hospitalizados (sin fallecidos), 3 solo leves.
      vertice = -1 si no se ha podido situar (metodo dice por qué).
  accidentes_urbanos_municipio.csv
      municipio,nombre,vertice,accidentes,con_fallecidos,con_hospitalizados,solo_leves
      Los urbanos no traen carretera ni km: se resumen por municipio, en el
      vértice del centro del municipio (solo para el informe, no para H1–H5).
  accidentes_resumen.json   Cifras para la memoria.

Situación de un accidente interurbano (carretera + km):
  1. Punto: se interpola entre los dos PK del IGN de esa carretera que rodean el
     km (p. ej. km 25,2 = 20 % del camino entre el PK 25 y el 26). Si hay varios
     postes con el mismo PK (uno por calzada), se usa la pareja más próxima
     entre sí, que es la de la misma calzada. Fuera del tramo con PK se acepta
     el PK extremo si está a 1 km o menos.
  2. Comprobación: el punto debe estar sobre esa carretera en OSM (etiqueta
     'ref'), a 150 m o menos de su trazado (el trazado se recorre cada 25 m).
  3. Vértice: si está sobre la carretera, el vértice más cercano de esa misma
     carretera dentro de la componente principal. Como en el grafo solo son
     vértices los cruces, en una autovía puede estar a más de un kilómetro: se
     guarda la distancia (dist_m) para medir el error en T4.
     Si el punto no está sobre una vía de OSM con ese nombre (tramos que han
     cambiado de denominación, como partes de la antigua N-301), se toma el
     vértice más cercano de la componente principal, a 500 m o menos.

Uso:  python scripts/03_accidentes.py
"""
from __future__ import annotations

import json
from collections import Counter

import numpy as np
import osmium
import pandas as pd

from comun import BuscadorVertices, config, haversine, leer_grafo_procesado, normalizar_carretera, ruta

TOLERANCIA_EXTREMO_KM = 1.0   # km fuera del primer o último PK que aún se aceptan
HUECO_MAX_KM = 3.0            # separación máxima entre los dos PK que se interpolan
DIST_VIA_M = 150.0            # distancia máxima del punto al trazado de su carretera
PASO_TRAZADO_M = 25.0         # separación de los puntos con que se recorre el trazado
DIST_MAX_M = 500.0            # distancia máxima al vértice cuando no se reconoce la carretera


def leer_dgt(cfg) -> pd.DataFrame:
    cols = ["ID_ACCIDENTE", "COD_PROVINCIA", "COD_MUNICIPIO", "ZONA_AGRUPADA", "CARRETERA", "KM",
            "TOTAL_MU30DF", "TOTAL_HG30DF", "TOTAL_HL30DF"]
    d = pd.read_excel(ruta(cfg["dgt"]["fichero"]), usecols=cols, dtype=str)
    d = d[pd.to_numeric(d.COD_PROVINCIA) == cfg["provincia_ine"]].copy()
    for c in ["TOTAL_MU30DF", "TOTAL_HG30DF", "TOTAL_HL30DF"]:
        d[c] = pd.to_numeric(d[c]).fillna(0).astype(int)
    # Gravedad a 30 días (Orden INT/2223/2014): la peor víctima del accidente
    d["gravedad"] = np.select([d.TOTAL_MU30DF > 0, d.TOTAL_HG30DF > 0], [1, 2], 3)
    return d


class LocalizadorPK:
    """Convierte (carretera, km) en (lat, lon) con los postes kilométricos del IGN."""

    def __init__(self, pk: pd.DataFrame):
        pk = pk.assign(c=pk.carretera.map(normalizar_carretera))
        self.por_carretera = {c: g.sort_values("pk")[["pk", "lat", "lon"]].to_numpy() for c, g in pk.groupby("c")}

    def situar(self, carretera: str, km: float):
        p = self.por_carretera.get(carretera)
        if p is None:
            return None, "carretera_sin_pk_ign"
        pks = p[:, 0]
        if km < pks[0] - TOLERANCIA_EXTREMO_KM or km > pks[-1] + TOLERANCIA_EXTREMO_KM:
            return None, "km_fuera_de_rango_ign"
        if km <= pks[0] or km >= pks[-1]:              # en el extremo (dentro de la tolerancia)
            ext = p[pks == (pks[0] if km <= pks[0] else pks[-1])]
            return (ext[:, 1].mean(), ext[:, 2].mean()), "pk_extremo"
        k_inf, k_sup = pks[pks <= km].max(), pks[pks >= km].min()
        if k_sup - k_inf > HUECO_MAX_KM:
            return None, "hueco_entre_pk"
        inf, sup = p[pks == k_inf], p[pks == k_sup]
        # pareja (poste inferior, poste superior) más próxima: la misma calzada y el mismo tramo
        d = haversine(inf[:, 1][:, None], inf[:, 2][:, None], sup[:, 1][None, :], sup[:, 2][None, :])
        i, j = np.unravel_index(np.argmin(d), d.shape)
        if d[i, j] > 1000 * (k_sup - k_inf) * 1.5 + 200:   # los dos postes no pueden estar tan lejos
            return None, "pk_incoherentes"
        t = 0.0 if k_sup == k_inf else (km - k_inf) / (k_sup - k_inf)
        lat = inf[i, 1] + t * (sup[j, 1] - inf[i, 1])
        lon = inf[i, 2] + t * (sup[j, 2] - inf[i, 2])
        return (lat, lon), "pk_interpolado"


class LectorTrazados(osmium.SimpleHandler):
    """Trazado de cada carretera con nombre ('ref') de OSM, como puntos cada PASO_TRAZADO_M."""

    def __init__(self, tipos):
        super().__init__()
        self.tipos = tipos
        self.puntos: dict[str, list] = {}

    def way(self, w):
        t = w.tags
        if t.get("highway") not in self.tipos or not t.get("ref"):
            return
        coords = [(n.location.lat, n.location.lon) for n in w.nodes if n.location.valid()]
        if len(coords) < 2:
            return
        lat, lon = np.array(coords).T
        pts_lat, pts_lon = [lat[:1]], [lon[:1]]
        for i in range(len(lat) - 1):
            k = max(1, int(np.ceil(haversine(lat[i], lon[i], lat[i + 1], lon[i + 1]) / PASO_TRAZADO_M)))
            f = np.arange(1, k + 1) / k
            pts_lat.append(lat[i] + f * (lat[i + 1] - lat[i]))
            pts_lon.append(lon[i] + f * (lon[i + 1] - lon[i]))
        la, lo = np.concatenate(pts_lat), np.concatenate(pts_lon)
        for r in t.get("ref").split(";"):
            r = normalizar_carretera(r)
            if r:
                self.puntos.setdefault(r, []).append((la, lo))


def main() -> None:
    cfg = config()
    nodos, arcos = leer_grafo_procesado()
    principal = set(nodos.id[nodos.principal])

    # Vértices de cada carretera en OSM ('ref' puede traer varias: "A-7;E-15")
    vert_carretera: dict[str, set] = {}
    for ref, o, d in zip(arcos.ref, arcos.origen, arcos.destino):
        for r in str(ref).split(";"):
            r = normalizar_carretera(r)
            if r:
                vert_carretera.setdefault(r, set()).update((o, d))
    buscadores = {}

    def buscador_de(c):
        if c not in buscadores:
            vs = sorted(vert_carretera.get(c, set()) & principal)
            sub = nodos.loc[vs]
            buscadores[c] = BuscadorVertices(sub.id, sub.lat, sub.lon) if vs else None
        return buscadores[c]

    print("Leyendo el trazado de las carreteras en OSM...")
    tipos = {k for k in cfg["vias"] if not k.startswith("_")}
    lt = LectorTrazados(tipos)
    lt.apply_file(str(ruta(cfg["osm"]["fichero"])), locations=True, idx="flex_mem")
    trazado = {}
    for c, partes in lt.puntos.items():
        la = np.concatenate([p[0] for p in partes]); lo = np.concatenate([p[1] for p in partes])
        trazado[c] = BuscadorVertices(np.arange(len(la)), la, lo)

    np_ = nodos[nodos.principal]
    buscador_general = BuscadorVertices(np_.id, np_.lat, np_.lon)
    localizador = LocalizadorPK(pd.read_csv(ruta(cfg["ign_pk"]["fichero_pk"])))

    dgt = leer_dgt(cfg)
    inter = dgt[dgt.ZONA_AGRUPADA == "1"]
    urb = dgt[dgt.ZONA_AGRUPADA == "2"]

    filas = []
    for a in inter.itertuples(index=False):
        c = normalizar_carretera(a.CARRETERA)
        km = pd.to_numeric(a.KM, errors="coerce")
        fila = {"id": a.ID_ACCIDENTE, "municipio": a.COD_MUNICIPIO, "carretera": c,
                "km": km, "gravedad": a.gravedad, "muertos": a.TOTAL_MU30DF,
                "hosp_graves": a.TOTAL_HG30DF, "leves": a.TOTAL_HL30DF,
                "lat": np.nan, "lon": np.nan, "dist_via_m": np.nan, "vertice": -1, "dist_m": np.nan, "metodo": ""}
        if c in ("", "NOINVENTARIADA", "NAN") or pd.isna(km):
            fila["metodo"] = "sin_carretera_o_km"
            filas.append(fila)
            continue
        punto, metodo = localizador.situar(c, float(km))
        if punto is None:
            fila["metodo"] = metodo
            filas.append(fila)
            continue
        fila["lat"], fila["lon"] = round(punto[0], 7), round(punto[1], 7)
        tr, b = trazado.get(c), buscador_de(c)
        d_via = tr.cercano(*punto)[1] if tr else np.inf
        fila["dist_via_m"] = round(d_via, 1) if np.isfinite(d_via) else np.nan
        if d_via <= DIST_VIA_M and b is not None:
            v, d = b.cercano(*punto)
            fila["metodo"] = metodo + "+misma_carretera"
        else:
            v, d = buscador_general.cercano(*punto)
            fila["metodo"] = metodo + ("+mas_cercano" if d <= DIST_MAX_M else "+sin_vertice")
            if d > DIST_MAX_M:
                v = -1
        fila["vertice"], fila["dist_m"] = v, round(d, 1)
        filas.append(fila)

    acc = pd.DataFrame(filas)
    acc.to_csv(ruta("data/processed/accidentes.csv"), index=False, lineterminator="\n")

    # Urbanos: por municipio, en el vértice del centro del municipio
    mun = pd.read_csv(ruta("data/processed/municipios_osm.csv"), dtype={"ine": str})
    mun["vertice"] = [buscador_general.cercano(la, lo)[0] for la, lo in zip(mun.lat, mun.lon)]
    g = urb.groupby("COD_MUNICIPIO").gravedad
    res_u = pd.DataFrame({"accidentes": g.size(), "con_fallecidos": g.apply(lambda s: (s == 1).sum()),
                          "con_hospitalizados": g.apply(lambda s: (s == 2).sum()),
                          "solo_leves": g.apply(lambda s: (s == 3).sum())})
    res_u = mun.rename(columns={"ine": "municipio"})[["municipio", "nombre", "vertice"]] \
        .merge(res_u, left_on="municipio", right_index=True, how="outer").fillna(
            {"accidentes": 0, "con_fallecidos": 0, "con_hospitalizados": 0, "solo_leves": 0})
    res_u["vertice"] = res_u.vertice.fillna(-1).astype(int)
    res_u.sort_values("municipio").to_csv(ruta("data/processed/accidentes_urbanos_municipio.csv"),
                                          index=False, lineterminator="\n")

    situados = acc[acc.vertice >= 0]
    resumen = {
        "accidentes_murcia_2024": len(dgt),
        "interurbanos": len(inter), "urbanos": len(urb),
        "interurbanos_por_gravedad": {str(k): int(v) for k, v in inter.gravedad.value_counts().sort_index().items()},
        "interurbanos_situados": len(situados),
        "interurbanos_situados_por_gravedad": {str(k): int(v) for k, v in situados.gravedad.value_counts().sort_index().items()},
        "porcentaje_situados": round(100 * len(situados) / len(inter), 1),
        "metodos": dict(Counter(acc.metodo)),
        "dist_m_vertice": {"mediana": round(float(situados.dist_m.median()), 1),
                           "p90": round(float(situados.dist_m.quantile(0.9)), 1),
                           "max": round(float(situados.dist_m.max()), 1)},
        "dist_via_m_misma_carretera": {
            "mediana": round(float(situados[situados.metodo.str.endswith("misma_carretera")].dist_via_m.median()), 1),
            "max": round(float(situados[situados.metodo.str.endswith("misma_carretera")].dist_via_m.max()), 1)},
        "vertices_distintos_con_accidente": int(situados.vertice.nunique()),
        "urbanos_sin_municipio": int((urb.COD_MUNICIPIO.str[-3:] == "000").sum()),
        "parametros": {"tolerancia_extremo_km": TOLERANCIA_EXTREMO_KM, "hueco_max_km": HUECO_MAX_KM,
                       "dist_via_m": DIST_VIA_M,
                       "paso_trazado_m": PASO_TRAZADO_M, "dist_max_m": DIST_MAX_M},
    }
    with open(ruta("data/processed/accidentes_resumen.json"), "w", encoding="utf-8") as f:
        json.dump(resumen, f, ensure_ascii=False, indent=2)
    print(json.dumps(resumen, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
