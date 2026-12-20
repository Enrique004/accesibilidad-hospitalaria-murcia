"""T3.1 (paso 1) — De OpenStreetMap al grafo de la red viaria.

Lee el extracto de OSM de la Región de Murcia y genera en data/processed/:

  nodos.csv            id,lat,lon,osm_id
                       Vértices del grafo: cruces y extremos de vía.
  arcos.csv            origen,destino,longitud_m,velocidad_kmh,tiempo_s,clase,tramo,ref,velocidad_supuesta
                       Un arco por sentido de circulación. 'tramo' identifica el
                       tramo físico (los dos sentidos de una calle comparten tramo).
  hospitales_osm.csv   Hospitales que aparecen en OSM (para el paso 2).
  municipios_osm.csv   Centro de cada municipio con su código INE.
  grafo_resumen.json   Cifras del grafo para la memoria.

Modelo (T1.2 y T2.2 de la memoria):
  - Vértice: nodo de OSM que es extremo de una vía o que comparten dos o más
    vías (un cruce). Los nodos intermedios solo dan forma a la vía: su
    longitud se suma al tramo.
  - Arco: sentido de circulación de un tramo entre dos vértices. Una vía de
    doble sentido da dos arcos; una de sentido único, uno.
  - Peso: tiempo en segundos = longitud / velocidad. La velocidad es la
    'maxspeed' de OSM si existe y es válida; si no, la de config.json según el
    tipo de vía.
  - Se descartan los tramos de longitud 0 (nodos duplicados), porque Dijkstra
    exige pesos positivos (diapositiva 53).

Uso:  python scripts/01_grafo_osm.py
"""
from __future__ import annotations

import csv
import json
import re
from collections import Counter, defaultdict

import numpy as np
import osmium

from comun import config, haversine, limpiar_texto, ruta

SI = {"yes", "true", "1"}


def leer_maxspeed(valor, rango):
    """'50', '50 mph', 'ES:urban' -> km/h, o None si no es válida."""
    if not valor:
        return None
    v = valor.strip().lower()
    if v == "es:urban":
        return 50.0
    if v == "es:zone30":
        return 30.0
    m = re.match(r"^(\d+(?:\.\d+)?)\s*(mph)?$", v)
    if not m:
        return None
    x = float(m.group(1)) * (1.609 if m.group(2) else 1.0)
    return x if rango[0] <= x <= rango[1] else None


def sentido(tags, tipo):
    """1 = solo en el sentido en que está dibujada la vía; -1 = solo en el contrario; 0 = doble sentido."""
    ow = (tags.get("oneway") or "").lower()
    if ow in SI:
        return 1
    if ow == "-1":
        return -1
    if ow == "no":
        return 0
    if tipo in ("motorway", "motorway_link") or tags.get("junction") in ("roundabout", "circular"):
        return 1
    return 0


class LectorLimites(osmium.SimpleHandler):
    """Pasada 1: municipios (límites administrativos de nivel 8) y su nodo de centro."""

    def __init__(self):
        super().__init__()
        self.centros = {}   # id del nodo centro -> (ine, nombre)

    def relation(self, r):
        t = r.tags
        if t.get("boundary") != "administrative" or t.get("admin_level") != "8":
            return
        ine = t.get("ine:municipio") or t.get("ref:ine") or ""
        if not ine:
            return
        for m in r.members:
            if m.type == "n" and m.role == "admin_centre":
                self.centros[m.ref] = (ine, t.get("name", ""))


class LectorRed(osmium.SimpleHandler):
    """Pasada 2: vías para coches, hospitales y centros de municipio."""

    def __init__(self, cfg, centros):
        super().__init__()
        self.tipos = {k: v for k, v in cfg["vias"].items() if not k.startswith("_")}
        self.rango = cfg["maxspeed_valida_kmh"]
        self.centros = centros
        self.vias = []
        self.usos = defaultdict(int)
        self.hospitales = []
        self.municipios = {}
        self.vel_osm = 0
        self.vel_defecto = 0

    def node(self, n):
        if not n.location.valid():
            return
        t = n.tags
        if t.get("amenity") == "hospital" or t.get("healthcare") == "hospital":
            self.hospitales.append(("n", n.id, t.get("name", ""), n.location.lat, n.location.lon, t.get("emergency", "")))
        if n.id in self.centros:
            ine, nombre = self.centros[n.id]
            self.municipios[ine] = (nombre, n.location.lat, n.location.lon)

    def way(self, w):
        t = w.tags
        tipo = t.get("highway")
        if tipo not in self.tipos or t.get("area") == "yes":
            return
        acceso = t.get("access", "")
        motor = t.get("motor_vehicle", t.get("motorcar", ""))
        if (acceso in ("no", "private") and motor not in ("yes", "designated")) or motor in ("no", "private"):
            return
        ids, lats, lons = [], [], []
        for nd in w.nodes:
            if nd.location.valid():
                ids.append(nd.ref)
                lats.append(nd.location.lat)
                lons.append(nd.location.lon)
        if len(ids) < 2:
            return
        vel_defecto, clase = self.tipos[tipo]
        vel = leer_maxspeed(t.get("maxspeed"), self.rango)
        supuesta = vel is None          # sin 'maxspeed': velocidad supuesta de config.json
        if supuesta:
            vel = float(vel_defecto)
            self.vel_defecto += 1
        else:
            self.vel_osm += 1
        self.vias.append((ids, lats, lons, vel, clase, sentido(t, tipo), limpiar_texto(t.get("ref", "")),
                          int(supuesta)))
        for i in ids:
            self.usos[i] += 1
        self.usos[ids[0]] += 1          # los extremos de una vía siempre son vértices
        self.usos[ids[-1]] += 1

    def area(self, a):
        t = a.tags
        if not (t.get("amenity") == "hospital" or t.get("healthcare") == "hospital"):
            return
        lat = lon = 0.0
        k = 0
        for anillo in a.outer_rings():
            for nd in anillo:
                if nd.location.valid():
                    lat += nd.location.lat
                    lon += nd.location.lon
                    k += 1
        if k:
            self.hospitales.append(("w" if a.from_way() else "r", a.orig_id(), t.get("name", ""),
                                    lat / k, lon / k, t.get("emergency", "")))


def main() -> None:
    cfg = config()
    entrada = ruta(cfg["osm"]["fichero"])
    salida = ruta("data/processed")
    salida.mkdir(parents=True, exist_ok=True)

    print(f"Pasada 1 (municipios): {entrada.name}")
    lim = LectorLimites()
    lim.apply_file(str(entrada))

    print("Pasada 2 (vías, hospitales)")
    lec = LectorRed(cfg, lim.centros)
    lec.apply_file(str(entrada), locations=True, idx="flex_mem")

    # Partir cada vía en tramos entre vértices
    indice = {}
    nodos = []

    def vertice(osm_id, lat, lon):
        v = indice.get(osm_id)
        if v is None:
            v = len(nodos)
            indice[osm_id] = v
            nodos.append((lat, lon, osm_id))
        return v

    arcos = []
    tramo = 0
    descartados = Counter()
    for ids, lats, lons, vel, clase, sent, ref, supuesta in lec.vias:
        la, lo = np.asarray(lats), np.asarray(lons)
        pasos = haversine(la[:-1], lo[:-1], la[1:], lo[1:])
        inicio, longitud = 0, 0.0
        for i in range(1, len(ids)):
            longitud += float(pasos[i - 1])
            if lec.usos[ids[i]] >= 2 or i == len(ids) - 1:
                a = vertice(ids[inicio], lats[inicio], lons[inicio])
                b = vertice(ids[i], lats[i], lons[i])
                if a == b:
                    descartados["lazo (empieza y acaba en el mismo vértice)"] += 1
                elif longitud <= 0:
                    descartados["longitud 0"] += 1
                else:
                    tiempo = longitud / (vel / 3.6)
                    if sent >= 0:
                        arcos.append((a, b, longitud, vel, tiempo, clase, tramo, ref, supuesta))
                    if sent <= 0:
                        arcos.append((b, a, longitud, vel, tiempo, clase, tramo, ref, supuesta))
                    tramo += 1
                inicio, longitud = i, 0.0

    with open(salida / "nodos.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["id", "lat", "lon", "osm_id"])
        for i, (lat, lon, oid) in enumerate(nodos):
            w.writerow([i, f"{lat:.7f}", f"{lon:.7f}", oid])
    with open(salida / "arcos.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["origen", "destino", "longitud_m", "velocidad_kmh", "tiempo_s", "clase", "tramo", "ref",
                    "velocidad_supuesta"])
        for a, b, lon_m, vel, t, clase, tr, ref, sup in arcos:
            w.writerow([a, b, f"{lon_m:.2f}", f"{vel:g}", f"{t:.3f}", clase, tr, ref, sup])
    with open(salida / "hospitales_osm.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["osm_tipo", "osm_id", "nombre", "lat", "lon", "emergency"])
        for tipo, oid, nombre, lat, lon, em in sorted(lec.hospitales, key=lambda h: (h[0], h[1])):
            w.writerow([tipo, oid, limpiar_texto(nombre), f"{lat:.7f}", f"{lon:.7f}", em])
    with open(salida / "municipios_osm.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["ine", "nombre", "lat", "lon"])
        for ine, (nombre, lat, lon) in sorted(lec.municipios.items()):
            w.writerow([ine, limpiar_texto(nombre), f"{lat:.7f}", f"{lon:.7f}"])

    n, a = len(nodos), len(arcos)
    resumen = {
        "fuente": entrada.name,
        "vias_para_coches": len(lec.vias),
        "vias_con_maxspeed_de_osm": lec.vel_osm,
        "vias_con_velocidad_por_defecto": lec.vel_defecto,
        "vertices_n": n,
        "arcos_a": a,
        "tramos": tramo,
        "tramos_descartados": dict(descartados),
        "grado_medio_salida": round(a / n, 3),
        "a_entre_n_cuadrado": a / n ** 2,
        "hospitales_osm": len(lec.hospitales),
        "municipios_con_centro": len(lec.municipios),
    }
    (salida / "grafo_resumen.json").write_text(json.dumps(resumen, indent=2, ensure_ascii=False), encoding="utf-8")
    print(json.dumps(resumen, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
