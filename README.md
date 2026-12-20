# Accesibilidad a hospitales y vulnerabilidad de la red viaria en los puntos de siniestralidad de la Región de Murcia

Programa de la **Actividad del Tema 4 (Grafos)** de *Algoritmos y Estructuras de Datos I* (Universidad de Murcia, curso 2026/27).

## De qué trata

El programa modela la red de carreteras y calles de la Región de Murcia como un **grafo dirigido y ponderado** y aplica algoritmos del Tema 4 para responder a dos preguntas:

- **Accesibilidad.** ¿Cuánto se tarda desde el lugar de cada **accidente de tráfico interurbano de 2024** hasta el **hospital con urgencias más cercano** del Servicio Murciano de Salud? Se resuelve con el **algoritmo de Dijkstra**.
- **Vulnerabilidad.** ¿Qué cruces y tramos son **puntos únicos de fallo**, cuyo corte deja parte de la red aislada? Se resuelve con los **puntos de articulación y los puentes**, verificados con una **búsqueda en anchura**.

Además, compara el algoritmo de **Floyd** con n ejecuciones de Dijkstra para calcular los tiempos entre todos los pares de puntos de la red principal, y repite los algoritmos sobre grafos modificados para los **experimentos** de la memoria (E2–E7): corte de tramos, cierre de hospitales, variación de las velocidades y escalabilidad.

| Elemento del grafo | Qué representa |
|---|---|
| Vértice | Un cruce o el extremo de una vía |
| Arco | Un sentido de circulación de un tramo de vía (una calle de doble sentido da dos arcos) |
| Peso | Tiempo de recorrido en segundos = longitud / velocidad (siempre positivo) |
| Arista del grafo no dirigido | Un tramo físico, con sus dos sentidos (para articulaciones y puentes) |

El grafo tiene **n = 102.872 vértices** y **a = 237.092 arcos** (142.774 tramos). Como a << n², se representa con listas de adyacencia.

## Estructura del programa

El programa tiene dos partes: un **preprocesado** en Python, que convierte los datos originales en ficheros CSV sencillos, y el programa **`aedgrafos`** en C++, que contiene todos los algoritmos de grafos.

```
  Datos originales (OSM, DGT, IGN, hospitales)
          │
          ▼
  01_grafo_osm.py ─────► grafo: vértices y arcos
          │
          ▼
  aedgrafos cfc ───────► componentes fuertemente conexos (componente principal)
          │
          ├─► 02_hospitales.py ─► cada hospital → un vértice
          ├─► 03_accidentes.py ─► cada accidente → un vértice
          │         │
          │         ▼
          │   aedgrafos dijkstra ───────► tiempo de cada accidente al hospital más cercano
          │
          ├─► aedgrafos articulaciones ─► puntos de articulación y puentes, verificados con BPA
          │
          ├─► 04_subred.py ─► aedgrafos cfc (subredes) ─► 05_red_reducida.py
          │         │
          │         ▼
          │   aedgrafos floyd ──► Floyd frente a n × Dijkstra en las redes reducidas F1 y F2
          │
          └─► aedgrafos cortes | cierres | sensibilidad | escalabilidad ─► experimentos E3–E6
                    │
                    ▼
  06_visualizar.py ─► figuras, mapa interactivo y tablas de análisis
```

### Preprocesado (Python)

| Script | Qué hace |
|---|---|
| `01_grafo_osm.py` | Lee el mapa de OpenStreetMap y construye el grafo: detecta los cruces (vértices), parte cada vía en tramos entre cruces, crea un arco por sentido de circulación y calcula su peso en segundos. |
| `02_hospitales.py` | Localiza en el mapa los 10 hospitales de referencia y une cada uno al vértice más cercano de la componente principal. |
| `03_accidentes.py` | Sitúa cada accidente interurbano a partir de su carretera y su punto kilométrico (interpolando entre los puntos kilométricos del IGN), comprueba que cae sobre esa carretera y lo une a un vértice de la componente principal. |
| `04_subred.py` | Extrae las subredes de vías principales para Floyd: F1 (autovías y vías rápidas) y F2 (F1 + carreteras nacionales). |
| `05_red_reducida.py` | En cada subred se queda con la componente principal, une a ella los 45 centros municipales y contrae los vértices con solo dos vecinos, lo que no cambia los tiempos mínimos. F1 queda en 1.477 vértices y F2 en 4.900. |
| `06_visualizar.py` | **Visualización y análisis**: lee los resultados del programa C++ y genera las figuras, el mapa interactivo y las tablas de estadística descriptiva de cada pregunta. |
| `comun.py`, `extraer_pk_ign.py`, `lector_pk_ign.py` | Funciones auxiliares (por ejemplo, buscar el vértice más cercano recorriendo todos los candidatos) y extracción de los puntos kilométricos del IGN. |

### Algoritmos (C++)

| Módulo | Qué contiene | Diapositivas |
|---|---|---|
| `grafo.hpp` / `grafo.cpp` | El grafo con **listas de adyacencia** y la **matriz de costes**; el **grafo invertido**, el **grafo no dirigido de los tramos** y los **subgrafos** (sin unos tramos, o inducido por unos vértices); lectura de los CSV. | 20–25, 74 |
| `cfc.hpp` / `cfc.cpp` | **Búsqueda primero en profundidad** y **componentes fuertemente conexos**: BPP numerando en orden posterior, grafo invertido y segunda BPP por orden posterior decreciente. | 29, 72–76 |
| `dijkstra.hpp` / `dijkstra.cpp` | **Dijkstra** O(n²) con listas y con matriz, Dijkstra O(a·log n) y reconstrucción de los caminos mínimos con el array P. | 53–61 |
| `articulaciones.hpp` / `articulaciones.cpp` | **Puntos de articulación y puentes** con nbpp y bajo, y los accidentes que se quedan sin hospital al cortar cada uno. | 30, 84–89 |
| `bpa.hpp` / `bpa.cpp` | **Búsqueda primero en anchura** con una cola, para verificar los puentes y formar los subgrafos de E5. | 33–36 |
| `floyd.hpp` / `floyd.cpp` | **Floyd** con la matriz P de nodos intermedios y reconstrucción del camino. | 62–68 |
| `experimentos.hpp` / `experimentos.cpp` | Órdenes de los experimentos E3–E6: repiten los algoritmos anteriores sobre grafos modificados. | — |
| `utilidades.hpp` / `utilidades.cpp` | Lectura de los CSV, medición de tiempos y mediana y percentiles. | — |
| `main.cpp` | Programa `aedgrafos`: lee las opciones y lanza cada orden (`cfc`, `dijkstra`, `articulaciones`, `floyd`, `cortes`, `cierres`, `sensibilidad` y `escalabilidad`). | — |

### Dijkstra: tiempo al hospital más cercano

- **Grafo invertido.** Se quiere el tiempo *hacia* el hospital, no *desde* él. Al invertir los arcos (diapositiva 74), un único Dijkstra que sale de los hospitales da, para cada vértice v, el tiempo mínimo para ir de v al hospital.
- **Varios orígenes.** Los 10 hospitales empiezan con D = 0. Equivale a un nodo ficticio unido a cada hospital con coste 0, que hace de «nodo 1» de los apuntes. Así se obtiene a la vez el tiempo al hospital **más cercano** y cuál es ese hospital, siguiendo P hacia atrás (diapositiva 57).
- **Versión O(n²)** (diapositivas 58–59). Es el pseudocódigo de los apuntes: en cada paso se recorren los n nodos para escoger el de menor D[v].
- **Versión O(a·log n)** (diapositiva 61). Es el mismo algoritmo, pero el nodo de menor D[v] se saca de una cola de prioridad (`std::priority_queue`). Como esta cola no permite rebajar la prioridad de un nodo que ya está dentro, cuando D[w] mejora se inserta otra entrada, y las entradas antiguas de nodos ya escogidos se descartan al sacarlas.
- **Comprobación.** El programa ejecuta las dos versiones y verifica que obtienen exactamente los mismos costes mínimos.

### Puntos de articulación y puentes: vulnerabilidad de la red

- Se trabaja sobre el **grafo no dirigido de los tramos**, porque el corte físico de una vía no depende del sentido de circulación.
- Una BPP numera los nodos (nbpp) y, al terminar la llamada de cada nodo, calcula **bajo[v]** (diapositiva 87).
- Un nodo es **punto de articulación** si es la raíz con dos o más hijos, o si tiene un hijo w con bajo[w] ≥ nbpp[v].
- La arista (v, w) es un **puente** si bajo[w] > nbpp[v].
- **Tramos paralelos.** Dos vértices pueden estar unidos por dos tramos distintos. Por eso, al calcular bajo[v] solo se ignora el mismo tramo por el que se llegó al nodo; un segundo tramo hacia el padre es un arco de retroceso, y así esa conexión no se marca como puente.
- **Verificación con BPA** (diapositivas 33–36). Para cada puente, una búsqueda en anchura que no puede usar ese tramo debe alcanzar exactamente los nodos que quedan separados. Como contraprueba, al cortar aristas que no son puente, sus extremos deben seguir conectados.
- **Accidentes que dependen de cada puente o cruce (E2).** Al cortar un puente (v, w), la red se parte en el subárbol de w y el resto; al eliminar un punto de articulación, se separan los subárboles de sus hijos w con bajo[w] ≥ nbpp[v]. Los accidentes de una parte sin ningún hospital quedan aislados. Como los descendientes de un nodo tienen números nbpp consecutivos, se suman sin volver a recorrer el árbol.

### Floyd frente a n × Dijkstra

- Floyd es O(n³) y necesita dos matrices n × n, así que no se puede aplicar a la red completa: serían unos 10¹⁵ pasos y unos 127 GB para las matrices D (reales de 8 bytes) y P (enteros de 4 bytes). Se aplica a las **redes reducidas F1 y F2**.
- El programa ejecuta Floyd (diapositiva 65) y después Dijkstra desde cada uno de los n vértices (diapositiva 62). Comprueba que las dos matrices de tiempos son idénticas y mide el tiempo de cada método.
- Con la matriz P se **reconstruyen los caminos** entre los 45 centros municipales (diapositiva 67), y se comprueba que cada camino cuesta exactamente D[i, j].

### Experimentos (órdenes de `aedgrafos`)

No añaden algoritmos: repiten los anteriores sobre grafos modificados.

| Orden | Experimento | Qué hace |
|---|---|---|
| `cortes` | E3 (P4) | Sigue con P la ruta de cada accidente al hospital, agrupa los tramos que usan exactamente los mismos accidentes y, para los 50 grupos más usados, ejecuta Dijkstra sobre el **subgrafo sin ese tramo**. Mide los minutos extra y los accidentes que se quedan sin acceso. |
| `cierres` | E4 (P4, H4) | Ejecuta Dijkstra multiorigen **sin cada uno de los 10 hospitales** y mide los minutos extra de los accidentes que iban a él. |
| `sensibilidad` | E6 | Multiplica por 0,8 y 1,2 las **velocidades supuestas** (las de las vías sin límite de velocidad en OpenStreetMap) y repite Dijkstra. |
| `escalabilidad` | E5 (P5, H5) | Forma subgrafos con los **primeros n nodos de una BPA** y mide en cada uno Dijkstra O(n²) con listas y con matriz, Dijkstra O(a·log n), los componentes fuertemente conexos y los puntos de articulación, y la memoria de la matriz frente a las listas. |

### Visualización y análisis

`06_visualizar.py` convierte los resultados en:

- **Figuras PNG** (`resultados/figuras/`): mapa de tiempos de acceso, distribución de tiempos, tiempos por gravedad y por hospital, mapa de puentes y cruces críticos, cortes de tramos, cierres de hospitales, escalabilidad, sensibilidad, Floyd frente a n × Dijkstra y tiempos entre municipios.
- **Mapa interactivo** (`resultados/figuras/mapa_interactivo.html`): hospitales, accidentes coloreados por tiempo y puentes y cruces críticos. El fondo es la propia red viaria, dibujada con su trazado real a partir del fichero de OpenStreetMap del proyecto; no depende de servidores de mapas, así que se ve igual al abrirlo como archivo local.
- **Tablas de análisis** (`resultados/analisis/`): estadística descriptiva de cada pregunta. Se usan mediana, percentil 90 (P90), máximo y porcentajes por encima de 20 y 30 minutos, calculados igual que en el programa C++. Para la escalabilidad se calculan **razones de crecimiento**: al duplicar n, el tiempo se multiplica por unos 2 si el algoritmo es casi lineal y por unos 4 si es cuadrático.

### Búsqueda en profundidad en dos versiones

Los componentes fuertemente conexos y los puntos de articulación se basan en la BPP de los apuntes, que es **recursiva**. Sobre la red real la recursión llega a más de 16.000 llamadas anidadas, demasiadas para la pila de un programa en Windows. Por eso cada BPP tiene también una versión **iterativa** con pila explícita, que da exactamente el mismo resultado y es la que se usa por defecto. La recursiva se puede ejecutar con la opción `--recursiva`.

### Pruebas

| Prueba | Qué comprueba |
|---|---|
| `test_cfc.cpp` | Componentes fuertemente conexos frente a su definición (camino de ida y de vuelta); recursiva frente a iterativa |
| `test_dijkstra.cpp` | Las versiones de Dijkstra (listas, matriz y montículo) coinciden y cumplen las condiciones de camino mínimo; subgrafos sin un tramo e inducido |
| `test_articulaciones.cpp` | Puntos de articulación frente al método de eliminar los nodos uno a uno (diapositiva 86); puentes frente a su definición; recursiva frente a iterativa; accidentes sin hospital (E2) frente a cortar de verdad y buscar las partes con BPA |
| `test_floyd.cpp` | El ejemplo de la diapositiva 68 (matrices D y P y camino); Floyd frente a Dijkstra desde cada origen |

Cada prueba incluye un ejemplo hecho a mano y cientos de grafos aleatorios.

### Resultados que escribe el programa

| Fichero | Contenido |
|---|---|
| `nodos_cfc.csv` | Componente de cada vértice y si pertenece a la principal |
| `dijkstra_vertices.csv` | Para cada vértice: tiempo al hospital más cercano, P y hospital de destino |
| `accidentes_tiempos.csv` | Para cada accidente situado: tiempo en minutos y hospital de destino |
| `dijkstra_resumen.csv` | Tiempos de ejecución de las dos versiones de Dijkstra y comprobaciones |
| `puntos_articulacion.csv` | Vértices que son puntos de articulación y accidentes que dejan sin hospital |
| `puentes.csv` | Cada puente, cuántos vértices separa, si la BPA lo ha confirmado y accidentes que deja sin hospital |
| `bpp_no_dirigido.csv` | nbpp, bajo, padre y descendientes de cada vértice en la BPP |
| `articulaciones_resumen.csv` | Cifras y tiempos de articulaciones, puentes y verificación |
| `floyd_F1/`, `floyd_F2/` | Tiempos entre los 45 centros municipales y comparación Floyd frente a n × Dijkstra |
| `experimentos/` | Resultados de `cortes`, `cierres`, `sensibilidad` y `escalabilidad` |
| `figuras/` | Figuras PNG y mapa interactivo (`06_visualizar.py`) |
| `analisis/` | Tablas de estadística descriptiva de cada pregunta (`06_visualizar.py`) |
