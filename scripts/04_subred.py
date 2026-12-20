"""T3.2 (Floyd, paso A) — Subred de las vías principales.

Floyd es O(n³) y necesita dos matrices n×n (diapositivas 62–68), así que no
se puede aplicar a la red completa (n = 102.872: unos 10¹⁵ pasos y unos 127 GB para D y P).
Se aplica a redes más pequeñas formadas solo por las vías principales
(config.json, "floyd"):

  F1: clases 0–1 (autovías y vías rápidas)
  F2: clases 0–2 (F1 + carreteras nacionales)

Este script copia esos arcos y renumera sus vértices desde 0. Después hay que
ejecutar el programa C++ para los componentes fuertemente conexos de cada
subred, y por último 05_red_reducida.py.

Entrada:  data/processed/nodos.csv, arcos.csv
Salida:   data/processed/red_F1/{nodos.csv, arcos.csv}   (y lo mismo para F2)
          nodos.csv: id,lat,lon,id_original (vértice en la red completa)

Uso:  python scripts/04_subred.py
      aedgrafos cfc --datos data/processed/red_F1
      aedgrafos cfc --datos data/processed/red_F2
"""
from __future__ import annotations

import pandas as pd

from comun import config, ruta


def main() -> None:
    cfg = config()
    p = ruta("data/processed")
    nodos = pd.read_csv(p / "nodos.csv")
    arcos = pd.read_csv(p / "arcos.csv", keep_default_na=False, dtype={"ref": str})

    for nombre, clase_max in cfg["floyd"]["redes"].items():
        sub = arcos[arcos.clase <= clase_max].copy()
        ids = sorted(set(sub.origen) | set(sub.destino))
        nuevo = {v: i for i, v in enumerate(ids)}
        sub["origen"] = sub.origen.map(nuevo)
        sub["destino"] = sub.destino.map(nuevo)
        nv = nodos.loc[ids, ["lat", "lon"]].reset_index(drop=True)
        nv.insert(0, "id", range(len(ids)))
        nv["id_original"] = ids

        carpeta = p / f"red_{nombre}"
        carpeta.mkdir(exist_ok=True)
        nv.to_csv(carpeta / "nodos.csv", index=False, lineterminator="\n")
        sub.to_csv(carpeta / "arcos.csv", index=False, lineterminator="\n")
        print(f"{nombre} (clases 0–{clase_max}): {len(ids)} vértices, {len(sub)} arcos -> {carpeta.relative_to(ruta('.'))}")


if __name__ == "__main__":
    main()
