"""Funciones comunes de los scripts de preprocesado (T3.1)."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
R_TIERRA = 6371000.0  # radio medio de la Tierra (m)


def config() -> dict:
    with open(RAIZ / "config" / "config.json", encoding="utf-8") as f:
        return json.load(f)


def ruta(rel) -> Path:
    """Ruta relativa a la carpeta del proyecto."""
    return RAIZ / rel


def sha256(fichero: Path) -> str:
    h = hashlib.sha256()
    with open(fichero, "rb") as f:
        for bloque in iter(lambda: f.read(1 << 20), b""):
            h.update(bloque)
    return h.hexdigest()


def haversine(lat1, lon1, lat2, lon2):
    """Distancia en metros sobre la esfera (escalares o arrays de numpy)."""
    import numpy as np
    rad = np.pi / 180.0
    dlat = (lat2 - lat1) * rad
    dlon = (lon2 - lon1) * rad
    a = np.sin(dlat / 2) ** 2 + np.cos(lat1 * rad) * np.cos(lat2 * rad) * np.sin(dlon / 2) ** 2
    return 2 * R_TIERRA * np.arcsin(np.sqrt(a))


def normalizar_carretera(s) -> str:
    """'n-340a ' -> 'N-340A': mismo formato para la DGT, el IGN y el 'ref' de OSM."""
    return str(s or "").upper().replace(" ", "").strip()


class BuscadorVertices:
    """Vértice más cercano a un punto, entre un subconjunto de vértices.

    Proyecta latitud y longitud a metros sobre un plano tangente en el centro
    de la región (error < 0,1 % a la escala de Murcia) y usa un árbol k-d de
    scipy. Es solo preprocesado: no forma parte de los algoritmos del tema.
    """

    LAT0 = 38.0  # centro aproximado de la Región de Murcia

    def __init__(self, ids, lats, lons):
        import numpy as np
        from scipy.spatial import cKDTree
        self.ids = np.asarray(ids)
        self._arbol = cKDTree(self._xy(np.asarray(lats), np.asarray(lons)))

    def _xy(self, lat, lon):
        import numpy as np
        k = np.pi / 180.0 * R_TIERRA
        return np.column_stack([lon * k * np.cos(self.LAT0 * np.pi / 180.0), lat * k])

    def cercano(self, lat, lon):
        """Devuelve (id del vértice, distancia en metros)."""
        import numpy as np
        d, i = self._arbol.query(self._xy(np.atleast_1d(lat), np.atleast_1d(lon)))
        return int(self.ids[i[0]]), float(d[0])


def leer_grafo_procesado():
    """nodos.csv + arcos.csv + nodos_cfc.csv (salida del programa C++ 'cfc')."""
    import pandas as pd
    p = ruta("data/processed")
    cfc_f = p / "nodos_cfc.csv"
    if not cfc_f.exists():
        raise SystemExit("Falta data/processed/nodos_cfc.csv: ejecuta antes 'aedgrafos cfc'.")
    nodos = pd.read_csv(p / "nodos.csv")
    arcos = pd.read_csv(p / "arcos.csv", keep_default_na=False, dtype={"ref": str})
    cfc = pd.read_csv(cfc_f)
    nodos["principal"] = cfc.sort_values("nodo").en_principal.values == 1
    return nodos, arcos


def limpiar_texto(s) -> str:
    """Quita comas, comillas y saltos de línea: los CSV que lee el C++ no usan comillas."""
    return " ".join(str(s or "").replace(",", " ").replace('"', " ").replace(";", " ").split())
