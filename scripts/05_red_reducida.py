"""T3.2 (Floyd, paso B) — Red reducida: componente principal y contracción.

Para cada subred de 04_subred.py:

  1. Se queda con su componente fuertemente conexa principal (calculada por el
     programa C++, 'aedgrafos cfc'), para que todos los tiempos sean finitos.
  2. Une cada centro municipal (municipios_osm.csv) al vértice más cercano de
     esa componente. Estos vértices no se eliminan en el paso 3.
  3. Contrae los vértices con solo dos vecinos (memoria, T2.2): si v solo
     está unido a u y a w, se elimina v y cada camino u→v→w se sustituye por
     un arco u→w con la suma de los tiempos (y w→v→u por w→u). Los tiempos
     mínimos entre los vértices que quedan no cambian, porque cualquier camino
     que pasaba por v entraba por u o w y salía por el otro. Si ya existía un
     arco u→w, se conserva el de menor tiempo.

Salida en data/processed/red_F1/reducida/ (y lo mismo para F2):
  nodos.csv       id,lat,lon,id_original (vértice en la red completa)
  arcos.csv       mismo formato que la red completa (ref vacío)
  municipios.csv  ine,nombre,vertice,dist_m
  resumen.json

Uso:  python scripts/05_red_reducida.py
"""
from __future__ import annotations

import json
from collections import deque

import pandas as pd

from comun import BuscadorVertices, config, ruta


def contraer(salida: dict, entrada: dict, protegidos: set) -> int:
    """Elimina los vértices con exactamente dos vecinos. Devuelve cuántos elimina."""
    def vecinos(v):
        return (set(salida[v]) | set(entrada[v])) - {v}

    cola = deque(v for v in salida if v not in protegidos and len(vecinos(v)) == 2)
    eliminados = 0
    while cola:
        v = cola.popleft()
        if v not in salida or v in protegidos or len(vecinos(v)) != 2:
            continue
        u, w = vecinos(v)
        for a, b in ((u, w), (w, u)):
            if a in entrada[v] and b in salida[v]:          # existe a→v→b
                t = entrada[v][a] + salida[v][b]
                if t < salida[a].get(b, float("inf")):
                    salida[a][b] = t
                    entrada[b][a] = t
        for x in (u, w):                                    # quitar los arcos de v
            salida[x].pop(v, None)
            entrada[x].pop(v, None)
        del salida[v], entrada[v]
        eliminados += 1
        for x in (u, w):
            if x not in protegidos and len(vecinos(x)) == 2:
                cola.append(x)
    return eliminados


def main() -> None:
    cfg = config()
    p = ruta("data/processed")
    municipios = pd.read_csv(p / "municipios_osm.csv", dtype={"ine": str})

    for nombre, clase_max in cfg["floyd"]["redes"].items():
        carpeta = p / f"red_{nombre}"
        cfc_f = carpeta / "nodos_cfc.csv"
        if not cfc_f.exists():
            raise SystemExit(f"Falta {cfc_f}: ejecuta 'aedgrafos cfc --datos {carpeta.relative_to(ruta('.'))}'")
        nodos = pd.read_csv(carpeta / "nodos.csv")
        arcos = pd.read_csv(carpeta / "arcos.csv", keep_default_na=False, dtype={"ref": str})
        principal = set(pd.read_csv(cfc_f).query("en_principal == 1").nodo)

        # 1. Componente principal; arcos paralelos: el de menor tiempo
        a = arcos[arcos.origen.isin(principal) & arcos.destino.isin(principal)]
        a = a.groupby(["origen", "destino"], as_index=False).tiempo_s.min()
        salida = {v: {} for v in principal}
        entrada = {v: {} for v in principal}
        for o, d, t in zip(a.origen, a.destino, a.tiempo_s):
            salida[o][d] = t
            entrada[d][o] = t

        # 2. Centros municipales -> vértice más cercano de la componente principal
        np_ = nodos[nodos.id.isin(principal)]
        buscador = BuscadorVertices(np_.id, np_.lat, np_.lon)
        mun = municipios.copy()
        mun[["vertice", "dist_m"]] = [buscador.cercano(la, lo) for la, lo in zip(mun.lat, mun.lon)]
        protegidos = set(mun.vertice.astype(int))

        # 3. Contracción de los vértices con dos vecinos
        antes = len(salida)
        eliminados = contraer(salida, entrada, protegidos)

        # Renumerar y escribir
        quedan = sorted(salida)
        nuevo = {v: i for i, v in enumerate(quedan)}
        out = carpeta / "reducida"
        out.mkdir(exist_ok=True)
        nv = nodos.set_index("id").loc[quedan, ["lat", "lon", "id_original"]].reset_index(drop=True)
        nv.insert(0, "id", range(len(quedan)))
        nv.to_csv(out / "nodos.csv", index=False, lineterminator="\n")
        filas = [(nuevo[o], nuevo[d], t) for o in quedan for d, t in salida[o].items()]
        ar = pd.DataFrame(filas, columns=["origen", "destino", "tiempo_s"]).sort_values(["origen", "destino"])
        ar.insert(2, "longitud_m", "")
        ar.insert(3, "velocidad_kmh", "")
        ar["tiempo_s"] = ar.tiempo_s.round(3)
        ar["clase"] = ""
        ar["tramo"] = range(len(ar))
        ar["ref"] = ""
        ar.to_csv(out / "arcos.csv", index=False, lineterminator="\n")
        mun["vertice"] = mun.vertice.astype(int).map(nuevo)
        mun["dist_m"] = mun.dist_m.round(1)
        mun[["ine", "nombre", "vertice", "dist_m"]].to_csv(out / "municipios.csv", index=False, lineterminator="\n")

        res = {"red": nombre, "clase_max": clase_max, "vertices_subred": len(nodos),
               "vertices_componente_principal": antes, "vertices_contraidos": eliminados,
               "vertices_red_reducida": len(quedan), "arcos_red_reducida": len(ar),
               "municipios": len(mun), "municipios_vertices_distintos": int(mun.vertice.nunique()),
               "dist_municipio_vertice_m": {"mediana": round(float(mun.dist_m.median()), 1),
                                            "max": round(float(mun.dist_m.max()), 1)}}
        with open(out / "resumen.json", "w", encoding="utf-8") as f:
            json.dump(res, f, ensure_ascii=False, indent=2)
        print(json.dumps(res, ensure_ascii=False))


if __name__ == "__main__":
    main()
