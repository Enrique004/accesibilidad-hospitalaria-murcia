# Accesibilidad a hospitales desde los puntos de siniestralidad de la Región de Murcia

Programa de la **Actividad del Tema 4 (Grafos)** de *Algoritmos y Estructuras de Datos I* (Universidad de Murcia, curso 2026/27).

## De qué trata

El programa modela la red de carreteras y calles de la Región de Murcia como un **grafo dirigido y ponderado** y calcula, con el **algoritmo de Dijkstra**, el tiempo mínimo que se tarda en llegar desde cada punto de la red hasta el **hospital con urgencias más cercano** del Servicio Murciano de Salud. A partir de ese cálculo obtiene el tiempo de acceso al hospital desde el lugar de cada **accidente de tráfico interurbano de 2024**.

| Elemento del grafo | Qué representa |
|---|---|
| Vértice | Un cruce o el extremo de una vía |
| Arco | Un sentido de circulación de un tramo de vía (una calle de doble sentido da dos arcos) |
| Peso | Tiempo de recorrido en segundos = longitud / velocidad (siempre positivo) |

El grafo tiene **n = 102.872 vértices** y **a = 237.092 arcos**. Como a << n², se representa con listas de adyacencia.

## Estructura del programa

El programa tiene dos partes: un **preprocesado** en Python, que convierte los datos originales en ficheros CSV sencillos, y el programa **`aedgrafos`** en C++, que contiene todos los algoritmos de grafos.

```
  Datos originales (OSM, DGT, IGN, hospitales)
          │
          ▼
  01_grafo_osm.py ──► grafo: vértices y arcos
          │
          ▼
  aedgrafos cfc ────► componentes fuertemente conexos (componente principal)
          │
          ▼
  02_hospitales.py ─► cada hospital → un vértice de la componente principal
  03_accidentes.py ─► cada accidente → un vértice de la componente principal
          │
          ▼
  aedgrafos dijkstra ► tiempo de cada accidente al hospital más cercano
```

### Preprocesado (Python)

| Script | Qué hace |
|---|---|
| `01_grafo_osm.py` | Lee el mapa de OpenStreetMap y construye el grafo: detecta los cruces (vértices), parte cada vía en tramos entre cruces, crea un arco por sentido de circulación y calcula su peso en segundos. |
| `02_hospitales.py` | Localiza en el mapa los 10 hospitales de referencia y une cada uno al vértice más cercano de la componente principal. |
| `03_accidentes.py` | Sitúa cada accidente interurbano a partir de su carretera y su punto kilométrico (interpolando entre los puntos kilométricos del IGN), comprueba que cae sobre esa carretera y lo une a un vértice de la componente principal. |
| `comun.py`, `extraer_pk_ign.py`, `lector_pk_ign.py` | Funciones auxiliares y extracción de los puntos kilométricos del IGN. |

### Algoritmos (C++)

| Módulo | Qué contiene | Diapositivas |
|---|---|---|
| `grafo.hpp` / `grafo.cpp` | El grafo con **listas de adyacencia**, la construcción del **grafo invertido** y la lectura de los CSV del preprocesado. | 23–25, 74 |
| `cfc.hpp` / `cfc.cpp` | **Búsqueda primero en profundidad** y **componentes fuertemente conexos**: BPP numerando en orden posterior, grafo invertido y segunda BPP por orden posterior decreciente. | 29, 72–76 |
| `dijkstra.hpp` / `dijkstra.cpp` | **Dijkstra** en dos versiones y reconstrucción de los caminos mínimos con el array P. | 53–61 |
| `main.cpp` | Programa `aedgrafos` con las órdenes `cfc` y `dijkstra`: lee los datos, ejecuta los algoritmos, mide tiempos, escribe los resultados y muestra un resumen. | — |

### Cómo funciona el cálculo con Dijkstra

- **Grafo invertido.** Se quiere el tiempo *hacia* el hospital, no *desde* él. Al invertir los arcos (diapositiva 74), un único Dijkstra que sale de los hospitales da, para cada vértice v, el tiempo mínimo para ir de v al hospital.
- **Varios orígenes.** Los 10 hospitales empiezan con D = 0. Equivale a un nodo ficticio unido a cada hospital con coste 0, que hace de «nodo 1» de los apuntes. Así se obtiene a la vez el tiempo al hospital **más cercano** y cuál es ese hospital, siguiendo P hacia atrás (diapositiva 57).
- **Versión O(n²)** (diapositivas 58–59). Es el pseudocódigo de los apuntes: en cada paso se recorren los n nodos para escoger el de menor D[v].
- **Versión O(a·log n)** (diapositiva 61). Es el mismo algoritmo, pero el nodo de menor D[v] se saca de una cola de prioridad (`std::priority_queue`). Como esta cola no permite rebajar la prioridad de un nodo que ya está dentro, cuando D[w] mejora se inserta otra entrada, y las entradas antiguas de nodos ya escogidos se descartan al sacarlas.
- **Comprobación.** El programa ejecuta las dos versiones y verifica que obtienen exactamente los mismos costes mínimos.

### Componentes fuertemente conexos

Antes de Dijkstra se calcula la **componente fuertemente conexa principal** (101.896 vértices, el 99 % de la red). Hospitales y accidentes se unen solo a vértices de esa componente, porque desde ellos se llega a cualquier punto de la red y cualquier punto llega a ellos.

La BPP tiene dos versiones con el mismo resultado: la **recursiva** de los apuntes y una **iterativa** con pila explícita. Sobre la red real la recursión llega a 16.540 llamadas anidadas, demasiadas para la pila de un programa en Windows, así que con la red completa se usa la iterativa.

### Resultados que escribe el programa

| Fichero | Contenido |
|---|---|
| `nodos_cfc.csv` | Componente de cada vértice y si pertenece a la principal |
| `dijkstra_vertices.csv` | Para cada vértice: tiempo al hospital más cercano, P y hospital de destino |
| `accidentes_tiempos.csv` | Para cada accidente situado: tiempo en minutos y hospital de destino |
| `dijkstra_resumen.csv` | Tiempos de ejecución de las dos versiones y comprobaciones |
