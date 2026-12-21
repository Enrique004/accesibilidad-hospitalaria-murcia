"""T3.1 (paso 2) — Cada hospital de referencia, a un vértice del grafo.

Entrada:
  data/manual/hospitales_sms.xlsx   (D4: los 10 hospitales con urgencias del SMS)
  data/processed/hospitales_osm.csv (paso 1: hospitales que aparecen en OSM)
  data/processed/nodos.csv, arcos.csv, nodos_cfc.csv

Salida:
  data/processed/hospitales.csv
      area,nombre,vertice,lat,lon,dist_m,osm,referencia
      'vertice' es el origen de Dijkstra en el grafo invertido.

Criterios:
  1. Posición: la del hospital en OSM, buscado con el «Patrón OSM» del Excel.
     Debe haber exactamente un hospital que lo cumpla (si hay varios, se
     desempata con emergency=yes). Si el Excel trae Lat y Lon, mandan esas.
  2. Vértice: el más cercano de la componente fuertemente conexa principal
     (desde él se llega a toda la red y toda la red llega a él), sin contar los
     vértices que solo tocan autovías o vías rápidas (clases 0 y 1): a un
     hospital no se entra desde la calzada de una autovía.

Uso:  python scripts/02_hospitales.py
"""
from __future__ import annotations

import re

import pandas as pd

from comun import BuscadorVertices, config, leer_grafo_procesado, ruta

DIST_MAX_M = 500  # si el vértice queda más lejos, algo va mal: se detiene


def main() -> None:
    cfg = config()
    nodos, arcos = leer_grafo_procesado()
    osm = pd.read_csv(ruta("data/processed/hospitales_osm.csv"), keep_default_na=False)
    sms = pd.read_excel(ruta(cfg["hospitales"]["fichero"]), sheet_name="Hospitales")
    sms = sms[sms["Incluir"] == 1]

    # Vértices candidatos: en la componente principal y con algún arco de clase >= 2
    toca_local = pd.concat([arcos.loc[arcos.clase >= 2, "origen"], arcos.loc[arcos.clase >= 2, "destino"]]).unique()
    cand = nodos[nodos.principal & nodos.id.isin(toca_local)]
    buscador = BuscadorVertices(cand.id, cand.lat, cand.lon)
    print(f"Vértices candidatos: {len(cand)} de {len(nodos)}")

    filas = []
    for _, h in sms.iterrows():
        patron = re.compile(str(h["Patrón OSM"]), re.IGNORECASE)
        coinc = osm[osm.nombre.map(lambda s: bool(patron.search(s)))]
        if len(coinc) > 1:
            coinc = coinc[coinc.emergency == "yes"]
        if pd.notna(h.Lat) and pd.notna(h.Lon):
            lat, lon, ref_osm = float(h.Lat), float(h.Lon), "manual"
        elif len(coinc) == 1:
            o = coinc.iloc[0]
            lat, lon, ref_osm = o.lat, o.lon, f"{o.osm_tipo}{o.osm_id}"
        else:
            raise SystemExit(f"{h.Nombre}: {len(coinc)} hospitales de OSM cumplen el patrón; revisa el Excel")
        v, d = buscador.cercano(lat, lon)
        if d > DIST_MAX_M:
            raise SystemExit(f"{h.Nombre}: el vértice más cercano está a {d:.0f} m")
        filas.append({"area": int(h["Área"]), "nombre": h.Nombre, "vertice": v, "lat": round(lat, 7),
                      "lon": round(lon, 7), "dist_m": round(d, 1), "osm": ref_osm, "referencia": int(h.Referencia)})
        print(f"  Área {int(h['Área'])}: {h.Nombre:<36} -> vértice {v:>6} a {d:6.1f} m  ({ref_osm})")

    if len({f["vertice"] for f in filas}) != len(filas):
        raise SystemExit("Dos hospitales comparten vértice")
    pd.DataFrame(filas).to_csv(ruta("data/processed/hospitales.csv"), index=False, lineterminator="\n")
    print(f"Escrito data/processed/hospitales.csv ({len(filas)} hospitales)")


if __name__ == "__main__":
    main()
