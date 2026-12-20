"""Lectura de los puntos kilométricos (PK) de la Red de Transporte del IGN.

El Centro de Descargas del CNIG distribuye la Red de Transporte por provincias,
normalmente como .zip con shapefiles (también puede venir en GeoPackage). Este
módulo acepta cualquiera de los tres formatos dejados en data/raw/ign/:

  *.zip   se descomprime en data/raw/ign/_extraido/ (solo la primera vez)
  *.shp   shapefile (con su .dbf, .shx y .prj)
  *.gpkg  GeoPackage

Busca automáticamente la capa de puntos que tiene el número de PK y la
carretera. En el modelo del IGN el número de PK está en el campo 'numero' y,
según la versión, el nombre de la carretera puede no estar en la capa de puntos:
en ese caso se obtiene uniéndola por 'id_tramo' (o 'id_vial') con la capa de
tramos que sí lo tiene.

Si la detección automática falla, se pueden fijar las capas y columnas en
config/config.json -> ign_pk (claves capa, col_pk, col_via, col_id, capa_vias,
col_id_vias, col_via_vias). Para ver qué capas y columnas hay:

    python scripts/lector_pk_ign.py --inspeccionar
"""
from __future__ import annotations

import argparse
import sqlite3
import struct
import zipfile
from pathlib import Path

COL_PK = ["numero", "pk", "km", "pk_num", "num_pk", "numpk"]
COL_VIA = ["nombre_via", "nom_via", "nomvia", "carretera", "matricula", "rotulo", "ref", "cod_via",
           "denominacion", "nombre_car", "nombre", "via"]
# Capas de otros modos de transporte que también tienen PK (no son carreteras)
NO_VIARIAS = ("ffcc", "aere", "aerea", "mar", "navegable", "intermodal")
COL_ID = ["id_tramo", "idtramo", "id_vial", "idvial", "id_via"]
PALABRAS_PK = ("ppkk", "portalpk", "puntokm", "pk")


# -----------------------------------------------------------------------------
# Capas: una interfaz común para shapefile y GeoPackage
# -----------------------------------------------------------------------------
class Capa:
    def __init__(self, nombre, campos, es_punto, origen):
        self.nombre = nombre
        self.campos = campos            # nombres tal cual
        self.es_punto = es_punto
        self.origen = origen

    def col(self, candidatos, fijada=None):
        low = {c.lower(): c for c in self.campos}
        if fijada:
            return low.get(fijada.lower())
        return next((low[c] for c in candidatos if c in low), None)


class CapaShp(Capa):
    def __init__(self, ruta: Path):
        import shapefile
        self.ruta = ruta
        self.cod = "utf-8"
        r = self._abrir()
        campos = [f[0] for f in r.fields[1:]]
        es_punto = r.shapeType in (1, 11, 21)
        r.close()
        super().__init__(ruta.stem, campos, es_punto, str(ruta))

    def _abrir(self):
        import shapefile
        return shapefile.Reader(str(self.ruta), encoding=self.cod)

    def _transformador(self):
        prj = self.ruta.with_suffix(".prj")
        if not prj.exists():
            return None
        from pyproj import CRS, Transformer
        crs = CRS.from_wkt(prj.read_text(errors="ignore"))
        if crs.to_epsg() in (4326, 4258):
            return None
        return Transformer.from_crs(crs, 4326, always_xy=True).transform

    def registros(self, campos):
        for cod in ("utf-8", "latin-1"):
            self.cod = cod
            try:
                r = self._abrir()
                filas = [{c: rec.as_dict()[c] for c in campos} for rec in r.iterRecords(fields=campos)]
                r.close()
                return filas
            except UnicodeDecodeError:
                continue
        raise RuntimeError(f"no se puede leer {self.ruta}")

    def puntos(self, campos):
        tr = self._transformador()
        r = self._abrir()
        for sr in r.iterShapeRecords(fields=campos):
            if not sr.shape.points:
                continue
            x, y = sr.shape.points[0][:2]
            if tr:
                x, y = tr(x, y)
            d = sr.record.as_dict()
            yield {c: d[c] for c in campos}, y, x
        r.close()


class CapaGpkg(Capa):
    def __init__(self, ruta: Path, tabla: str, geom: str | None, srs: int | None, campos, es_punto):
        self.ruta, self.tabla, self.geom, self.srs = ruta, tabla, geom, srs
        super().__init__(tabla, campos, es_punto, f"{ruta}:{tabla}")

    def registros(self, campos):
        con = sqlite3.connect(self.ruta)
        sel = ", ".join(f'"{c}"' for c in campos)
        filas = [dict(zip(campos, r)) for r in con.execute(f'SELECT {sel} FROM "{self.tabla}"')]
        con.close()
        return filas

    def puntos(self, campos):
        tr = None
        if self.srs not in (None, 4326, 4258, 4230):
            from pyproj import Transformer
            tr = Transformer.from_crs(self.srs, 4326, always_xy=True).transform
        con = sqlite3.connect(self.ruta)
        sel = ", ".join(f'"{c}"' for c in campos)
        for fila in con.execute(f'SELECT {sel}, "{self.geom}" FROM "{self.tabla}"'):
            blob = fila[-1]
            if blob is None:
                continue
            env = {0: 0, 1: 32, 2: 48, 3: 48, 4: 64}.get((blob[3] >> 1) & 7, 0)
            wkb = blob[8 + env:]
            orden = "<" if wkb[0] == 1 else ">"
            if struct.unpack(orden + "I", wkb[1:5])[0] % 1000 != 1:
                continue
            x, y = struct.unpack(orden + "dd", wkb[5:21])
            if tr:
                x, y = tr(x, y)
            yield dict(zip(campos, fila[:-1])), y, x
        con.close()


def capas_gpkg(ruta: Path):
    con = sqlite3.connect(ruta)
    tablas = [r[0] for r in con.execute("SELECT table_name FROM gpkg_contents")]
    geoms = {t: (g, s, tp) for t, g, s, tp in con.execute(
        "SELECT table_name, column_name, srs_id, geometry_type_name FROM gpkg_geometry_columns")}
    out = []
    for t in tablas:
        campos = [r[1] for r in con.execute(f'PRAGMA table_info("{t}")')]
        g, s, tp = geoms.get(t, (None, None, ""))
        campos = [c for c in campos if c != g]
        out.append(CapaGpkg(ruta, t, g, s, campos, str(tp).upper() in ("POINT", "MULTIPOINT")))
    con.close()
    return out


def todas_las_capas(carpeta: Path):
    for z in sorted(carpeta.glob("*.zip")):
        destino = carpeta / "_extraido" / z.stem
        if not destino.exists():
            print(f"  descomprimiendo {z.name}")
            with zipfile.ZipFile(z) as f:
                f.extractall(destino)
            for interior in sorted(destino.rglob("*.zip")):   # zip dentro de zip
                with zipfile.ZipFile(interior) as f:
                    f.extractall(interior.with_suffix(""))
    capas = []
    for shp in sorted(carpeta.rglob("*.shp")):
        try:
            capas.append(CapaShp(shp))
        except Exception as e:  # noqa: BLE001
            print(f"  (no se puede abrir {shp.name}: {e})")
    for gp in sorted(carpeta.rglob("*.gpkg")):
        capas.extend(capas_gpkg(gp))
    return capas


# -----------------------------------------------------------------------------
def leer_csv_pk(fichero: Path):
    """Lee el extracto generado por extraer_pk_ign.py (carretera,pk,sentido,lat,lon,fuente)."""
    import csv
    with open(fichero, encoding="utf-8", newline="") as fh:
        return [(r["carretera"], r["pk"], float(r["lat"]), float(r["lon"])) for r in csv.DictReader(fh)]


def leer_puntos_km(carpeta: Path, conf: dict):
    """Devuelve una lista de (carretera, pk, lat, lon) y una descripción, o ([], None).
    Si existe el extracto CSV (pk_ign_murcia.csv) se usa ese; si no, se lee el zip original."""
    if not carpeta.exists():
        return [], None
    extracto = carpeta / Path(conf.get("fichero_pk", "pk_ign_murcia.csv")).name
    if extracto.exists():
        pts = leer_csv_pk(extracto)
        desc = f"IGN (extracto {extracto.name})"
        print(f"  {desc}: {len(pts)} puntos")
        return pts, desc
    capas = todas_las_capas(carpeta)
    if not capas:
        return [], None

    # 1) Capa de PK: de puntos, con columna de número de PK
    if conf.get("capa"):
        cand = [c for c in capas if c.nombre.lower() == conf["capa"].lower()]
    else:
        cand = [c for c in capas if c.es_punto and c.col(COL_PK)
                and not any(x in c.origen.lower().rsplit("/", 1)[-1] for x in NO_VIARIAS)]
        # Preferencia: capa que trae la carretera directamente, luego por el nombre de la capa
        cand.sort(key=lambda c: (c.col(COL_VIA) is None,
                                 not any(p in c.nombre.lower() for p in PALABRAS_PK), c.nombre))
    if not cand:
        print("  IGN: ninguna capa de puntos con número de PK (usa --inspeccionar)")
        return [], None
    capa = cand[0]
    c_pk = capa.col(COL_PK, conf.get("col_pk"))
    c_via = capa.col(COL_VIA, conf.get("col_via"))
    c_id = capa.col(COL_ID, conf.get("col_id"))
    c_tipo = next((c for c in capa.campos if c.lower().startswith("tipo")), None)

    # 2) Nombre de carretera: en la propia capa o uniendo por id con otra capa
    nombre_por_id = {}
    if not c_via:
        if not c_id:
            print(f"  IGN: la capa {capa.nombre} no tiene carretera ni id de tramo (usa --inspeccionar)")
            return [], None
        if conf.get("capa_vias"):
            otras = [c for c in capas if c.nombre.lower() == conf["capa_vias"].lower()]
        else:
            otras = [c for c in capas if c is not capa and c.col(COL_ID) and c.col(COL_VIA)]
            otras.sort(key=lambda c: ("tramo" not in c.nombre.lower(), c.nombre))
        if not otras:
            print(f"  IGN: no encuentro la capa con el nombre de la carretera para unir por {c_id}")
            return [], None
        vias = otras[0]
        v_id = vias.col(COL_ID, conf.get("col_id_vias"))
        v_via = vias.col(COL_VIA, conf.get("col_via_vias"))
        for fila in vias.registros([v_id, v_via]):
            if fila[v_via] not in (None, ""):
                nombre_por_id[str(fila[v_id])] = fila[v_via]
        print(f"  IGN: carretera tomada de '{vias.nombre}' (unión {c_id} -> {v_id}.{v_via}, "
              f"{len(nombre_por_id)} ids)")

    campos = [c for c in (c_pk, c_via, c_id, c_tipo) if c]
    salida, descartados = [], 0
    for fila, lat, lon in capa.puntos(campos):
        if c_tipo is not None:
            t = str(fila[c_tipo]).strip()
            if t in ("1", "3"):          # 1 = portal, 3 = PK de vía de servicio
                descartados += 1
                continue
        via = fila[c_via] if c_via else nombre_por_id.get(str(fila[c_id]))
        if via in (None, ""):
            continue
        salida.append((via, fila[c_pk], lat, lon))
    desc = f"IGN ({capa.origen}; pk='{c_pk}', carretera='{c_via or 'unión por ' + str(c_id)}')"
    print(f"  {desc}: {len(salida)} puntos" + (f", {descartados} portales/vías de servicio descartados"
                                                 if descartados else ""))
    return salida, desc


def main() -> None:
    from comun import config, ruta
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--inspeccionar", action="store_true", help="listar capas y columnas")
    ap.add_argument("--carpeta", default=None)
    args = ap.parse_args()
    cfg = config()
    carpeta = ruta(args.carpeta or cfg["ign_pk"]["carpeta"])
    if args.inspeccionar:
        for c in todas_las_capas(carpeta):
            print(f"[{'puntos' if c.es_punto else 'otra '}] {c.origen}\n    columnas: {', '.join(c.campos)}")
    else:
        pts, desc = leer_puntos_km(carpeta, cfg["ign_pk"])
        print(desc, len(pts))
        for p in pts[:10]:
            print("   ", p)


if __name__ == "__main__":
    main()
