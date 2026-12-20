"""T3.1 — Extracto de los puntos kilométricos de carretera del IGN.

La Red de Transporte del IGN para la provincia de Murcia (RT_MURCIA_gpkg.zip,
Centro de Descargas del CNIG) ocupa 104 MB comprimida y 402 MB descomprimida,
pero el proyecto solo usa los puntos kilométricos de carretera: unos 4.600 de
los 490.457 puntos de la capa rt_portalpk_p (el resto son portales de calles).
GitHub no admite ficheros de más de 100 MB, así que en el repositorio se guarda
este extracto y no el zip.

Entrada : data/raw/ign/RT_MURCIA_gpkg.zip  (o el .zip/.gpkg/.shp que haya en la carpeta)
Salida  : data/raw/ign/pk_ign_murcia.csv        carretera,pk,sentido,lat,lon,fuente
          data/raw/ign/pk_ign_murcia.json       origen, huella SHA-256 del zip, nº de puntos

El resultado es determinista: las filas se ordenan por carretera, pk y sentido,
y las coordenadas se redondean a 7 decimales (~1 cm). Con el mismo zip se
obtiene siempre el mismo CSV, byte a byte.

Uso:  python scripts/extraer_pk_ign.py [--carpeta DIR] [--salida CSV]
"""
from __future__ import annotations

import argparse
import csv
import datetime as dt
import json
import re
import sys

from comun import RAIZ, config, ruta, sha256
from lector_pk_ign import COL_PK, COL_VIA, NO_VIARIAS, PALABRAS_PK, todas_las_capas

CAMPOS_EXTRA = {"sentido": ["sentidopkd", "sentidopk", "sentido"], "fuente": ["fuented", "fuente"]}


def clave_pk(pk: str) -> float:
    m = re.match(r"^\s*(\d+(?:[.,]\d+)?)", str(pk))
    return float(m.group(1).replace(",", ".")) if m else float("inf")


def main() -> None:
    cfg = config()
    conf = cfg["ign_pk"]
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--carpeta", default=conf["carpeta"], help="carpeta con el zip del IGN")
    ap.add_argument("--salida", default=conf["fichero_pk"], help="CSV que se genera")
    args = ap.parse_args()
    carpeta, salida = ruta(args.carpeta), ruta(args.salida)

    originales = sorted([*carpeta.glob("*.zip"), *carpeta.glob("*.gpkg"), *carpeta.glob("*.shp")])
    if not originales:
        sys.exit(f"No hay ningún .zip, .gpkg ni .shp del IGN en {carpeta}. "
                 "Descárgalo del Centro de Descargas del CNIG (Redes de Transporte, provincia de Murcia).")

    # 1) Capa de puntos kilométricos de carretera
    capas = todas_las_capas(carpeta)
    if conf.get("capa"):
        cand = [c for c in capas if c.nombre.lower() == conf["capa"].lower()]
    else:
        cand = [c for c in capas if c.es_punto and c.col(COL_PK) and c.col(COL_VIA)
                and not any(x in c.origen.lower().rsplit("/", 1)[-1] for x in NO_VIARIAS)]
        cand.sort(key=lambda c: (not any(p in c.nombre.lower() for p in PALABRAS_PK), c.nombre))
    if not cand:
        sys.exit("No encuentro la capa de puntos kilométricos de carretera (prueba: "
                 "python scripts/lector_pk_ign.py --inspeccionar)")
    capa = cand[0]
    c_pk = capa.col(COL_PK, conf.get("col_pk"))
    c_via = capa.col(COL_VIA, conf.get("col_via"))
    c_tipo = next((c for c in capa.campos if c.lower() in ("tipo_porpk", "tipo")), None)
    extra = {k: capa.col(v) for k, v in CAMPOS_EXTRA.items()}
    campos = [c for c in (c_pk, c_via, c_tipo, *extra.values()) if c]
    print(f"Capa: {capa.origen}  (carretera='{c_via}', pk='{c_pk}', tipo='{c_tipo}')")

    # 2) Lectura: solo tipo 2 (PK); se descartan portales (1) y PK de vías de servicio (3)
    filas, descartados, sin_dato = [], 0, 0
    for f, lat, lon in capa.puntos(campos):
        if c_tipo is not None and str(f[c_tipo]).strip() != "2":
            descartados += 1
            continue
        via, pk = str(f[c_via] or "").strip(), str(f[c_pk] or "").strip()
        if not via or not pk:
            sin_dato += 1
            continue
        filas.append({
            "carretera": via, "pk": pk,
            "sentido": str(f[extra["sentido"]] or "").strip() if extra["sentido"] else "",
            "lat": f"{lat:.7f}", "lon": f"{lon:.7f}",
            "fuente": str(f[extra["fuente"]] or "").strip() if extra["fuente"] else "",
        })
    if not filas:
        sys.exit("La capa no contiene puntos kilométricos de carretera.")
    filas.sort(key=lambda r: (r["carretera"], clave_pk(r["pk"]), r["pk"], r["sentido"], r["lat"], r["lon"]))

    # 3) Escritura
    salida.parent.mkdir(parents=True, exist_ok=True)
    with open(salida, "w", newline="", encoding="utf-8") as fh:
        w = csv.DictWriter(fh, fieldnames=["carretera", "pk", "sentido", "lat", "lon", "fuente"], lineterminator="\n")
        w.writeheader()
        w.writerows(filas)
    meta = {
        "descripcion": "Puntos kilométricos de carretera de la provincia de Murcia extraídos de la "
                       "Información Geográfica de Referencia de Redes de Transporte del IGN",
        "licencia": "CC BY 4.0 — Redes de Transporte © Instituto Geográfico Nacional",
        "descarga": "Centro de Descargas del CNIG, familia «Redes de Transporte», provincia de Murcia",
        "originales": [{"fichero": o.name, "bytes": o.stat().st_size, "sha256": sha256(o)} for o in originales],
        "capa": capa.origen.split(str(carpeta) + "/")[-1],
        "criterio": f"{c_tipo} = 2 (PK); se descartan {descartados:,} portales y PK de vías de servicio".replace(",", "."),
        "puntos": len(filas),
        "carreteras": len({r["carretera"] for r in filas}),
        "sha256_csv": sha256(salida),
        "generado": dt.datetime.now().isoformat(timespec="seconds"),
    }
    salida.with_suffix(".json").write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"{len(filas)} puntos kilométricos de {meta['carreteras']} carreteras -> {salida.relative_to(RAIZ)} "
          f"({salida.stat().st_size / 1024:.0f} KB); descartados {descartados} portales/vías de servicio, "
          f"{sin_dato} sin carretera o pk")


if __name__ == "__main__":
    main()
