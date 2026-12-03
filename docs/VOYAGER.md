# Voyager 1 i 2 a l'escena a escala real

Les dues Voyager estan afegides a l'**escena a escala real**. Es mouen amb la seva trajectòria real (dades de la NASA via SPICE) i giren perquè l'antena apunti sempre a la Terra.

- Branca: `voyager-real` (feta a partir de `acabarReal`)
- Les rutes són relatives a `Entorn-GLFW-GL4.6-ImGui/EntornVGI/`. Els números de línia es poden moure una mica si s'edita el fitxer.

---

## Què s'ha fet

| Fitxer | Línies | Què hi ha |
|---|---|---|
| `escenari.h` | 9 | `#include "objLoader.h"` per poder carregar models `.obj` |
| `escenari.h` | 263-289 | Classe nova `ModelReal`: un objecte que dibuixa un `.obj` en lloc d'una esfera |
| `escenari.cpp` | 435-453 | `ModelReal::update()`: posició real amb SPICE i direcció cap a la Terra |
| `escenari.cpp` | 455-496 | `ModelReal::drawObject()`: gira, escala i dibuixa el model |
| `escenari.cpp` | 590-596 | Creació de la Voyager 1 i 2 (només si `escalaReal`) |
| `escenari.cpp` | 619-620 | Categoria `ASTRE_ARTIFICIAL` i ordre al menú d'enfocament |
| `escenari.cpp` | 550 | El Sol real té emissió (abans sortia negre) |
| `CelestialBodyData.cpp` | 36-37 | Voyager 1 (`-31`) i Voyager 2 (`-32`) a la llista de cossos de SPICE |
| `CelestialBodyData.cpp` | 49-52 | Els 4 kernels de les Voyager a la llista de fitxers que carrega SPICE |
| `cbdata/` | — | Els 4 fitxers `.bsp` de trajectòria |
| `textures/sondes/voyager/` | — | Model `voyager.obj` + `.mtl` + textures |

No cal tocar res més: com que les Voyager són a `m_objectList`, l'escenari les actualitza i les dibuixa sol, i surten al menú d'enfocament.

---

## Com funciona

### 1. La classe `ModelReal` — `escenari.h`, línies 263-289

És un `Object` com els planetes (`EsferaReal`), però en lloc d'una esfera dibuixa un model `.obj`. Guarda:

- `m_model`: el model carregat.
- `m_centreModel` i `m_escalaModel`: per centrar-lo i fer-lo visible (a mida real, uns 4 m, seria invisible).
- `m_teDades`: `false` si SPICE no té dades per a aquella data.
- `m_objectiuAntena` (línia 270): cap a quin cos apunta l'antena. Per defecte `CB_EARTH`.

### 2. Posició real — `escenari.cpp`, línies 435-453

```cpp
CState3D s = getCBstate(m_id, globalSystemOrigin, tempsJ2000);
m_teDades = (s.x != 0.0 || s.y != 0.0 || s.z != 0.0);	// SPICE torna 0 si no hi ha dades
```

SPICE no calcula òrbites: llegeix posicions mesurades dels fitxers `.bsp`. Si per a una data no hi ha dades, torna (0,0,0), que és el centre del Sol. En aquest cas no es dibuixa el model i s'amaga l'etiqueta (línia 441).

### 3. Antena cap a la Terra — `escenari.cpp`, línies 443-449 i 463-473

- A `update()` es calcula la direcció de la Voyager cap a la Terra (en `double`, perquè a 160 UA el `float` perd precisió).
- A `drawObject()` es construeix una rotació que fa que l'eix **+Y del model** (on apunta la parabòlica) miri en aquesta direcció:

```cpp
M = M * rotAntena;   // escenari.cpp, línia 473
```

### 4. Les dades de trajectòria (kernels SPICE)

Cada fitxer `.bsp` només cobreix unes dates. Per això se'n fan servir dos per nau:

| Fitxer | Cobreix |
|---|---|
| `Voyager_1.a54206u_V0.2_merged.bsp` | Voyager 1, 1977 → 2031 (llançament, Júpiter, Saturn) |
| `Voyager_2.m05016u.merged.bsp` | Voyager 2, 1977 → 2031 (llançament, Júpiter, Saturn, Urà, Neptú) |
| `vgr1.x2100.bsp` | Voyager 1, 1981 → 2100 (més precís) |
| `vgr2.x2100.bsp` | Voyager 2, 1989 → 2100 (més precís) |

A `CelestialBodyData.cpp` (línies 49-52) els `merged` es carreguen **abans** que els `x2100`. On se solapen, SPICE fa servir l'últim carregat, així que els `x2100` manen a partir de 1981/1989.

Resultat: les Voyager surten des del seu llançament (agost/setembre de 1977) fins al 2100.

Descàrrega: [NAIF – Voyager SPK](https://naif.jpl.nasa.gov/pub/naif/VOYAGER/kernels/spk/) · Cobertura de cada fitxer: [aa_summaries.txt](https://naif.jpl.nasa.gov/pub/naif/VOYAGER/kernels/spk/aa_summaries.txt)

---

## Modificar les Voyager

Tot és a `escenari.cpp`, dins de `creaEscenari()`.

### Mida — línia 593

```cpp
const float escalaVoyager = 1e-4f;	// Ajustar a ull
```

Número més alt = més gran. No convé baixar-lo gaire: a 160 UA el `float` només té precisió d'uns 2·10⁻⁵ UA i el model tremolaria.

### Cap on apunta l'antena — `escenari.h`, línia 270

```cpp
CelestialBodyId m_objectiuAntena = CB_EARTH;
```

Canviant `CB_EARTH` per `CB_SUN` apuntaria al Sol.

---

## Afegir una altra sonda real

1. Converteix el model a `.obj` (veure `docs/SONDES.md` a la branca `models-sondes`) i copia'l a `textures/sondes/`.
2. Descarrega el seu kernel `.bsp` de [NAIF](https://naif.jpl.nasa.gov/pub/naif/) a `cbdata/`.
3. Afegeix-lo a la llista `kernels[]` de `CelestialBodyData.cpp` (línies 49-52).
4. Afegeix el seu id a `CelestialBodyData.h` i a `cbList` (`CelestialBodyData.cpp`, línies 36-37).
5. Crea-la a `creaEscenari()` dins del `if (escalaReal)`, com les Voyager (línies 594-595), i dona-li la categoria (línies 619-620).

---

## Pendent

- **Zoom a escala real:** la càmera no es pot apropar a menys de 0,1 UA de cap cos, i per això no es veuen de prop ni els planetes ni les Voyager. Els límits són a `main.cpp` (`CalcularLimitsCameraPerCos`) i a `visualitzacio.cpp` (`p_near` a `Projeccio_Perspectiva` i a `Vista_Esferica`).
- **Fitxers `.mbin`:** el programa regenera `milano_gotg.mbin` i crea `voyager.mbin` cada cop que s'executa. No s'han de pujar; caldria posar `*.mbin` al `.gitignore`.
- **Textures noves:** a `textures/planet/` hi ha Plutó, Caront, Europa, Ganimedes, Cal·listo, Tità, Ceres, Eris, Haumea i Makemake (2048×1024), però encara no s'utilitzen al codi.
