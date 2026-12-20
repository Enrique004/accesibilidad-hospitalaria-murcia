# Fuentes de los datos

Este repositorio utiliza datos públicos de cuatro fuentes. Aquí se indica de dónde procede cada uno, cómo obtener el fichero original, su licencia y qué ficheros del repositorio se derivan de él.

## D1 · Red viaria: OpenStreetMap

| | |
|---|---|
| Fichero | `raw/osm/murcia-261219_osm.pbf` (35.485.342 bytes), datos del 19/12/2026 |
| Descarga | Extracto «Murcia» de Geofabrik: https://download.geofabrik.de/europe/spain.html |
| SHA-256 | `5cc59376e99a0f1f037de673703009f2fb7ed029434545511671d4489d43106f` |
| Licencia | Open Database License (ODbL) 1.0: https://opendatacommons.org/licenses/odbl/ |
| Atribución | **© colaboradores de OpenStreetMap** — https://www.openstreetmap.org/copyright |
| Derivados | `processed/nodos.csv`, `processed/arcos.csv`, `processed/nodos_cfc.csv`, `processed/hospitales_osm.csv`, `processed/municipios_osm.csv`, `processed/hospitales.csv`, las redes reducidas de `processed/red_F1/` y `processed/red_F2/`, y los ficheros de `resultados/` |

Las bases de datos derivadas de OpenStreetMap que se incluyen en este repositorio (el grafo en `nodos.csv` y `arcos.csv`, y las redes reducidas F1 y F2) se distribuyen bajo la misma licencia ODbL 1.0.

## D2 · Accidentes: Dirección General de Tráfico (DGT)

| | |
|---|---|
| Fichero | `raw/dgt/TABLA_ACCIDENTES_24.XLSX` (25.357.990 bytes) |
| Descarga | *Ficheros de microdatos de accidentes con víctimas 2024*: https://www.dgt.es/menusecundario/dgt-en-cifras/dgt-en-cifras-resultados/dgt-en-cifras-detalle/Ficheros-de-microdatos-de-accidentes-con-victimas-2024/ |
| SHA-256 | `4c39dbdf3c31fcd0c99a0b9e68fdd7fc017c689cda01546d1d34545a3c64b387` |
| Licencia | Condiciones generales de reutilización de la información del sector público (catálogo de datos.gob.es): https://datos.gob.es/avisolegal |
| Atribución | **Origen de los datos: Dirección General de Tráfico (DGT)** |
| Derivados | `processed/accidentes.csv`, `processed/accidentes_resumen.json`, `processed/accidentes_urbanos_municipio.csv`, `resultados/accidentes_tiempos.csv` |

Los ficheros derivados solo contienen los accidentes de la Región de Murcia y una selección de columnas. Las definiciones de fallecido y herido a 30 días son las de la Orden INT/2223/2014 (BOE nº 289, de 29 de noviembre de 2014).

## D3 · Puntos kilométricos: Instituto Geográfico Nacional (IGN)

| | |
|---|---|
| Fichero | `raw/ign/pk_ign_murcia.csv` (252.961 bytes, 4.600 puntos kilométricos de 352 carreteras) y su ficha `raw/ign/pk_ign_murcia.json` |
| Origen | Extracto de `RT_MURCIA_gpkg.zip` (Información Geográfica de Referencia de Redes de Transporte, provincia de Murcia), capa `rt_portalpk_p`, generado con `scripts/extraer_pk_ign.py` |
| Descarga del original | Centro de Descargas del CNIG, familia «Redes de Transporte»: https://centrodedescargas.cnig.es |
| SHA-256 del extracto | `ba114cda1ef12ed131a4f8e78419899366a3763d49687de8d8a709cd53b0ced0` |
| SHA-256 del original | `10554e9f050267e2472ec6e170261daa2a88a520d735631585db708809bc0701` (`RT_MURCIA_gpkg.zip`, 104.233.510 bytes; no se incluye porque supera el límite de 100 MB de GitHub) |
| Licencia | CC BY 4.0, según la Orden FOM/2807/2015: https://creativecommons.org/licenses/by/4.0/ |
| Atribución | **Redes de Transporte, CC BY 4.0, © Instituto Geográfico Nacional** (obra derivada: extracto de los puntos kilométricos de carretera) |
| Derivados | `processed/accidentes.csv` (coordenadas de los accidentes, interpoladas entre puntos kilométricos) |

## D4 · Hospitales de referencia: elaboración propia

| | |
|---|---|
| Fichero | `manual/hospitales_sms.xlsx` |
| SHA-256 | `824cf30a67d67aed1d934554f6bd034065174b8839fa519784cf91eac8c472b1` |
| Origen | Elaborado por los autores con información pública del Servicio Murciano de Salud: https://www.murciasalud.es/web/planificacion/areas-de-salud-y-hospitales-de-referencia-vigente (consultada el 20/12/2026). Las fuentes de cada decisión están en la hoja «Leyenda». |
| Ubicación | La posición de cada hospital se toma de OpenStreetMap (D1) |
| Derivados | `processed/hospitales.csv` |

## Comprobar los ficheros

Para verificar que un fichero descargado es el mismo que se usó en el proyecto, se compara su huella SHA-256 con la de esta página:

```
sha256sum fichero              (Linux)
shasum -a 256 fichero          (macOS)
certutil -hashfile fichero SHA256   (Windows)
```
