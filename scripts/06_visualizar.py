"""T3.3 — Visualización y análisis de los resultados.

Lee los ficheros que escribe el programa C++ (carpeta resultados/) y genera:

  resultados/figuras/       figuras PNG para la memoria
  resultados/figuras/mapa_interactivo.html   mapa para explorar en el navegador
  resultados/analisis/      tablas con la estadística descriptiva de cada pregunta

El análisis es solo descriptivo (decisión de T3.3): mediana, percentil 90
(P90, por el método del rango más cercano, igual que el programa C++), máximo y porcentajes por encima de 20 y 30 minutos, comparados entre
grupos. Para H5 se usan razones de crecimiento: al duplicar n, el tiempo se
multiplica por unos 2 si el algoritmo es casi lineal y por unos 4 si es
cuadrático.

Figuras (pregunta o hipótesis de la memoria que ilustra cada una):
  fig01_mapa_tiempos.png           P1, H1   tiempo de cada accidente al hospital más cercano
  fig02_distribucion_tiempos.png   P1       cuántos accidentes hay en cada franja de tiempo
  fig03_tiempos_por_gravedad.png   P2, H2   tiempos según la gravedad
  fig04_tiempos_por_hospital.png   P2, H1   tiempos según el hospital (área de salud) asignado
  fig05_mapa_vulnerabilidad.png    P3, H3   puentes y cruces cuyo corte deja accidentes sin hospital
  fig06_cortes.png                 P4 (E3)  minutos extra al cortar los tramos más usados
  fig07_cierres.png                P4, H4   minutos extra al cerrar cada hospital
  fig08_escalabilidad.png          P5, H5   tiempo de ejecución frente a n
  fig09_sensibilidad.png           E6       efecto de variar un 20 % las velocidades supuestas
  fig10_floyd.png                  P5 (E7)  Floyd frente a n × Dijkstra
  fig11_tiempos_municipios.png     E7       tiempo de cada centro municipal a los otros 44 (red F2)

Uso:  python scripts/06_visualizar.py
      (después de ejecutar las órdenes de aedgrafos; omite lo que no encuentre)
"""
from __future__ import annotations

import json

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
import pandas as pd  # noqa: E402
from matplotlib.collections import LineCollection  # noqa: E402

from comun import ruta  # noqa: E402

# Nota: las series de pandas se pasan a matplotlib como arrays de numpy (.to_numpy()), porque
# algunas combinaciones de versiones (matplotlib 3.5 con pandas 2) no aceptan series en plot().

RES = ruta("resultados")
PROC = ruta("data/processed")
FIG = RES / "figuras"
ANA = RES / "analisis"

# Colores (paleta categórica de referencia, en orden fijo) y estilo común
AZUL, NARANJA, AQUA, AMARILLO, MAGENTA = "#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac"
GRIS_RED, TEXTO, TEXTO_2 = "#c8c8c8", "#191919", "#666666"
SECUENCIAL = ["#b6d5f8", "#6aabf1", "#2370cd", "#0f4a96", "#08203f"]  # azul claro -> oscuro
GRAVEDAD = {1: "Con fallecidos", 2: "Con hospitalizados", 3: "Solo leves"}
# Diagramas de caja horizontales (el nombre del parámetro cambió en matplotlib 3.10)
HORIZONTAL = ({"orientation": "horizontal"}
              if tuple(int(x) for x in matplotlib.__version__.split(".")[:2]) >= (3, 10) else {"vert": False})

plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 9, "axes.titlesize": 11, "axes.titleweight": "bold",
    "axes.edgecolor": "#bbbbbb", "axes.labelcolor": TEXTO, "xtick.color": TEXTO_2, "ytick.color": TEXTO_2,
    "axes.spines.top": False, "axes.spines.right": False, "axes.grid": True, "grid.color": "#ececec",
    "grid.linewidth": 0.6, "axes.axisbelow": True, "figure.dpi": 150, "savefig.bbox": "tight",
})


def miles(x: int) -> str:
    """14812 -> '14.812'"""
    return f"{x:,}".replace(",", ".")


def existe(*ficheros) -> bool:
    falta = [f for f in ficheros if not f.exists()]
    for f in falta:
        print(f"  (omitido: falta {f.relative_to(ruta('.'))})")
    return not falta


def guardar(fig, nombre: str) -> None:
    fig.savefig(FIG / nombre)
    plt.close(fig)
    print(f"  {nombre}")


def percentil(valores, p: float) -> float:
    """Igual que percentil() del programa C++ (utilidades.cpp): se ordenan los
    valores y se toma el de la posición p·(N-1), redondeada. Así las tablas y
    figuras coinciden exactamente con la salida de aedgrafos."""
    v = np.sort(np.asarray(valores, dtype=float))
    return float(v[int(np.floor(p * (len(v) - 1) + 0.5))]) if len(v) else float("nan")


def resumen(minutos: pd.Series) -> dict:
    """Estadística descriptiva de una serie de tiempos en minutos."""
    m = minutos.dropna()
    return {"accidentes": len(m), "mediana_min": round(percentil(m, 0.5), 2),
            "p90_min": round(percentil(m, 0.9), 2), "max_min": round(m.max(), 2),
            "media_min": round(m.mean(), 2), "pct_mas_de_20_min": round(100 * (m > 20).mean(), 1),
            "pct_mas_de_30_min": round(100 * (m > 30).mean(), 1)}


def red_de_fondo(ax, nodos, arcos, clase_max=3) -> None:
    """Dibuja las vías principales (un segmento recto por tramo)."""
    a = arcos[arcos.clase <= clase_max].drop_duplicates("tramo")
    seg = np.stack([nodos.loc[a.origen, ["lon", "lat"]].to_numpy(), nodos.loc[a.destino, ["lon", "lat"]].to_numpy()], 1)
    ax.add_collection(LineCollection(seg, colors=GRIS_RED, linewidths=0.35, zorder=1))
    ax.set_aspect(1 / np.cos(np.radians(38.0)))
    ax.set_xlim(nodos.lon.quantile(0.001) - 0.05, nodos.lon.quantile(0.999) + 0.05)
    ax.set_ylim(nodos.lat.quantile(0.001) - 0.05, nodos.lat.quantile(0.999) + 0.05)
    ax.grid(False)
    ax.set_xticks([]), ax.set_yticks([])
    for lado in ax.spines.values():
        lado.set_visible(False)


def main() -> None:
    FIG.mkdir(parents=True, exist_ok=True)
    ANA.mkdir(parents=True, exist_ok=True)
    print("Figuras y tablas:")

    nodos = pd.read_csv(PROC / "nodos.csv").set_index("id")
    arcos = pd.read_csv(PROC / "arcos.csv", keep_default_na=False, dtype={"ref": str})
    hosp = pd.read_csv(PROC / "hospitales.csv")
    acc_pos = pd.read_csv(PROC / "accidentes.csv", dtype={"id": str})

    # ------------------------------------------------------------------ E1: P1, P2, H1, H2
    acc = None
    if existe(RES / "accidentes_tiempos.csv"):
        acc = pd.read_csv(RES / "accidentes_tiempos.csv", dtype={"id": str}).merge(
            acc_pos[["id", "lat", "lon"]], on="id", how="left")

        pd.DataFrame([resumen(acc.tiempo_min)]).to_csv(ANA / "p1_resumen.csv", index=False)
        filas = [{"gravedad": GRAVEDAD[g], **resumen(acc.tiempo_min[acc.gravedad == g])} for g in (1, 2, 3)]
        pd.DataFrame(filas + [{"gravedad": "Todos", **resumen(acc.tiempo_min)}]).to_csv(
            ANA / "p2_h2_por_gravedad.csv", index=False)
        filas = [{"area": int(h.area), "hospital": h.nombre, **resumen(acc.tiempo_min[acc.hospital == h.nombre])}
                 for h in hosp.itertuples()]
        por_hospital = pd.DataFrame(filas).sort_values("mediana_min", ascending=False)
        por_hospital.to_csv(ANA / "p2_h1_por_hospital.csv", index=False)

        # fig01: mapa de tiempos
        fig, ax = plt.subplots(figsize=(7.5, 7.5))
        red_de_fondo(ax, nodos, arcos)
        orden = acc.sort_values("tiempo_min")
        cortes_min = [0, 10, 15, 20, 30, 1e9]
        etiquetas = ["< 10 min", "10–15 min", "15–20 min", "20–30 min", "> 30 min"]
        for (lo, hi), color, et in zip(zip(cortes_min[:-1], cortes_min[1:]), SECUENCIAL, etiquetas):
            s = orden[(orden.tiempo_min >= lo) & (orden.tiempo_min < hi)]
            ax.scatter(s.lon, s.lat, s=10, color=color, edgecolors="white", linewidths=0.3, zorder=3,
                       label=f"{et} ({len(s)})")
        hv = nodos.loc[hosp.vertice]
        ax.scatter(hv.lon, hv.lat, s=70, marker="P", color=NARANJA, edgecolors="white", linewidths=0.8, zorder=4,
                   label="Hospital de referencia")
        ax.legend(loc="center left", bbox_to_anchor=(1.0, 0.5), frameon=False, title="Tiempo al hospital más cercano",
                  title_fontsize=9)
        ax.set_title("Tiempo desde cada accidente interurbano (2024) al hospital más cercano")
        guardar(fig, "fig01_mapa_tiempos.png")

        # fig02: distribución de tiempos
        fig, ax = plt.subplots(figsize=(7.5, 3.6))
        ax.hist(acc.tiempo_min, bins=np.arange(0, acc.tiempo_min.max() + 2, 2), color=AZUL, edgecolor="white",
                linewidth=1.0)
        for lim in (20, 30):
            pct = 100 * (acc.tiempo_min > lim).mean()
            ax.axvline(lim, color=TEXTO_2, linewidth=1, linestyle="--")
            ax.text(lim + 0.4, ax.get_ylim()[1] * 0.92, f"{pct:.1f} % por encima\nde {lim} min", color=TEXTO_2,
                    fontsize=8, va="top")
        med = percentil(acc.tiempo_min, 0.5)
        ax.axvline(med, color=TEXTO, linewidth=1)
        ax.text(med + 0.4, ax.get_ylim()[1] * 0.55, f"Mediana\n{med:.1f} min", fontsize=8, color=TEXTO)
        ax.set_xlabel("Minutos hasta el hospital más cercano")
        ax.set_ylabel("Accidentes")
        ax.set_title(f"Distribución del tiempo de acceso ({len(acc)} accidentes interurbanos)")
        guardar(fig, "fig02_distribucion_tiempos.png")

        # fig03: por gravedad
        fig, ax = plt.subplots(figsize=(7.5, 3.4))
        datos = [acc.tiempo_min[acc.gravedad == g] for g in (1, 2, 3)]
        ax.boxplot(datos, **HORIZONTAL, widths=0.5, showfliers=True, patch_artist=True,
                   usermedians=[percentil(d, 0.5) for d in datos],
                   boxprops=dict(facecolor="#cce3fd", edgecolor=AZUL), medianprops=dict(color=TEXTO, linewidth=1.5),
                   whiskerprops=dict(color=AZUL), capprops=dict(color=AZUL),
                   flierprops=dict(marker="o", markersize=3, markerfacecolor=AZUL, markeredgecolor="none"))
        ax.set_yticks([1, 2, 3], [f"{GRAVEDAD[g]}\n({len(d)})" for g, d in zip((1, 2, 3), datos)])
        for i, d in enumerate(datos, start=1):
            ax.text(percentil(d, 0.5), i + 0.33, f"{percentil(d, 0.5):.1f}", ha="center", fontsize=8, color=TEXTO)
        ax.set_xlabel("Minutos hasta el hospital más cercano (caja: del 25 % al 75 %; línea: mediana)")
        ax.set_title("Tiempo de acceso según la gravedad del accidente")
        guardar(fig, "fig03_tiempos_por_gravedad.png")

        # fig04: por hospital asignado
        fig, ax = plt.subplots(figsize=(7.5, 4.8))
        ordenh = por_hospital.sort_values("mediana_min").hospital.tolist()
        datos = [acc.tiempo_min[acc.hospital == n] for n in ordenh]
        ax.boxplot(datos, **HORIZONTAL, widths=0.55, patch_artist=True,
                   usermedians=[percentil(d, 0.5) for d in datos],
                   boxprops=dict(facecolor="#cce3fd", edgecolor=AZUL), medianprops=dict(color=TEXTO, linewidth=1.5),
                   whiskerprops=dict(color=AZUL), capprops=dict(color=AZUL),
                   flierprops=dict(marker="o", markersize=3, markerfacecolor=AZUL, markeredgecolor="none"))
        area = dict(zip(hosp.nombre, hosp.area))
        ax.set_yticks(range(1, len(ordenh) + 1), [f"Área {area[n]} · {n} ({len(d)})" for n, d in zip(ordenh, datos)])
        ax.axvline(20, color=TEXTO_2, linewidth=1, linestyle="--")
        ax.set_xlabel("Minutos hasta el hospital más cercano")
        ax.set_title("Tiempo de acceso según el hospital asignado (área de salud)")
        guardar(fig, "fig04_tiempos_por_hospital.png")

    # ------------------------------------------------------------------ E2: P3, H3
    puentes = artic = None
    if existe(RES / "puentes.csv", RES / "puntos_articulacion.csv"):
        puentes = pd.read_csv(RES / "puentes.csv")
        artic = pd.read_csv(RES / "puntos_articulacion.csv")
        crit_p = puentes[puentes.accidentes_sin_hospital > 0].sort_values("accidentes_sin_hospital", ascending=False)
        crit_a = artic[artic.accidentes_sin_hospital > 0].sort_values("accidentes_sin_hospital", ascending=False)
        ref_tramo = arcos.drop_duplicates("tramo").set_index("tramo")[["ref", "clase"]]
        t = crit_p.join(ref_tramo, on="tramo")
        t["lat"], t["lon"] = nodos.loc[t.w, "lat"].values, nodos.loc[t.w, "lon"].values
        t.to_csv(ANA / "p3_h3_puentes_criticos.csv", index=False)
        a2 = crit_a.copy()
        a2["lat"], a2["lon"] = nodos.loc[a2.vertice, "lat"].values, nodos.loc[a2.vertice, "lon"].values
        a2.to_csv(ANA / "p3_h3_articulaciones_criticas.csv", index=False)
        pd.DataFrame([{
            "puntos_articulacion": len(artic), "puentes": len(puentes),
            "puentes_hacia_callejon": int((puentes.vertices_lado_menor == 1).sum()),
            "puentes_con_accidentes_sin_hospital": len(crit_p),
            "articulaciones_con_accidentes_sin_hospital": len(crit_a),
            "max_accidentes_un_puente": int(puentes.accidentes_sin_hospital.max()),
            "max_accidentes_un_cruce": int(artic.accidentes_sin_hospital.max())}]).to_csv(
            ANA / "p3_h3_resumen.csv", index=False)

        fig, ax = plt.subplots(figsize=(7.5, 7.5))
        red_de_fondo(ax, nodos, arcos)
        if acc is not None:
            ax.scatter(acc.lon, acc.lat, s=5, color="#9dc8f7", zorder=2, label=f"Accidente ({len(acc)})")
        ax.scatter(t.lon, t.lat, s=40, marker="s", color=NARANJA, edgecolors="white", linewidths=0.6, zorder=4,
                   label=f"Puente cuyo corte deja accidentes sin hospital ({len(t)})")
        ax.scatter(a2.lon, a2.lat, s=55, marker="^", facecolors="none", edgecolors=MAGENTA, linewidths=1.2, zorder=5,
                   label=f"Cruce (articulación) con el mismo efecto ({len(a2)})")
        hv = nodos.loc[hosp.vertice]
        ax.scatter(hv.lon, hv.lat, s=70, marker="P", color=TEXTO, edgecolors="white", linewidths=0.8, zorder=4,
                   label="Hospital de referencia")
        ax.legend(loc="upper center", bbox_to_anchor=(0.5, 0.0), frameon=False, ncol=2)
        ax.set_title(f"Puntos únicos de fallo: {miles(len(puentes))} puentes y {miles(len(artic))} articulaciones "
                     f"en la red;\nsolo {len(t)} puentes y {len(a2)} cruces dejan accidentes sin ningún hospital")
        guardar(fig, "fig05_mapa_vulnerabilidad.png")

    # ------------------------------------------------------------------ E3: P4
    EXP = RES / "experimentos"
    if existe(EXP / "cortes.csv"):
        c = pd.read_csv(EXP / "cortes.csv")
        c = c.join(arcos.drop_duplicates("tramo").set_index("tramo")[["ref", "clase"]], on="tramo")
        c.to_csv(ANA / "p4_cortes.csv", index=False)
        top = c.sort_values("extra_total_min", ascending=False).head(12).iloc[::-1]
        fig, ax = plt.subplots(figsize=(7.5, 4.6))
        etq = [f"Tramo {r.tramo}" + (f" ({r.ref})" if r.ref else "") for r in top.itertuples()]
        ax.barh(etq, top.extra_total_min, color=AZUL, height=0.6)
        for i, r in enumerate(top.itertuples()):
            txt = f"{r.extra_total_min:.0f} min · {r.afectados} afectados"
            if r.sin_acceso:
                txt += f" · {r.sin_acceso} sin acceso"
            ax.text(r.extra_total_min, i, "  " + txt, va="center", fontsize=8, color=TEXTO)
        ax.set_xlabel("Minutos extra totales (suma de todos los accidentes afectados)")
        ax.set_xlim(0, top.extra_total_min.max() * 1.45)
        ax.set_title("E3 · Corte de los tramos más usados por las rutas al hospital")
        guardar(fig, "fig06_cortes.png")

    # ------------------------------------------------------------------ E4: P4, H4
    if existe(EXP / "cierres.csv"):
        ci = pd.read_csv(EXP / "cierres.csv")
        ciudad_murcia = {"HCU Virgen de la Arrixaca", "HGU J.M. Morales Meseguer", "HGU Reina Sofía"}
        ci["tipo"] = np.where(ci.nombre.isin(ciudad_murcia), "Ciudad de Murcia", "Resto de la región")
        ci.to_csv(ANA / "p4_h4_cierres.csv", index=False)
        ci.groupby("tipo").agg(hospitales=("nombre", "size"), extra_media_min=("extra_media_min", "mean"),
                               extra_max_min=("extra_max_min", "max"),
                               mas_de_30_min_despues=("mas_de_30_min_despues", "max")).round(2).to_csv(
            ANA / "p4_h4_ciudad_frente_a_resto.csv")
        s = ci.sort_values("extra_media_min")
        fig, ax = plt.subplots(figsize=(7.5, 4.6))
        colores = [AZUL if t == "Ciudad de Murcia" else NARANJA for t in s.tipo]
        ax.barh([f"Área {r.area} · {r.nombre}" for r in s.itertuples()], s.extra_media_min, color=colores, height=0.6)
        for i, r in enumerate(s.itertuples()):
            ax.text(r.extra_media_min, i, f"  {r.extra_media_min:.1f} min ({r.accidentes_asignados} acc.; "
                    f"> 30 min: {r.mas_de_30_min_antes} → {r.mas_de_30_min_despues})", va="center", fontsize=8)
        ax.set_xlim(0, s.extra_media_min.max() * 1.9)
        ax.set_xlabel("Minutos extra de media para los accidentes que iban a ese hospital")
        ax.legend(handles=[plt.Rectangle((0, 0), 1, 1, color=AZUL), plt.Rectangle((0, 0), 1, 1, color=NARANJA)],
                  labels=["Ciudad de Murcia", "Resto de la región"], frameon=False, loc="lower right")
        ax.set_title("E4 · Cierre de cada hospital")
        guardar(fig, "fig07_cierres.png")

    # ------------------------------------------------------------------ E5: P5, H5
    if existe(EXP / "escalabilidad.csv"):
        e = pd.read_csv(EXP / "escalabilidad.csv")
        series = [("ms_dijkstra_n2_listas", "Dijkstra O(n²), listas", AZUL),
                  ("ms_dijkstra_n2_matriz", "Dijkstra O(n²), matriz", NARANJA),
                  ("ms_dijkstra_monticulo", "Dijkstra O(a·log n)", AQUA),
                  ("ms_cfc", "Componentes fuertemente conexos", AMARILLO),
                  ("ms_articulaciones", "Puntos de articulación y puentes", MAGENTA)]
        # Razones de crecimiento: t(n2) / t(n1) frente a n2 / n1
        filas = []
        for i in range(1, len(e)):
            f = {"n_desde": int(e.n[i - 1]), "n_hasta": int(e.n[i]), "razon_n": round(e.n[i] / e.n[i - 1], 2)}
            for col, nombre, _ in series:
                a, b = e[col][i - 1], e[col][i]
                f[f"razon_{col[3:]}"] = round(b / a, 2) if pd.notna(a) and pd.notna(b) and a > 0 else None
            filas.append(f)
        pd.DataFrame(filas).to_csv(ANA / "p5_h5_razones_crecimiento.csv", index=False)
        e[["n", "a", "memoria_listas_mb", "memoria_matriz_mb"]].to_csv(ANA / "p5_memoria.csv", index=False)

        fig, (ax, ax2) = plt.subplots(1, 2, figsize=(9.5, 4.0), gridspec_kw={"width_ratios": [1.6, 1]})
        for col, nombre, color in series:
            s = e[["n", col]].dropna()
            ax.plot(s.n.to_numpy(), s[col].to_numpy(), marker="o", markersize=3.5, linewidth=2, color=color, label=nombre)
        ax.set_xscale("log"), ax.set_yscale("log")
        ax.set_xlabel("n (vértices del subgrafo, escala logarítmica)")
        ax.set_ylabel("Tiempo (ms, escala logarítmica)")
        ax.legend(frameon=False, fontsize=8)
        ax.set_title("Tiempo de ejecución frente a n")
        ax2.plot(e.n.to_numpy(), e.memoria_listas_mb.to_numpy(), marker="o", markersize=3.5, linewidth=2, color=AZUL, label="Listas de adyacencia")
        ax2.plot(e.n.to_numpy(), e.memoria_matriz_mb.to_numpy(), marker="o", markersize=3.5, linewidth=2, color=NARANJA,
                 label="Matriz de adyacencia")
        ax2.set_xscale("log"), ax2.set_yscale("log")
        ax2.set_xlabel("n (escala logarítmica)")
        ax2.set_ylabel("Memoria (MB, escala logarítmica)")
        ax2.legend(frameon=False, fontsize=8)
        ax2.set_title("Memoria: O(n + a) frente a O(n²)")
        fig.suptitle("E5 · Escalabilidad (subgrafos con los primeros n nodos de una BPA)", fontweight="bold")
        guardar(fig, "fig08_escalabilidad.png")

    # ------------------------------------------------------------------ E6
    if existe(EXP / "sensibilidad.csv"):
        se = pd.read_csv(EXP / "sensibilidad.csv").sort_values("factor")
        se.to_csv(ANA / "e6_sensibilidad.csv", index=False)
        fig, ax = plt.subplots(figsize=(7.5, 3.4))
        x = np.arange(len(se))
        ax.bar(x - 0.18, se.mediana_min.to_numpy(), width=0.34, color=AZUL, label="Mediana")
        ax.bar(x + 0.18, se.p90_min.to_numpy(), width=0.34, color=NARANJA, label="P90")
        for i, r in enumerate(se.itertuples()):
            ax.text(i - 0.18, r.mediana_min, f"{r.mediana_min:.1f}", ha="center", va="bottom", fontsize=8)
            ax.text(i + 0.18, r.p90_min, f"{r.p90_min:.1f}", ha="center", va="bottom", fontsize=8)
        ax.set_xticks(x, [f"Velocidades supuestas × {r.factor:g}\n({r.cambian_de_hospital} cambian de hospital)"
                          for r in se.itertuples()])
        ax.set_ylabel("Minutos al hospital más cercano")
        ax.legend(frameon=False)
        ax.set_title("E6 · Sensibilidad a las velocidades supuestas (vías sin límite en OSM)")
        guardar(fig, "fig09_sensibilidad.png")

    # ------------------------------------------------------------------ E7
    redes = [r for r in ("F1", "F2") if (RES / f"floyd_{r}" / "floyd_resumen.csv").exists()]
    if redes:
        filas = []
        for r in redes:
            d = pd.read_csv(RES / f"floyd_{r}" / "floyd_resumen.csv").set_index("metrica").valor
            filas.append({"red": r, "vertices": int(d.vertices), "arcos": int(d.arcos),
                          "memoria_mb": float(d.memoria_mb_D_y_P), "ms_floyd": float(d.tiempo_ms_floyd),
                          "ms_n_dijkstra": float(d.tiempo_ms_n_dijkstra), "matrices_iguales": d.matrices_iguales})
        fl = pd.DataFrame(filas)
        fl["floyd_entre_n_dijkstra"] = (fl.ms_floyd / fl.ms_n_dijkstra).round(1)
        fl.to_csv(ANA / "p5_e7_floyd.csv", index=False)
        fig, ax = plt.subplots(figsize=(7.5, 3.4))
        x = np.arange(len(fl))
        ax.bar(x - 0.18, (fl.ms_floyd / 1000).to_numpy(), width=0.34, color=AZUL, label="Floyd O(n³)")
        ax.bar(x + 0.18, (fl.ms_n_dijkstra / 1000).to_numpy(), width=0.34, color=NARANJA, label="n × Dijkstra O(a·log n)")
        for i, r in enumerate(fl.itertuples()):
            ax.text(i - 0.18, r.ms_floyd / 1000, f"{r.ms_floyd / 1000:.1f} s", ha="center", va="bottom", fontsize=8)
            ax.text(i + 0.18, r.ms_n_dijkstra / 1000, f"{r.ms_n_dijkstra / 1000:.2f} s", ha="center", va="bottom",
                    fontsize=8)
        ax.set_yscale("log")
        ax.set_xticks(x, [f"Red {r.red}: n = {r.vertices:,}".replace(",", ".") for r in fl.itertuples()])
        ax.set_ylabel("Segundos (escala logarítmica)")
        ax.legend(frameon=False)
        ax.set_title("E7 · Caminos mínimos entre todos los pares: Floyd frente a n × Dijkstra")
        guardar(fig, "fig10_floyd.png")

        r = "F2" if "F2" in redes else redes[0]
        tm = pd.read_csv(RES / f"floyd_{r}" / "tiempos_municipios.csv", dtype={"ine": str})
        nombre_de = dict(zip(tm.ine, tm.nombre))
        mat = tm.drop(columns=["ine", "nombre"]).to_numpy(dtype=float)
        # Para cada municipio, tiempos a los otros 44 (fila de la matriz de Floyd sin la diagonal)
        filas = []
        for i, fila in tm.iterrows():
            otros = np.delete(mat[i], i)
            destinos = np.delete(np.array(tm.ine), i)
            filas.append({"municipio": fila.nombre, "minimo_min": otros.min(), "mediana_min": percentil(otros, 0.5),
                          "maximo_min": otros.max(), "mas_cercano": nombre_de[destinos[otros.argmin()]],
                          "mas_lejano": nombre_de[destinos[otros.argmax()]]})
        rango = pd.DataFrame(filas).sort_values("mediana_min", ascending=False).reset_index(drop=True)
        rango.round(2).to_csv(ANA / "e7_tiempos_entre_municipios.csv", index=False)

        fig, ax = plt.subplots(figsize=(8.5, 10))
        y = np.arange(len(rango))
        ax.hlines(y, rango.minimo_min.to_numpy(), rango.maximo_min.to_numpy(), color="#9dc8f7", linewidth=2.2, zorder=2)
        ax.scatter(rango.mediana_min.to_numpy(), y, s=28, color=AZUL, zorder=3, label="Mediana")
        ax.scatter(rango.minimo_min.to_numpy(), y, s=10, color="#9dc8f7", zorder=3)
        ax.scatter(rango.maximo_min.to_numpy(), y, s=10, color="#9dc8f7", zorder=3)
        for i, f in rango.iterrows():
            ax.text(f.maximo_min + 1.5, i, f"{f.mediana_min:.0f} min · más lejos: {f.mas_lejano} ({f.maximo_min:.0f})",
                    va="center", fontsize=6.5, color=TEXTO_2)
        ax.set_yticks(y, rango.municipio, fontsize=7)
        ax.set_ylim(len(rango) - 0.5, -0.5)
        ax.set_xlim(0, rango.maximo_min.max() * 1.55)
        ax.set_xlabel("Minutos desde el centro municipal a los otros 44 "
                      "(línea: del más cercano al más lejano; punto: mediana)")
        ax.grid(axis="y", visible=False)
        ax.set_title(f"E7 · Tiempo mínimo desde cada centro municipal al resto (Floyd, red {r})",
                     fontsize=10)
        guardar(fig, "fig11_tiempos_municipios.png")

    mapa_interactivo(nodos, arcos, hosp, acc, puentes, artic)
    print(f"Tablas de análisis en {ANA.relative_to(ruta('.'))}/")


class LectorTrazado:
    """Trazado real de las vías de clase <= 4 (sin calles) leído del fichero de OSM."""

    def __init__(self):
        import osmium

        from comun import config, haversine
        cfg = config()
        tipos = {k: v[1] for k, v in cfg["vias"].items() if not k.startswith("_")}
        self.lineas = {0: [], 1: [], 2: []}  # 0: autovías y vías rápidas; 1: nacionales y autonómicas; 2: locales
        grupo = {0: 0, 1: 0, 2: 1, 3: 1, 4: 2}

        class H(osmium.SimpleHandler):
            def way(h, w):
                c = tipos.get(w.tags.get("highway"))
                if c is None or c > 4 or w.tags.get("area") == "yes":
                    return
                pts = [(n.location.lat, n.location.lon) for n in w.nodes if n.location.valid()]
                if len(pts) < 2:
                    return
                # Se conservan los puntos separados al menos 30 m (el mapa pesa menos)
                linea = [pts[0]]
                for la, lo in pts[1:-1]:
                    if haversine(linea[-1][0], linea[-1][1], la, lo) >= 30:
                        linea.append((la, lo))
                linea.append(pts[-1])
                self.lineas[grupo[c]].append([[round(lo, 5), round(la, 5)] for la, lo in linea])

        H().apply_file(str(ruta(cfg["osm"]["fichero"])), locations=True, idx="flex_mem")


def mapa_interactivo(nodos, arcos, hosp, acc, puentes, artic) -> None:
    """Mapa HTML (Leaflet, mediante folium) para explorar los resultados.

    No usa teselas de servidores externos: el fondo es la propia red viaria,
    dibujada con su trazado real a partir del fichero de OpenStreetMap del
    proyecto. Así el mapa se ve igual en cualquier navegador, también al
    abrirlo como archivo local.
    """
    try:
        import folium
    except ImportError:
        print("  (omitido: mapa_interactivo.html necesita 'pip install folium')")
        return
    # jQuery desde el mismo CDN que el resto de librerías
    folium.Map.default_js = [(n, "https://cdn.jsdelivr.net/npm/jquery@3.7.1/dist/jquery.min.js")
                             if n == "jquery" else (n, u) for n, u in folium.Map.default_js]
    m = folium.Map(location=[37.98, -1.5], zoom_start=9, tiles=None, control_scale=False, prefer_canvas=True)
    m.options["attributionControl"] = False  # la atribución de los datos va en el pie del mapa
    m.get_root().header.add_child(folium.Element(
        "<style>.leaflet-container{background:#f3f1ec !important}</style>"))

    # Fondo: red viaria con su trazado real
    try:
        trazado = LectorTrazado().lineas
    except Exception as e:  # sin el fichero de OSM, tramos rectos entre vértices
        print(f"  (mapa: se usan tramos rectos; {e})")
        trazado = {0: [], 1: [], 2: []}
        grupo = {0: 0, 1: 0, 2: 1, 3: 1, 4: 2}
        for r in arcos[arcos.clase <= 4].drop_duplicates("tramo").itertuples():
            a, b = nodos.loc[r.origen], nodos.loc[r.destino]
            trazado[grupo[r.clase]].append([[a.lon, a.lat], [b.lon, b.lat]])
    estilos = {2: ("Carreteras locales", "#c9c4b8", 1.0), 1: ("Carreteras nacionales y autonómicas", "#a39d90", 1.8),
               0: ("Autovías y vías rápidas", "#7d776b", 2.8)}
    for g in (2, 1, 0):
        nombre, color, ancho = estilos[g]
        folium.GeoJson({"type": "Feature", "properties": {},
                        "geometry": {"type": "MultiLineString", "coordinates": trazado[g]}},
                       name=f"Red: {nombre.lower()}", control=False,
                       style_function=lambda _, c=color, w=ancho: {"color": c, "weight": w, "opacity": 1},
                       ).add_to(m)

    capa = folium.FeatureGroup(name="Municipios")
    nombres = folium.FeatureGroup(name="Nombres de municipios (al acercar el mapa)", show=False)
    for r in pd.read_csv(PROC / "municipios_osm.csv").itertuples():
        folium.CircleMarker([r.lat, r.lon], radius=2.5, color="#6b6458", fill=True, fill_opacity=1,
                            tooltip=r.nombre).add_to(capa)
        folium.Marker([r.lat, r.lon], icon=folium.DivIcon(
            html=f"<div style='font:11px sans-serif;color:#4a443a;white-space:nowrap;text-shadow:0 0 3px #f3f1ec;"
                 f"transform:translate(5px,-15px)'>{r.nombre}</div>")).add_to(nombres)
    capa.add_to(m)
    nombres.add_to(m)

    if acc is not None:
        capa = folium.FeatureGroup(name="Accidentes (color: minutos al hospital)")
        for r in acc.dropna(subset=["lat"]).sort_values("tiempo_min").itertuples():
            i = int(np.digitize(r.tiempo_min, [10, 15, 20, 30]))
            folium.CircleMarker(
                [r.lat, r.lon], radius=5 if r.gravedad > 1 else 4, color="white", weight=0.8, fill=True,
                fill_color=SECUENCIAL[i], fill_opacity=1,
                tooltip=(f"{GRAVEDAD[r.gravedad]} · {r.carretera} km {r.km}<br>"
                         f"{r.tiempo_min:.1f} min a {r.hospital}")).add_to(capa)
        capa.add_to(m)

    if puentes is not None:
        capa = folium.FeatureGroup(name="Puentes y cruces que dejan accidentes sin hospital")
        for p in puentes[puentes.accidentes_sin_hospital > 0].itertuples():
            a, b = nodos.loc[p.v], nodos.loc[p.w]
            txt = f"Puente (tramo {p.tramo}): {p.accidentes_sin_hospital} accidentes sin hospital"
            folium.PolyLine([[a.lat, a.lon], [b.lat, b.lon]], color=NARANJA, weight=7, opacity=0.9,
                            tooltip=txt).add_to(capa)
            folium.CircleMarker([b.lat, b.lon], radius=7, color=NARANJA, weight=2, fill=True, fill_opacity=0.5,
                                tooltip=txt).add_to(capa)
        for v in artic[artic.accidentes_sin_hospital > 0].itertuples():
            n = nodos.loc[v.vertice]
            folium.CircleMarker([n.lat, n.lon], radius=9, color=MAGENTA, weight=3, fill=False,
                                tooltip=f"Cruce (articulación): {v.accidentes_sin_hospital} accidentes sin hospital"
                                ).add_to(capa)
        capa.add_to(m)

    capa = folium.FeatureGroup(name="Hospitales de referencia")
    for h in hosp.itertuples():
        folium.CircleMarker([h.lat, h.lon], radius=9, color="white", weight=2, fill=True, fill_color="#c62828",
                            fill_opacity=1, tooltip=f"Área {h.area} · {h.nombre}").add_to(capa)
        folium.Marker([h.lat, h.lon], icon=folium.DivIcon(
            html="<div style='font:bold 13px sans-serif;color:white;transform:translate(-4px,-9px)'>+</div>"),
            tooltip=f"Área {h.area} · {h.nombre}").add_to(capa)
    capa.add_to(m)

    leyenda = ("<div style='position:fixed;bottom:24px;left:12px;z-index:9999;background:white;padding:8px 10px;"
               "border:1px solid #ccc;border-radius:6px;font:12px sans-serif'><b>Minutos al hospital</b><br>"
               + "".join(f"<span style='display:inline-block;width:10px;height:10px;background:{c};"
                         f"border-radius:50%;margin-right:5px'></span>{t}<br>"
                         for c, t in zip(SECUENCIAL, ["&lt; 10", "10–15", "15–20", "20–30", "&gt; 30"]))
               + "<span style='display:inline-block;width:10px;height:10px;background:#c62828;border-radius:50%;"
                 "margin-right:5px'></span>Hospital de referencia<br>"
               + f"<span style='display:inline-block;width:14px;height:3px;background:{NARANJA};margin-right:3px;"
                 "vertical-align:middle'></span>Puente crítico<br>"
               + f"<span style='display:inline-block;width:9px;height:9px;border:2px solid {MAGENTA};"
                 "border-radius:50%;margin-right:4px'></span>Cruce crítico"
               + "</div><div style='position:fixed;bottom:2px;left:180px;z-index:9999;font:11px sans-serif;"
                 "color:#555;background:rgba(255,255,255,.8);padding:1px 4px'>Red viaria y hospitales: "
                 "© colaboradores de OpenStreetMap (ODbL) · Accidentes: DGT · PK: © IGN</div>")
    m.get_root().html.add_child(folium.Element(leyenda))
    folium.LayerControl(collapsed=False).add_to(m)
    m.fit_bounds([[37.37, -2.35], [38.76, -0.65]])
    # Los nombres de los municipios solo se muestran con zum 10 o más (si no, se solapan).
    # Se añade como hijo del mapa para que el código se ejecute después de crearlo.
    from branca.element import MacroElement
    from jinja2 import Template

    class NombresSegunZum(MacroElement):
        _template = Template(
            "{% macro script(this, kwargs) %}"
            "{{ this._parent.get_name() }}.on('zoomend', function() {"
            "  if ({{ this._parent.get_name() }}.getZoom() >= 10) {"
            "    {{ this._parent.get_name() }}.addLayer({{ this.capa }}); }"
            "  else { {{ this._parent.get_name() }}.removeLayer({{ this.capa }}); } });"
            "{% endmacro %}")

        def __init__(self, capa):
            super().__init__()
            self.capa = capa.get_name()

    m.add_child(NombresSegunZum(nombres))

    class EscalaKm(MacroElement):  # escala gráfica solo en kilómetros
        _template = Template(
            "{% macro script(this, kwargs) %}"
            "L.control.scale({position: 'bottomright', imperial: false}).addTo({{ this._parent.get_name() }});"
            "{% endmacro %}")

    m.add_child(EscalaKm())
    m.save(str(FIG / "mapa_interactivo.html"))
    print("  mapa_interactivo.html")


if __name__ == "__main__":
    main()
