# Guia de l'Entorn i Arquitectura — Simulador del Sistema Solar

> **Projecte:** Simulador Gràfic Interactiu del Sistema Solar (VGI · UAB · ABP Grup 05)  
> **Document complementari:** Per a la cerca detallada de signatures, variables globals, camps de classes, números de línia i uniforms de shaders, consulteu la [Referència Tècnica Completa de Fitxers i Símbols](./REFERENCIA_FITXERS_I_SIMBOLS.md).

---

## Índex

1. [Visió general i stack tecnològic](#1-visió-general-i-stack-tecnològic)
2. [Entorn de compilació i dependències](#2-entorn-de-compilació-i-dependències)
3. [Estructura de directoris i mapa de fitxers](#3-estructura-de-directoris-i-mapa-de-fitxers)
4. [Arquitectura de mòduls i comunicació](#4-arquitectura-de-mòduls-i-comunicació)
5. [Cicle de vida i flux d'execució frame a frame](#5-cicle-de-vida-i-flux-dexecució-frame-a-frame)
6. [Graf d'escena, simulació orbital i efemèrides (CSPICE)](#6-graf-descena-simulació-orbital-i-efemèrides-cspice)
7. [Pipeline de renderitzat, il·luminació i shaders](#7-pipeline-de-renderitzat-illuminació-i-shaders)
8. [Gestió de recursos, precàrrega asíncrona i models 3D](#8-gestió-de-recursos-precàrrega-asíncrona-i-models-3d)
9. [Interfície d'usuari (Dear ImGui), càmeres, controls i col·lisions](#9-interfície-dusuari-dear-imgui-càmeres-controls-i-collisions)
10. [Guia ràpida: «On tocar si vull fer...?»](#10-guia-ràpida-on-tocar-si-vull-fer)
11. [Estat actual d'implementació i notes tècniques conegudes](#11-estat-actual-dimplementació-i-notes-tècniques-conegudes)

---

## 1. Visió general i stack tecnològic

L'aplicació és un simulador gràfic interactiu del Sistema Solar desenvolupat en **C++** sobre l'entorn docent **EntornVGI** (UAB), migrat i adaptat a **OpenGL 4.6 Core Profile** amb interfície moderna en **Dear ImGui**. Suporta dos modes d'exploració commutables en directe: **Mode Didàctic (Intuïtiu)** amb escales comprimides i òrbites circulars, i **Mode a Escala Real** basat en efemèrides astronòmiques reals de la **NASA CSPICE** (incloent les sondes **Voyager 1 i 2**).

| Component | Tecnologia / Versió | Funció dins del projecte |
|---|---|---|
| **Llenguatge i compilador** | C++ (MSVC `v145`, Visual Studio 2022/2026, `/utf-8`) | Lògica d'aplicació, graf d'escena, col·lisions i motor gràfic |
| **API Gràfica** | OpenGL 4.6 Core + **GLEW** | Renderitzat programable (VAO/VBO/EBO, shaders GLSL 460, debug output, MSAA x4) |
| **Finestra i entrada** | **GLFW 3.4** (`include/GLFW/`) | Creació de finestra, context OpenGL, teclat, ratolí, roda i temps (`glfwGetTime`) |
| **Interfície gràfica** | **Dear ImGui v1.89.4 WIP** (`include/ImGui/`) | Selector de modes, barra superior, panell de temps/timelapse, dates destacades, HUD astronòmic i etiquetes 2D |
| **Matemàtiques 3D** | **GLM** (`include/glm/`) | Vectors, matrius `mat3`/`mat4`, projecció perspectiva dinàmica, `lookAt`, `project` |
| **Càrrega d'imatges** | **SOIL2** (`include/gl/SOIL2.h`, `lib/x64/soil2.lib`) | Descodificació a RAM i càrrega de textures 2D, mapes normals, panorama equirectangular 8K i cubemaps |
| **Efemèrides astronòmiques** | **NASA CSPICE** (`include/cspice/`, `lib/x64/cspice.lib`, `cbdata/`) | Kernels JPL DE440, planetes exteriors (`outer_planets_lite_1800_2200.bsp`) i Voyager 1/2 (1977–2100), integrats al Mode a Escala Real |
| **Diàlegs natius** | **NFD** (`include/ImGui/nfd.h`, `lib/x64/nfd_d.lib`) | Enllaçat al projecte (llegat d'EntornVGI per obrir fitxers) |

---

## 2. Entorn de compilació i dependències

- **Solució:** [EntornVGI.slnx](../Entorn-GLFW-GL4.6-ImGui/EntornVGI.slnx)
- **Projecte Visual Studio:** [EntornVGI.vcxproj](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/EntornVGI.vcxproj) i [EntornVGI.vcxproj.filters](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/EntornVGI.vcxproj.filters)
- **Arquitectura recomanada i suportada:** **`x64`** (`Debug|x64` o `Release|x64`).
  - Les configuracions `Win32` no tenen `AdditionalIncludeDirectories` (`..\include`) ni `cspice.lib` (que només existeix a `lib\x64\`).
- **Configuració clau a `Debug|x64` i `Release|x64`:**
  - `AdditionalIncludeDirectories`: `..\include`
  - `AdditionalLibraryDirectories`: `..\lib\x64`
  - `AdditionalDependencies`:
    - `Debug|x64`: `cspice.lib;glfw3dll.lib;opengl32.lib;glew32.lib;glew32s.lib;SOIL2.lib;nfd_d.lib`
    - `Release|x64`: `cspice.lib;glfw3.lib;opengl32.lib;glew32.lib;glew32s.lib;SOIL2.lib;nfd_d.lib`
  - `AdditionalOptions`: `/utf-8` (necessari per als literals en català amb accents i símbols a `InterficieUI.cpp` i consola Windows UTF-8).
  - **Post-Build Event:** copia automàticament `..\lib\x64\*.dll` (`glew32.dll`, `glfw3.dll`) a `$(OutDir)`.
- **Directori de treball en execució:** ha de ser `Entorn-GLFW-GL4.6-ImGui\EntornVGI\` perquè totes les rutes relatives (`shaders/...`, `textures/...`, `cbdata/...`) es resolen respecte a aquesta carpeta.

---

## 3. Estructura de directoris i mapa de fitxers

### 3.1 Arbre del repositori

```text
SISTEMA-SOLAR-VGI/
├── README.md                                # Descripció general, equip (Grup 05) i compilació
├── docs/                                    # Documentació funcional, tècnica i catàlegs
│   ├── GUIA_ARQUITECTURA_ENTORN.md          # (Aquest document) Guia global de l'entorn i arquitectura
│   ├── REFERENCIA_FITXERS_I_SIMBOLS.md      # Inventari complet de fitxers, funcions, structs i shaders
│   ├── REQUISITS_PRINCIPALS.md              # Abast, requisits funcionals (RF-01..RF-12) i no funcionals
│   ├── Casos d'Ús_ Simulador del Sistema Solar.md
│   ├── actes/                               # Actes ABP 1..7 en PDF
│   └── planetes/                            # Catàleg astronòmic de referència (planetes.json + textures font)
└── Entorn-GLFW-GL4.6-ImGui/
    ├── EntornVGI.slnx                       # Solució Visual Studio
    ├── include/                             # Capçaleres de tercers: cspice/, gl/, GLFW/, glm/, ImGui/
    ├── lib/                                 # Llibreries estàtiques i DLLs (Win32/ i x64/)
    └── EntornVGI/                           # Codi font C++, shaders i recursos runtime
        ├── main.h / main.cpp                # Punt d'entrada, bucle principal, GLFW, càmeres, col·lisions coet i UI↔GL
        ├── constants.h                      # Constants globals, macros i structs base (CColor, CEsfe3D, CVAO, LLUM...)
        ├── framework.h                      # Capçalera comuna d'includes externs i pragmes MSVC
        ├── InterficieUI.h / .cpp            # Tota la interfície Dear ImGui, dates destacades i struct EstatSimulacio
        ├── escenari.h / .cpp                # Graf d'escena (Object, EsferaInt, AnellInt, EsferaReal, ModelReal, Escenari)
        ├── colisions.h / .cpp               # Detecció de col·lisions AABB vs BoundingSphere per a la nau Milano
        ├── escena.h / .cpp                  # Dibuix d'eixos, skybox (cubemap i panoràmic), Escenari i nau Milano
        ├── visualitzacio.h / .cpp           # Projecció dinàmica, Vista_Esferica/Navega, Iluminacio, SOIL2 i panorama 2D
        ├── GestorRecursos.h / .cpp          # Cache compartit de textures/VAOs, precàrrega multi-fil i cache d'uniforms
        ├── CelestialBodyData.h / .cpp       # Enum CelestialBodyId i embolcall NASA CSPICE (efemèrides, rotacions i radis)
        ├── objLoader.h / .cpp               # Carregador Wavefront OBJ/MTL v3.0 amb tangents, normal map i cache .mbin v2
        ├── shader.h / .cpp                  # Compilació, enllaç i enviament d'uniforms de programes GLSL
        ├── material.h / .cpp                # Enviament de propietats de material als shaders
        ├── glut_geometry.h / .cpp           # Primitives VAO/VBO/EBO (esfera amb tangents, disc/anell, corbes Hermitte...)
        ├── quatern.h / .cpp                 # Àlgebra i interpolació de quaternions (llegat EntornVGI)
        ├── shaders/                         # 16 fitxers GLSL (8 programes: eixos, skybox, skybox_panorama, phong, normal_mapping, flat, gouraud, inst)
        ├── textures/                        # Textures runtime: sun/, planet/, skybox/ (incl. MilkyWayPanorama8K.jpg), coet/ (milano_gotg.* + NormalMap.png), sondes/voyager/
        ├── cbdata/                          # Kernels binaris/text de NASA SPICE (.bsp, .tls, .tpc) i SUMMARY.txt
        └── Assets/rock/                     # Model/textures de roca (rock.obj, rock.mtl, rock.png, NormalMapRock.png) no integrat encara
```

### 3.2 Mapa de responsabilitats dels fitxers font (`EntornVGI/`)

| Fitxer(s) | Línies | Classificació | Responsabilitat principal |
|---|---:|---|---|
| [main.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/main.h) / [main.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/main.cpp) | 196 / 2370 | **Base + Sistema Solar** | Inicialització GLFW/GLEW/ImGui, globals del motor, bucle principal, sincronització `EstatSimulacio` ↔ OpenGL, precàrrega i normal map del coet, límits/col·lisions Milano, skybox panoràmic, càmeres adaptatives i callbacks d'entrada. |
| [InterficieUI.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/InterficieUI.h) / [InterficieUI.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/InterficieUI.cpp) | 277 / 2225 | **Sistema Solar** | Estat únic de simulació (`EstatSimulacio`), estil/fonts catalanes, selector modal, barra de menú per mode, control de temps/timelapse, dates destacades (Missions Voyager i fites astronòmiques), fitxa HUD i etiquetes 2D. |
| [escenari.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/escenari.h) / [escenari.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/escenari.cpp) | 350 / 763 | **Sistema Solar** | Graf d'escena jeràrquic per a ambdós modes (`Object`, `EsferaInt`, `AnellInt`, `EsferaReal`, `ModelReal`), contenidor `Escenari`, òrbites circulars i d'Hermitte (SPICE), sondes Voyager 1/2 amb antena cap a la Terra i llista ordenada d'objectes enfocables. |
| [colisions.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/colisions.h) / [colisions.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/colisions.cpp) | 24 / 98 | **Sistema Solar** | Càlcul de `BoundingSphere` i `BoundingBox` en coordenades de món, prova de col·lisió `colisioAABBEsfera` i generació d'esferes de col·lisió per a tots els objectes d'`Escenari`. |
| [GestorRecursos.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/GestorRecursos.h) / [GestorRecursos.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/GestorRecursos.cpp) | 108 / 489 | **Sistema Solar** | Cache compartit de textures 2D, normal map 1×1 per defecte, cubemap Skybox, VAOs compartits (`GLU_SPHERE`, `GLUT_TORUS`), precàrrega asíncrona en fil secundari i `CacheUniformsShader`. |
| [CelestialBodyData.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/CelestialBodyData.h) / [CelestialBodyData.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/CelestialBodyData.cpp) | 78 / 202 | **Sistema Solar** | Enum d'IDs NAIF (`CelestialBodyId`), catàleg SPICE (`cbList`), càrrega de 9 kernels (`cbdata/`) i consulta d'estats, posicions en UA, rotacions IAU→`ECLIPJ2000`, radis mitjans (`getCB_radii`) i òrbites osculatrius amb CSPICE. |
| [escena.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/escena.h) / [escena.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/escena.cpp) | 34 / 327 | **Base + Sistema Solar** | Dibuix d'eixos (`dibuixa_Eixos`), skybox panoràmic (`dibuixa_SkyboxPanorama`) i cubemap (`dibuixa_Skybox`), còpia d'uniforms (`copiaUniformsShader`), dispatch d'`Escenari` i renderitzat de la nau Milano amb normal mapping (`dibuixa_EscenaGL`). |
| [visualitzacio.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/visualitzacio.h) / [visualitzacio.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/visualitzacio.cpp) | 50 / 796 | **Base + Sistema Solar** | `Projeccio_Perspectiva` (pla *near* dinàmic), `Vista_Esferica` (zoom mínim `1e-8`), `Vista_Navega`, `Iluminacio` (8 llums), `instancia`, `deixos`/`draw_Eixos`, `Fons` i carregadors SOIL2 (`loadIMA_SOIL`, `loadPanoramaTexture`, `loadCubemap`). |
| [objLoader.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/objLoader.h) / [objLoader.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/objLoader.cpp) | 163 / 1205 | **Base optimitzada (v3.0)** | Carregador `.obj`/`.mtl` d'una passada amb càlcul de tangents (`location 4`), normal map (`LoadNormalMap`/`draw_TriVAO_OBJ_NormalMap`), cache binària `.mbin` v2, precàrrega CPU thread-safe i renderitzat VBO+EBO (usat per la Milano i les Voyager 1/2). |
| [shader.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/shader.h) / [shader.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/shader.cpp) | 71 / 570 | **Base EntornVGI** | Classe `Shader`: lectura de fitxers GLSL, compilació, enllaç, registre d'errors (`GLSL_Error.*`) i setters d'uniforms. |
| [glut_geometry.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/glut_geometry.h) / [glut_geometry.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/glut_geometry.cpp) | 2931 / 9826 | **Base + Extensions** | Registre global `VAOList[50]` i generadors de primitives. **Extensions del projecte:** `loadgluSphere_EBO` amb tangents (`location 4`), `loadgluPartialDisk_EBO` amb UVs polars per a anells i corbes d'Hermitte sobre `std::vector<CState3D>` amb color uniforme `(0.7, 0.7, 0.7, 0.7)`. |
| [material.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/material.h) / [material.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/material.cpp) | 19 / 108 | **Base EntornVGI** | `SeleccionaColorMaterial`: envia `sw_intensity`, `sw_material` i `material.*` als shaders. |
| [constants.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/constants.h) | 218 | **Base + Sistema Solar** | Constants globals, structs (`CColor`, `CEsfe3D`, `CVAO`, `LLUM`, `MATERIAL`...), més `SISTEMA_SOLAR`, `NORMAL_MAP_SHADER` i `p_far = 50000.0`. |
| [framework.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/framework.h) | 58 | **Base EntornVGI** | Agrupa `<gl/glew.h>`, `<GLFW/glfw3.h>`, GLM, `"glut_geometry.h"`, `"gl/SOIL2.h"`, `<vector>`, `<string>` i `"constants.h"`. |
| [quatern.h](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/quatern.h) / [quatern.cpp](../Entorn-GLFW-GL4.6-ImGui/EntornVGI/quatern.cpp) | 60 / 826 | **Llegat EntornVGI** | Llibreria d'operacions i interpolació (Lerp/Slerp) amb `GL_Quat` (inclosa a `visualitzacio.cpp`, sense ús actiu al simulador). |

---

## 4. Arquitectura de mòduls i comunicació

### 4.1 Diagrama d'arquitectura

```mermaid
flowchart TD
    UI["InterficieUI (Dear ImGui)\nSelector, Menús, Temps, Dates Destacades, HUD, Etiquetes"]
    STAT["g_EstatSimulador (EstatSimulacio)\nFlags de sincronització, focus, temps, opcions"]
    MAIN["main.cpp / main.h\nBucle GLFW, Callbacks, Càmeres, SincronitzarEstatSimuladorAmbOpenGL"]
    COL["colisions.cpp\nBoundingSphere, BoundingBox, colisioAABBEsfera"]
    ESC_MOD["escena.cpp\ndibuixa_SkyboxPanorama / dibuixa_Skybox / dibuixa_Eixos / dibuixa_EscenaGL"]
    VIS["visualitzacio.cpp\nProjeccio_Perspectiva, Vista_Esferica, Vista_Navega, Iluminacio, loadPanoramaTexture"]
    SCEN["Escenari (escenari.cpp)\nGraf d'escena: Object -> EsferaInt / AnellInt / EsferaReal / ModelReal"]
    REC["GestorRecursos\nCache textures 2D, Skybox, NormalMap 1x1, VAOs, CacheUniformsShader"]
    OBJ["COBJModel (objLoader.cpp)\nNau Milano (+ NormalMap) i Sondes Voyager 1/2 (.obj / .mbin v2)"]
    GEO["glut_geometry.cpp\nVAOList[50]: Esfera+Tangents, Disc, Òrbita, Hermitte, Skybox"]
    SHD["Shader (shader.cpp)\nshaders/*.vert, *.frag (GLSL 460)"]
    CBD["CelestialBodyData\nEnum CelestialBodyId + API NASA CSPICE (cbdata/)"]

    UI <-->|"Llegeix / modifica estat i flags"| STAT
    MAIN <-->|"Processa flags i actualitza rellotge"| STAT
    MAIN -->|"Projecció, Vista, Llums, Panorama"| VIS
    MAIN -->|"Dibuix de frame"| ESC_MOD
    MAIN -->|"ComprovarColisioMilano()"| COL
    MAIN -->|"Precàrrega async + pujada GPU"| REC
    MAIN -->|"Precàrrega async + NormalMap Milano"| OBJ
    MAIN -->|"updateVariables(tJ2000)"| SCEN

    COL -->|"obtenirEsferesEscenari()"| SCEN
    ESC_MOD -->|"Dibuixa astres, òrbites i sondes"| SCEN
    ESC_MOD -->|"Dibuixa nau Milano (CAM_NAVEGA)"| OBJ
    ESC_MOD -->|"Eixos i cub Skybox"| VIS
    ESC_MOD -->|"drawCubeSkybox()"| GEO

    SCEN -->|"Textures i CacheUniformsShader"| REC
    SCEN -->|"Sondes Voyager 1/2 (ModelReal)"| OBJ
    SCEN -->|"draw_TriEBO_Object / loadgluDisk_EBO / Hermitte"| GEO
    SCEN -->|"Posicions, rotacions, radis i òrbites SPICE"| CBD
    UI -.->|"Enum CelestialBodyId"| CBD
    REC -->|"AssegurarVAOsEscenari()"| GEO
    MAIN -->|"loadFileShaders()"| SHD
```

### 4.2 Patrons de comunicació entre mòduls

1. **Estat únic compartit UI ↔ Motor (`g_EstatSimulador`)**:
   - `InterficieUI` no executa crides OpenGL directes sobre l'escena; es limita a mutar `EstatSimulacio g_EstatSimulador` (`main.cpp:35`) i activar flags booleans:
     - `configuracioInicialPendent`: primera entrada des del selector de modes.
     - `canviModeDirectePendent`: commutació en directe entre `INTUITIU` (`escenaris[0]`) i `ESCALA_REAL` (`escenaris[1]`).
     - `recalculEfemeridesNecessari`: força un `updateVariables(..., forcarActualitzacio=true)` quan l'usuari canvia la data/hora manualment o tria una data destacada (fins i tot en pausa).
     - `canviCameraPendent`: reposiciona `OPV` o commuta a `CAM_NAVEGA`.
   - `main.cpp::SincronitzarEstatSimuladorAmbOpenGL()` consumeix i neteja aquests flags al principi de cada `OnPaint()`.
2. **Dades de CPU cap als shaders sense lectures GPU (`ParametresIluminacioEscenari` + `CacheUniformsShader`)**:
   - `dibuixa_Escena()` empaqueta `ProjectionMatrix`, `llumGL[8]`, `llum_ambient` i `ifixe` dins `ParametresIluminacioEscenari` i ho passa a `Escenari::dibuixaEscenari()`, que utilitza dos `CacheUniformsShader` estàtics (`s_cachePhong` i `s_cacheNormalMap`).
   - Per a la nau Milano amb normal mapping, `escena.cpp` sincronitza els uniforms del shader Phong cap al shader `normal_mapping` mitjançant `copiaUniformsShader()`.
3. **Estat i col·lisions de la nau Milano (`extern` + `colisions`)**:
   - `posMilano`, `angleMilano` i `inclinacioMilano` es defineixen a `main.cpp:38-41`, es modifiquen pels callbacks d'entrada (`Teclat_Navega`, `OnMouseMove`) i es llegeixen com a `extern` des d'`escena.cpp` (`escena.h:30-32`).
   - Les caixes locals de la nau (`g_milanoMinLocal`, `g_milanoMaxLocal`) es calculen un cop a `CalcularLimitsMilano()` (`main.cpp:491`) i s'avaluen contra `obtenirEsferesEscenari(escenariActual)` (`colisions.cpp:75`) dins `ComprovarColisioMilano()` (`main.cpp:1526`).

---

## 5. Cicle de vida i flux d'execució frame a frame

### 5.1 Arrencada (`main()`, `main.cpp:2098-2360`)

1. **Consola i finestra:** activa UTF-8 a la consola Windows (`SetConsoleOutputCP`/`SetConsoleCP`), inicialitza GLFW, demana MSAA x4 (`GLFW_SAMPLES = 4`), crea la finestra `1280×720` i el context OpenGL.
2. **GLEW i depuració GL 4.6:** inicialitza GLEW (`glewExperimental = GL_TRUE`), consulta versió OpenGL (`GetGLVersion`), habilita `GL_MULTISAMPLE` i `GL_TEXTURE_CUBE_MAP_SEAMLESS`, i registra `glDebugOutput` si el context té `GL_CONTEXT_FLAG_DEBUG_BIT`.
3. **Estat base i shaders (`InitGL()`, `main.cpp:52-344`):** inicialitza totes les globals heretades d'EntornVGI (càmera, 8 llums `llumGL[0..7]`, materials, `skP_programID`/`panoramaTexture`), crida `initVAOList()`, compila els 4 shaders base (`eixos`, `skybox`, `phong_shdrML`, `normal_mapping`) i construeix el VAO del cub Skybox (`loadCubeSkybox_VAO()`). *(El shader `skybox_panorama` i la textura `MilkyWayPanorama8K.jpg` es carreguen sota demanda a `OnVistaSkyBoxPanorama()` en entrar a l'escena.)*
4. **Callbacks GLFW:** registra `OnSize` (window i framebuffer), `OnMouseButton`, `OnMouseMove`, `OnMouseWheel`, `OnKeyDown`, `error_callback` i `OnPaint`.
5. **Dear ImGui:** crea el context ImGui, aplica tema fosc i fonts catalanes (`InterficieUI::InicialitzarEstil()`) i inicialitza `ImGui_ImplGlfw_InitForOpenGL(window, true)` + `ImGui_ImplOpenGL3_Init("#version 130")`.
6. **Reserva d'escenaris i precàrrega en segon pla:** reserva `escenaris = new Escenari[2]` (inicialització mandrosa per mode en entrar o commutar) i llança dos fils en paral·lel:
   - `IniciarPrecarregaCoet()` → descodifica `textures/coet/milano_gotg.obj` (o `.mbin` v2 amb tangents) i `texture-1.png` a RAM.
   - `GestorRecursos::IniciarPrecarregaEscena()` → descodifica les 6 cares del Skybox cubemap i les 18 textures planetàries/normal maps a RAM.

### 5.2 Bucle principal per fotograma (`main.cpp:2261-2324`)

```mermaid
flowchart LR
    A["1. delta = glfwGetTime() - prev"] --> B["2. Si !mostrarSelectorModes:\nAvancarSegons(delta)\nupdateVariables(tJ2000)"]
    B --> C["3. Pujada progressiva GPU:\nProcessarCuaPujadaGPU(3)\nFinalitzarCarregaCoetGPU(false)"]
    C --> D["4. glfwPollEvents()\n(ImGui + callbacks GLFW)"]
    D --> E["5. draw_Menu_ImGui()\nUI + Etiquetes 2D\n(usa matrius frame anterior)"]
    E --> F["6. OnPaint(window)\nSincronitzarEstat -> Projeccio\n-> Vista -> configura_Escena\n-> dibuixa_Escena()"]
    F --> G["7. ImGui RenderDrawData()\n+ glfwSwapBuffers()"]
```

> **Detall important d'ordre:** `draw_Menu_ImGui()` (pas 5) s'executa **abans** d'`OnPaint()` (pas 6). Per tant, les etiquetes 2D projectades amb `glm::project` usen la `ViewMatrix` i `ProjectionMatrix` del fotograma immediatament anterior, i els canvis fets a la UI al frame `N` es sincronitzen amb OpenGL en el pas 6 del mateix frame `N`.

### 5.3 Tancament i alliberament de recursos (`main.cpp:2331-2358`)

1. Tancament d'ImGui (`ImGui_ImplOpenGL3_Shutdown`, `ImGui_ImplGlfw_Shutdown`, `DestroyContext`).
2. `delete[] escenaris;` → destrueix cada `Escenari` (`alliberaEscenari()` elimina tots els `Object` arrel i recursivament els fills, alliberant VAOs d'`AnellInt`/`EsferaReal`, models `COBJModel` de `ModelReal`, i cridant `unloadCspiceKernels()`).
3. Espera i neteja de la nau Milano (`g_coetPreloadThread.join()`, `COBJModel::FreePreloadData`, `delete ObOBJ`, que també allibera `iNormalMapID`).
4. `GestorRecursos::AlliberarTot()` → cancel·la el fil de precàrrega, allibera buffers CPU, destrueix les textures compartides i elimina els VAOs compartits (`GLU_SPHERE`, `GLU_DISK`, `GLUT_TORUS`, `CUBE_SKYBOX`) **abans** de destruir la finestra.
5. `glfwDestroyWindow(window)` i `glfwTerminate()`.

---

## 6. Graf d'escena, simulació orbital i efemèrides (CSPICE)

### 6.1 Jerarquia de classes d'`Escenari` (`escenari.h/.cpp`)

- **`Object`** (classe base abstracta, no copiable): conté `m_trMatrix`, `m_scale` (radi per a la càmera i col·lisions), `m_id` (`CelestialBodyId`), `m_categoria` (`CategoriaObjecte`), `m_enfocable`, `m_mostrarEtiqueta`, `m_ordreMenu`, textures (`m_textureID`, `m_normalMapID`, `m_propietariTextures`), `m_parent`, `m_sons` i `m_sw_mat[5]`.
- **`EsferaInt : public Object`** *(Mode Didàctic)*: cos esfèric amb òrbita circular uniforme inclinada (`m_radiOrbita`, `m_angleOrbitaInicial`, `m_velAngular`, `m_inclinacioOrbita`) i rotació axial (`m_angleRotacioInicial`, `m_velRotacio`, `m_inclinacioEix`). Dibuixa l'òrbita amb `GLUT_TORUS` (`GL_LINE_LOOP`, `shaderPhongID`) i l'esfera amb `GLU_SPHERE` (`shaderNormalMapID`).
- **`AnellInt : public Object`** *(ambdós modes)*: disc pla perforat (`m_radiIntern`, `m_radiExtern`, `m_inclinacioEix`) de categoria `ORNAMENTAL` (`m_enfocable = false`, `m_mostrarEtiqueta = false`). Crea el seu propi `CVAO m_vao` amb `loadgluDisk_EBO(m_radiIntern, m_radiExtern, 80, 5)` i es renderitza amb `shaderPhongID`, `sw_twoSided = GL_TRUE`, `GL_BLEND` i `glDepthMask(GL_FALSE)`.
- **`EsferaReal : public Object`** *(Mode a Escala Real)*: cos esfèric amb posició i rotació reals en **Unitats Astronòmiques (UA)** obtingudes de CSPICE:
  - A `update(tempsJ2000, matriuPare)`: calcula `m_trMatrix = getCBposMat(m_id, globalSystemOrigin, tempsJ2000)` i regenera `m_orbitVAO` mitjançant `getOrbitStates(m_id, tempsJ2000, 20)` + `load_Hermitte_Curve_EBO(ps.size(), ps, 0.2f)`. Si SPICE retorna dades buides (fora de cobertura temporal), no regenera ni tanca l'òrbita.
  - A `drawObject(ctx, matriuPare)`: dibuixa l'òrbita (`m_orbitVAO` com a `GL_LINES` amb `shaderPhongID`, color gris clar `(0.7, 0.7, 0.7, 0.7)`) i l'esfera amb `getCBrotMat(m_id, tempsJ2000)` i `shaderNormalMapID`.
- **`ModelReal : public Object`** *(Mode a Escala Real — Sondes Voyager 1/2)*: model 3D `.obj` (`COBJModel* m_model`) posicionat per CSPICE:
  - A `update(tempsJ2000, matriuPare)`: consulta `getCBstate(m_id, globalSystemOrigin, tempsJ2000)`. Marca `m_teDades = (s != 0)` i `m_mostrarEtiqueta = m_teDades` (oculta la sonda i l'etiqueta abans del llançament o fora de rang). Calcula en doble precisió (`glm::dvec3`) el vector unitari `m_dirAntena` cap a `m_objectiuAntena` (`CB_EARTH`).
  - A `drawObject(ctx, matriuPare)`: si `m_model && m_teDades`, construeix una base ortonormal `rotAntena` perquè l'eix `+Y` (antena parabòlica de la Voyager) apunti cap a la Terra, aplica `m_escalaModel` (`1e-4f`) i el centratge `-m_centreModel`, i dibuixa amb `shaderPhongID` (`m_model->draw_TriVAO_OBJ`).
- **`Escenari`**: emmagatzema els objectes direccionables a `std::unordered_map<CelestialBodyId, Object*> m_objectList` i els crea segons el paràmetre `bool escalaReal` de `creaEscenari()`.

### 6.2 Cossos instanciats a `Escenari::creaEscenari()` (`escenari.cpp:525-654`)

En ambdós modes, `CB_SUN` és el node arrel dels 8 planetes, `CB_MOON` és fill de `CB_EARTH` i `AnellInt` és fill de `CB_SATURN` (fora de `m_objectList`). En Mode a Escala Real s'hi afegeixen `CB_VOYAGER1` i `CB_VOYAGER2` com a nodes arrel independents.

| ID (`CelestialBodyId`) | Nom | Pare | Categoria | Ordre menú | Mode Didàctic (`EsferaInt`: radi / òrbita / període) | Mode Escala Real (`EsferaReal` / `ModelReal`) | Normal Map |
|---|---|---|---|---:|---|---|---|
| `CB_SUN` | Sol | *(arrel)* | `ESTRELLA` | 0 | `R=16.0`, `òrb=0`, rot `14.184°/d` | `getCB_radii(CB_SUN)` en UA | Defecte 1×1 |
| `CB_MERCURY` | Mercuri | Sol | `PLANETA` | 10 | `R=2.0`, `òrb=27.0`, `T=87.97 d`, incl. òrb `7.00°` | SPICE DE440 (`199`) + òrbita Hermitte | Real |
| `CB_VENUS` | Venus | Sol | `PLANETA` | 20 | `R=3.5`, `òrb=40.0`, `T=224.70 d`, incl. eix `177.36°` | SPICE DE440 (`299`) + òrbita Hermitte | Real |
| `CB_EARTH` | Terra | Sol | `PLANETA` | 30 | `R=3.7`, `òrb=55.0`, `T=365.256 d`, incl. eix `-23.44°` | SPICE DE440 (`399`) + òrbita Hermitte | Real |
| `CB_MOON` | Lluna | Terra | `SATELLIT_NATURAL` | 31 | `R=1.0`, `òrb=7.0`, `T=27.322 d` | SPICE DE440 (`301`) + òrbita Hermitte | **Real** (`NormalMapMoon.png`) |
| `CB_MARS` | Mart | Sol | `PLANETA` | 40 | `R=2.8`, `òrb=70.0`, `T=686.98 d` | SPICE (`499`) + òrbita Hermitte | Real |
| `CB_JUPITER` | Júpiter | Sol | `PLANETA` | 50 | `R=9.0`, `òrb=105.0`, `T=4332.59 d` | SPICE (`599`) + òrbita Hermitte | Real |
| `CB_SATURN` | Saturn | Sol | `PLANETA` | 60 | `R=7.5`, `òrb=140.0`, `T=10759.2 d` | SPICE (`699`) + òrbita Hermitte | Real |
| *(sense ID)* | Anells de Saturn | Saturn | `ORNAMENTAL` | — | `AnellInt`: `9.0..17.5`, incl. `26.73°` | `AnellInt`: `66900..136770 km` en UA, incl. `26.73°` | Defecte 1×1 |
| `CB_URANUS` | Urà | Sol | `PLANETA` | 70 | `R=5.5`, `òrb=175.0`, `T=30688.5 d`, incl. `97.77°` | SPICE (`799`) + òrbita Hermitte | Defecte 1×1 *(fitxer a disc no enllaçat)* |
| `CB_NEPTUNE` | Neptú | Sol | `PLANETA` | 80 | `R=5.3`, `òrb=210.0`, `T=60195.0 d` | SPICE (`899`) + òrbita Hermitte | Real |
| `CB_VOYAGER1` | Voyager 1 | *(arrel)* | `ASTRE_ARTIFICIAL` | 100 | *(No present)* | `ModelReal` (`voyager.obj`, escala `1e-4`), SPICE `-31`, antena → Terra | — *(Phong)* |
| `CB_VOYAGER2` | Voyager 2 | *(arrel)* | `ASTRE_ARTIFICIAL` | 101 | *(No present)* | `ModelReal` (`voyager.obj`, escala `1e-4`), SPICE `-32`, antena → Terra | — *(Phong)* |

### 6.3 Modes de simulació i integració amb NASA CSPICE

- **Dos escenaris diferenciats (`escenaris[0]` i `escenaris[1]`):**
  - `escenaris[0]` s'inicialitza amb `creaEscenari(..., false)` (**Mode Didàctic**, òrbites circulars i mides pedagògiques).
  - `escenaris[1]` s'inicialitza amb `creaEscenari(..., true)` (**Mode a Escala Real**, coordenades i radis reals en UA mitjançant NASA CSPICE).
  - La commutació en directe (`Tab` o botó `"Canviar"`) conserva data/hora, focus, mode de càmera i ràtio de zoom relatiu (`EstatVistaTransicio`).
- **Kernels i càlculs CSPICE (`CelestialBodyData.h/.cpp` + `cbdata/`):**
  - `loadCspiceKernels()` es crida dins `Escenari::creaEscenari()` i carrega 9 kernels (`naif0012.tls`, `pck00011.tpc`, `de440.bsp`, `outer_planets_lite_1800_2200.bsp`, `Voyager_1.a54206u_V0.2_merged.bsp`, `Voyager_2.m05016u.merged.bsp`, `vgr1.x2100.bsp`, `vgr2.x2100.bsp`, `gm_de440.tpc`).
  - Els planetes exteriors utilitzen els IDs de centre planetari (`499` Mart, `599` Júpiter, `699` Saturn, `799` Urà, `899` Neptú) gràcies a `outer_planets_lite_1800_2200.bsp`.
  - `getCBposMat` retorna posicions en **UA** (`J2000`), `getCBrotMat` transforma el marc `IAU_*` a **`ECLIPJ2000`**, `getCB_radii` retorna el radi mitjà en **UA** via `bodvrd_c(..., "RADII", ...)` i `getOrbitStates` mostreja `nStates` punts osculatrius via `oscltx_c` protegint contra dates fora de cobertura temporal.
  - La conversió de data/hora gregoriana a segons des de J2000.0 es fa a `main.cpp::toJ2000Seconds()` (`L2077-2095`).

---

## 7. Pipeline de renderitzat, il·luminació i shaders

### 7.1 Ordre de dibuix per frame (`OnPaint` → `dibuixa_Escena`)

1. **Projecció (`Projeccio_Perspectiva`)**: `FOV = 60°`, pla *near* dinàmic `nearPlane = max(zoom * 0.001, 1e-7)` (imprescindible per apropar-se a planetes i sondes en UA a escala real sense retalls de frustum), `p_far = 50000.0`.
2. **Vista (`Vista_Esferica` / `Vista_Navega`)**:
   - En `CAM_ESFERICA`: calcula `lookAt` en coordenades esfèriques `(R, alfa, beta)` amb `POLARZ` (`opv.R >= 1e-8`), i aplica `glm::translate(ViewMatrix, -posObjecte)` amb `m_trMatrix[3]` del cos enfocat.
   - En `CAM_NAVEGA`: càmera en 3a persona darrere la nau Milano usant la direcció 3D (`angleMilano` + `inclinacioMilano`): `cameraPos = posMilano - direccio * 8.0f`, mirant a `posMilano + direccio * 3.0f + (0, 0, -3)`.
3. **Skybox (`dibuixa_SkyboxPanorama` / `dibuixa_Skybox`)**:
   - Per defecte (`usarSkyboxPanoramico = true`), renderitza la textura equirectangular 8K `textures/skybox/MilkyWayPanorama8K.jpg` sobre el cub Skybox amb el shader `skybox_panorama` (`GL_LEQUAL`, `glDepthMask(GL_FALSE)`, profunditat `pos.xyww`).
   - Si `usarSkyboxPanoramico == false`, recorre al cubemap clàssic (`dibuixa_Skybox`, shader `skybox`).
4. **Eixos de guia (`dibuixa_Eixos`, shader `eixos`)**: si `eixos == true`, dibuixa 3 línies de longitud 300 (X vermell, Y verd, Z cian).
5. **Sistema Solar (`Escenari::dibuixaEscenari`)**:
   - Sincronitza projecció, vista, `normalMatrix` i llums al shader `normal_mapping` des de CPU (`SincronitzarShaderNormalMap`).
   - Recorre el graf d'escena alternant shader només quan cal (`activarShaderSiCal`):
     - **Òrbites** → `phong_shdrML` (emissiu pur; `GL_LINE_LOOP` sobre `VAOList[GLUT_TORUS]` en didàctic, `GL_LINES` sobre `m_orbitVAO` en escala real).
     - **Esferes (`EsferaInt` / `EsferaReal`)** → `normal_mapping` (`GL_TEXTURE0` albedo, `GL_TEXTURE1` normal map, `bumpStrength = 0.3`, `emissionScale = 1.0`, `VAOList[GLU_SPHERE]`, `uNormalMatrixPV`).
     - **Anells de Saturn (`AnellInt`)** → `phong_shdrML` (`sw_twoSided = GL_TRUE`, `GL_BLEND`, `glDepthMask(GL_FALSE)`, `AnellInt::m_vao`).
     - **Sondes Voyager 1/2 (`ModelReal`)** → `phong_shdrML` (`m_model->draw_TriVAO_OBJ`, antena orientada cap a la Terra).
6. **Nau Milano (`dibuixa_EscenaGL`)**: només visible quan `camera == CAM_NAVEGA` (`mostrarMilano == true`). Activa `GL_CULL_FACE` (`GL_BACK`), escala `0.2f` al voltant de `centreModel(5.05, 0.71, -7.55)` i, si té `iNormalMapID` (`textures/coet/NormalMap.png`), renderitza amb `normal_mapping` (`copiaUniformsShader`, `emissionScale = 0.3f`, `bumpStrength = 1.0f`, `draw_TriVAO_OBJ_NormalMap`) i restaura `emissionScale = 1.0f`, `bumpStrength = 0.3f` en acabar; altrament fa fallback a `phong_shdrML`.
7. **Interfície i Etiquetes 2D (`ImGui_ImplOpenGL3_RenderDrawData`)**: superposa els panells ImGui i les etiquetes al viewport.

### 7.2 Sistema d'il·luminació

- **Llum solar principal (`llumGL[0]`):** llum puntual fixa (`fixedLight = true`) a `(0, 0, 0, 1)`, difusa i especular blanques `(1,1,1,1)` i atenuació quadràtica `a = 0.00004, b = 0, c = 1`.
- **Sol autoemissiu:** `CB_SUN` té `m_sw_mat[0] = true` (canal emissiu actiu quan `iluminacioSolarDirecta == true`).
- **Vista Clara (`vistaClaraAmbient`):** activa `llum_ambient` (`LightModelAmbient = (0.5, 0.5, 0.5, 1.0)`) i `sw_material[1]` per il·luminar també la cara nocturna dels planetes i sondes.
- **Control dinàmic a `normal_mapping.frag`:** uniforms `emissionScale` (defecte `1.0`; `0.3` per a la Milano) i `bumpStrength` (defecte `0.3` per als planetes; `1.0` per a la Milano).
- **Il·luminació bilateral (`sw_twoSided`):** usada als anells de Saturn (`0.35 + 0.65 * abs(dot(L, N))`).

### 7.3 Resum dels 8 programes GLSL (`shaders/`)

| Programa | Fitxers | Estat | Atributs (`location`) | Unitats de textura | Ús real |
|---|---|---|---|---|---|
| **Eixos** | `eixos.vert`, `eixos.frag` | Actiu | `0`: pos, `1`: color | Cap | Eixos de coordenades (X/Y/Z) |
| **Skybox Panorama** | `skybox_panorama.vert`, `.frag` | **Actiu (defecte)** | `0`: pos | `0`: `panorama` (`sampler2D`) | Fons estel·lar equirectangular 8K (`MilkyWayPanorama8K.jpg`) |
| **Skybox Cubemap** | `skybox.VERT`, `skybox.FRAG` | Actiu (alternatiu) | `0`: pos | `0`: `skybox` (`samplerCube`) | Fons estel·lar cúbic si `usarSkyboxPanoramico == false` |
| **Phong ML** | `phong_shdrML.vert`, `.frag` | Actiu | `0`: pos, `1`: color, `2`: normal, `3`: UV | `0`: `texture0` | Òrbites, anells de Saturn (`sw_twoSided`), sondes Voyager 1/2, fallback Milano |
| **Normal Map** | `normal_mapping.vert`, `.frag` | Actiu | `0..3` + `4`: `in_Tangent` | `0`: `texture0`, `1`: `normalMap` | Totes les esferes (`EsferaInt`/`EsferaReal`) i nau Milano (`bumpStrength`/`emissionScale`) |
| **Flat ML** | `flat_shdrML.vert`, `.frag` | Llegat | `0..3` | `0`: `texture0` | No utilitzat al simulador |
| **Gouraud ML** | `gouraud_shdrML.vert`, `.frag` | Llegat | `0..3` | `0`: `texture0` | No utilitzat al simulador |
| **Gouraud Inst** | `gouraud_shdrML_inst.vert`, `.frag` | Incomplet | `0..3` + `4`: `????` | `0`: `texture0` | Plantilla inacabada (no compila GLSL) |

---

## 8. Gestió de recursos, precàrrega asíncrona i models 3D

### 8.1 `GestorRecursos` (Textures 2D, Skybox i VAOs compartits)

Per evitar congelar l'arrencada i no duplicar VRAM entre `escenaris[0]` i `escenaris[1]`, `GestorRecursos` implementa un pipeline productor-consumidor:

1. **Fil secundari (`IniciarPrecarregaEscena()`):** descodifica amb `SOIL_load_image` les 6 cares del Skybox cubemap (`textures/skybox/*.png`) i les 18 textures de `kTexturesPrecarrega2D` a memòria RAM (`ImatgeCPU`), protegides amb `s_mutex`.
2. **Pujada progressiva al fil OpenGL (`ProcessarCuaPujadaGPU(3)`):** puja fins a 3 textures per frame a GPU (mipmaps, `GL_REPEAT`, filtrat trilineal i anisotropia `8x`) i allibera la RAM.
3. **Finalització garantida (`FinalitzarPrecarregaGPU()`):** fa `join()` i buida la cua restant abans de `creaEscenari()`.
4. **Cerca en 3 nivells (`ObtenirTextura2D(ruta)`):** normalitza la ruta (`\` → `/`, treu `./`) i busca a: (1) cache GPU `s_cacheTextures2D`, (2) cua CPU pendent, (3) càrrega síncrona de disc (usada p. ex. per `NormalMapMoon.png`, que no és a `kTexturesPrecarrega2D`).
5. **Recursos compartits únics:** `ObtenirNormalMapPerDefecte()` (textura `1×1` `{128, 128, 255}`) i `AssegurarVAOsEscenari()` (`VAOList[GLU_SPHERE]` i `VAOList[GLUT_TORUS]`). Els `Object` creats amb `GestorRecursos` tenen `m_propietariTextures = false`.

### 8.2 Nau Milano, Sondes Voyager i carregador `objLoader` v3.0 (`.obj` / `.mbin` v2)

`GestorRecursos` **no gestiona models `.obj`**. Tant la nau **Milano** com les sondes **Voyager 1/2** utilitzen `COBJModel`:

1. **Format intercalat amb tangents i cache `.mbin` v2:**
   - `VertexOBJ` ocupa ara **44 bytes** (11 `float`: posició `location 0`, normal `location 2`, UV `location 3` i tangent `location 4`).
   - Durant `LoadToCPU()`, `CalculaTangents()` calcula tangents per triangle i els ortogonalitza per Gram-Schmidt.
   - La cache binària `.mbin` utilitza la **versió 2** (capçalera `"MBIN"` v2, invalidant automàticament caches v1 sense tangents).
   - `COBJModel::LoadNormalMap()` carrega una textura de mapa normal a `iNormalMapID`, i `draw_TriVAO_OBJ_NormalMap()` l'enllaça a `GL_TEXTURE1` (`uniform "normalMap"`).
2. **Flux de la nau Milano (`main.cpp`):**
   - `IniciarPrecarregaCoet()` descodifica `textures/coet/milano_gotg.obj` (o `.mbin` v2) i `texture-1.png` en un fil secundari.
   - `FinalitzarCarregaCoetGPU()` calcula els límits locals AABB (`CalcularLimitsMilano()`), puja la geometria a GPU (`UploadFromCPU`) i crida `CarregaNormalMapCoet()` per carregar `textures/coet/NormalMap.png`.
3. **Flux de les sondes Voyager 1 i 2 (`escenari.h/.cpp`):**
   - Instanciades com a `ModelReal` en entrar al Mode a Escala Real; carreguen síncronament `textures/sondes/voyager/voyager.obj` (aprofitant `voyager.mbin` v2) amb `COBJModel::LoadModel()` i es renderitzen amb `draw_TriVAO_OBJ()`.

### 8.3 `glut_geometry` i extensions pròpies del projecte

`glut_geometry.cpp` manté l'array global `CVAO VAOList[50]` amb VBOs per blocs contigus de `GL_DOUBLE` (excepte el Skybox en `GL_FLOAT`). Les 3 extensions específiques del Sistema Solar són:
- **`loadgluSphere_EBO(1.0, 40, 40)`**: calcula tangents ortogonalitzades per Gram-Schmidt i les puja a `layout(location = 4)` via `load_TRIANGLES_EBOver2()`.
- **`loadgluPartialDisk_EBO` / `loadgluDisk_EBO`**: genera UVs polars (`u` radial `0..1`, `v` angular `0..1`) per a `2k_saturn_ring_alpha.png`.
- **`load_Hermitte_Curve_VAO/EBO(..., std::vector<CState3D>, pas)`**: construeix les corbes d'òrbita d'escala real a partir d'estats `CState3D` de `CelestialBodyData.h`, amb color uniforme `(0.7, 0.7, 0.7, 0.7)` i guàrdia `nptsCorba < 2`.

---

## 9. Interfície d'usuari (Dear ImGui), càmeres, controls i col·lisions

### 9.1 Components visuals de `InterficieUI`

- **Estil i fonts (`InicialitzarEstil`):** tema espacial fosc amb resplendor cian i 5 mides de tipografia (`Segoe UI` / fallback `Arial`) amb rang complet de glifs catalans.
- **Selector Inicial de Modes (`DibuixarSelectorInicialModes`):** modal responsive a pantalla completa amb 2 targetes (`Mode Didàctic` → `escenaris[0]`, `Mode a Escala Real` → `escenaris[1]`).
- **Barra de Menú Superior Dinàmica (`DibuixarBarraMenuSuperior`):**
  - *Mode Didàctic (`INTUITIU`)*: `Escenari`, `Temps & Data`, `Astres & Focus`, `Càmera`, `Visualització` (inclou `Anells de Saturn`), `Ajuda`.
  - *Mode Escala Real (`ESCALA_REAL`)*: `Escenari`, `Temps & Data`, `Origen & Càmeres`, `Visualització`, `Ajuda`.
  - *Submenú `Temps & Data` (`DibuixarMenuTempsIData`)*: inclou referències (`Data i Hora Actual`, `Any 2000`), **Dates Destacades — Missions Voyager** (6 fites entre 1977 i 1989: llançaments i sobrevols de Júpiter, Saturn, Urà i Neptú, **només visibles en Mode a Escala Real** amb enfocament automàtic a `CB_VOYAGER1`/`CB_VOYAGER2`) i **Fites Astronòmiques** (Apollo 11 1969, Gran Alineació 1982, Eclipsi Solar Total 2026, en ambdós modes). Si una data deixa una Voyager fora de cobertura (`VoyagerTeDadesEnData`), el focus retorna automàticament al Sol.
  - *Zona dreta*: badge del mode actiu, botó compacte Pausa/Play, botó `"Canviar"` i indicador de FPS.
- **Panell de Control de Temps i Velocitat (`DibuixarPanellDataHoraTimelapse`):** visor digital, pop-ups de rellotge i calendari gregorià, botons `<<`, `|| / >`, `>>`, slider logarítmic per trams (`1 h/s` fins a `50 dies/s`) i 3 presets ràpids.
- **Fitxa Astronòmica HUD (`DibuixarFitxaAstronomicaHUD`):** cantonada superior dreta; dades de `kCatalegCossos` (16 cossos, incloent Voyager 1/2 i Milano) amb fallback a `Object::m_nom` i `m_categoria`.
- **Etiquetes 2D (`DibuixarEtiquetaPlaneta`):** projecta els noms sobre el viewport; oculta satèl·lits naturals no enfocats a `< 24 px` del pare i sondes Voyager sense dades SPICE en la data actual.

### 9.2 Modes de càmera, límits adaptatius i col·lisions

| `ModeCamera` | Càmera motor | Comportament |
|---|---|---|
| `ORBITAL_CENTRADOR` | `CAM_ESFERICA` | Òrbita lliure (`alfa`, `beta`) centrada en `cosEnfocatId`. `CalcularLimitsCameraPerCos` adapta `minR`/`maxR`/`pasZoom` de forma diferenciada per a `ESCALA_REAL` (`minR >= 1e-9`) i `INTUITIU` (`minR >= 2 * p_near`). |
| `FIXA_INCLINADA_25` | `CAM_ESFERICA` | Centrada en `cosEnfocatId` amb inclinació vertical blocada a `OPV.alfa = 25°`. |
| `GLOBAL_SISTEMA` | `CAM_ESFERICA` | Vista zenital centrada a `CB_SUN` (`R = 550`, `alfa = 65°`, `beta = 0°`). |
| `COET_PRIMERA_PERSONA` | `CAM_NAVEGA` | Mode `"Pilota coet"`: assegura càrrega de la Milano, la situa prop de la Terra (`posTerra + (3 * radiTerra, 0, 0)`, desant `posMilanoInicial`) i activa càmera de persecució 3D (`-8.0 * direccio`). |

- **Detecció de col·lisions de la Milano (`colisions.h/.cpp` + `main.cpp:1526`):** cada vegada que l'usuari mou la nau a `Teclat_Navega()`, `ComprovarColisioMilano()` transforma l'AABB local de la nau (`g_milanoMinLocal..MaxLocal`) amb la mateixa matriu de model que `dibuixa_EscenaGL()` (`creaBoundingBox`) i comprova `colisioAABBEsfera()` contra totes les esferes de `obtenirEsferesEscenari(escenariActual)`. Si hi ha col·lisió, la nau es reposiciona a `posMilanoInicial`.

### 9.3 Mapa complet de controls i dreceres

| Entrada | Context | Acció | Ubicació al codi |
|---|---|---|---|
| `Esc` | Global (si ImGui no captura teclat) | Tanca l'aplicació | `main.cpp:1372` |
| `Espai` | Simulació activa | Pausa / reprèn el temps | `main.cpp:1382` |
| `Backspace` | Simulació activa | Inverteix sentit del temps (`+1` ↔ `-1`) | `main.cpp:1386` |
| `R` | Simulació activa | Reenquadra la càmera a l'astre enfocat actual | `main.cpp:1390` |
| `Home` | Simulació activa | Torna a `GLOBAL_SISTEMA` centrat al Sol | `main.cpp:1394` |
| `Tab` | Simulació activa | Commuta en directe entre `INTUITIU` i `ESCALA_REAL` | `main.cpp:1404` |
| `←` / `→` | `CAM_ESFERICA` | Rota azimut (`OPV.beta ± 5°`) | `main.cpp:1422-1432` |
| `↑` / `↓` | `CAM_ESFERICA` | Apropa / allunya (`OPV.R`) dins límits del cos | `main.cpp:1434-1452` |
| Arrossegar botó esquerre | `CAM_ESFERICA` | Orbita `OPV.beta` i `OPV.alfa` (en `FIXA_INCLINADA_25`, `alfa` resta a `25°`) | `main.cpp:1651-1675` |
| Roda del ratolí | `CAM_ESFERICA` | Zoom adaptatiu (`OPV.R`) dins `[lim.minR, lim.maxR]` | `main.cpp:1907-1939` |
| Arrossegar botó dret | `CAM_ESFERICA` | Zoom vertical brut dins `[p_near, p_far]` | `main.cpp:1785-1803` |
| `W`/`S` o `↑`/`↓` | `CAM_NAVEGA` (Coet) | Avança / retrocedeix `posMilano` en 3D (`angleMilano` + `inclinacioMilano`) + comprovació de col·lisió | `main.cpp:1489-1523` |
| `A`/`D` o `←`/`→` | `CAM_NAVEGA` (Coet) | Gira la nau (`angleMilano ± 5°`) | `main.cpp:1502-1510` |
| `Q` / `E` | `CAM_NAVEGA` (Coet) | Puja / baixa verticalment (`posMilano.z ± 2.0`) | `main.cpp:1512-1518` |
| Arrossegar botó esquerre | `CAM_NAVEGA` (Coet) | Ajusta `angleMilano` (`+= girn.cx * 0.2`) i `inclinacioMilano` (`[-60°, +60°]`) | `main.cpp:1678-1698` |

---

## 10. Guia ràpida: «On tocar si vull fer...?»

| Objectiu | Fitxers i punts concrets a modificar |
|---|---|
| **Afegir un nou planeta, planeta nan, satèl·lit o sonda** | 1) Comprovar/afegir ID a `CelestialBodyId` (`CelestialBodyData.h:5-43`) i entrada a `cbList` (`CelestialBodyData.cpp:16-39`) + kernel `.bsp` a `kernels[]` (`L41-54`) si cal per a escala real.<br>2) Instanciar `EsferaInt`/`EsferaReal`/`ModelReal`, enllaçar-lo al pare i registrar-lo a `m_objectList` dins `Escenari::creaEscenari()` (`escenari.cpp:525-654`).<br>3) Afegir la ruta de textura a `kTexturesPrecarrega2D[]` (`GestorRecursos.cpp:19-38`).<br>4) Revisar/afegir dades educatives a `kCatalegCossos` (`InterficieUI.cpp:50-67`). |
| **Afegir una data destacada al menú `Temps & Data`** | Afegir una entrada a `kDatesVoyager[]` (`InterficieUI.cpp:871-878`, només escala real) o `kDatesAstronomiques[]` (`L880-884`, ambdós modes). |
| **Modificar la detecció de col·lisions de la nau Milano** | Geometria AABB/Esfera: `colisions.h/.cpp`. Comprovació i resposta d'impacte: `ComprovarColisioMilano()` (`main.cpp:1526-1562`) i `Teclat_Navega()` (`L1520-1523`). |
| **Afegir una nova textura o mapa (p. ex. núvols o llums nocturnes)** | 1) Afegir ruta a `kTexturesPrecarrega2D[]` (`GestorRecursos.cpp:19-38`).<br>2) Emmagatzemar el nou `GLuint` a `Object` (`escenari.h:113-114`).<br>3) Afegir la ubicació de l'`uniform` a `CacheUniformsShader` (`GestorRecursos.h:36` i `.cpp:231`).<br>4) Enllaçar a `GL_TEXTURE2` dins `EsferaInt`/`EsferaReal::drawObject` i afegir `uniform sampler2D` a `shaders/normal_mapping.frag`. |
| **Afegir un control o menú a la UI** | 1) Afegir el camp d'estat a `OpcionsVisualitzacio` o `EstatSimulacio` (`InterficieUI.h:177-243`).<br>2) Afegir el widget a `DibuixarBarraMenuSuperior` (`InterficieUI.cpp:972-1301`).<br>3) Sincronitzar el camp amb OpenGL dins `SincronitzarEstatSimuladorAmbOpenGL()` (`main.cpp:611-952`). |
| **Afegir una drecera de teclat** | Afegir la branca a `OnKeyDown()` (`main.cpp:1365-1462`) i indicar la drecera al `MenuItem` corresponent d'`InterficieUI.cpp`. |
| **Modificar la càmera, projecció o límits de zoom** | Límits per cos: `CalcularLimitsCameraPerCos()` (`main.cpp:551-597`). Pla *near* dinàmic: `Projeccio_Perspectiva()` (`visualitzacio.cpp:318-350`). Càmera orbital/coet: `OnPaint()` (`main.cpp:986-1058`), `OnMouseMove()` (`L1637-1888`) i `OnMouseWheel()` (`L1895-1967`). |
| **Canviar la il·luminació, emissió o relleu (normal mapping)** | Llum solar: `SincronitzarEstatSimuladorAmbOpenGL()` (`main.cpp:636-656`). Força del relleu (`bumpStrength`) i emissió (`emissionScale`): `shaders/normal_mapping.frag:53-54` i `escena.cpp:306-313` (Milano). Il·luminació bilateral d'anells: `shaders/phong_shdrML.frag:143`. |
| **Afegir un model 3D `.obj` (amb o sense normal map)** | Instanciar `COBJModel` (`objLoader.h`), usar `LoadToCPU()` + `UploadFromCPU()` (o `LoadModel()`), opcionalment `LoadNormalMap()` i dibuixar amb `draw_TriVAO_OBJ()` o `draw_TriVAO_OBJ_NormalMap()`. |

---

## 11. Estat actual d'implementació i notes tècniques conegudes

### 11.1 Elements declarats o presents al repositori pendents d'integració

- **Planetes nans i cometes (`CB_PLUTO`, `CB_CERES`, `CB_CHARON`):** continuen definits a `CelestialBodyId`, `cbList` i `kCatalegCossos`, però encara no s'instancien a `Escenari::creaEscenari()`. Els kernels `plu060.bsp`, `1000036.bsp` i `codes_300ast_20100725.bsp` es van retirar del repositori i comentar a `CelestialBodyData.cpp:46-48` en favor d'`outer_planets_lite_1800_2200.bsp`.
- **Flags de `OpcionsVisualitzacio` encara no consumits:** `mostrarMarcadorsPetits`, `mostrarCinturoAsteroides`, `mostrarPuntsLagrange` (no exposats a menús) i `anellsSaturnParticules` (exposat al menú `INTUITIU`, però `AnellInt` sempre dibuixa el disc llis).
- **Actius presents a disc no carregats en runtime:** `textures/planet/NormalTextures/NormalMapUranus.png` (Urà continua assignat a `normalDefecte` a `escenari.cpp:647`), `textures/planet/Uranus/uranus.jpg`, textures de núvols/nit/especular de Terra i Venus (`textures/planet/Earth/2k_earth_{clouds,daymap,nightmap}.jpg`, `2k_earth_specular_map.tif`, `Venus/2k_venus_atmosphere.jpg`), model de roca (`Assets/rock/rock.obj/.mtl/.png`), `textures/skybox/*.jpg`, i el catàleg documental `docs/planetes/planetes.json`.
- **Picking 3D i instancing:** no implementats. `shaders/gouraud_shdrML_inst.vert:45` conté un marcador `????` i no compila GLSL.

### 11.2 Detalls i anomalies tècniques detectades a tenir presents

1. **Discrepància de signatura a `visualitzacio.h:15` vs `visualitzacio.cpp:25`:** `Iluminacio` es declara amb 9 paràmetres al `.h` (falta `GLint sh_programID`) però es defineix i crida internament amb 10 al `.cpp`.
2. **Discrepància de signatura a `glut_geometry.h:2746` vs `glut_geometry.cpp:7354`:** `draw_Hermitte_Curve` es declara al `.h` amb `CState3D ctr_points[MAX_PATCH_CORBA]` però es defineix al `.cpp` amb `std::vector<CState3D> ctr_points` (no afecta el simulador perquè `EsferaReal` crida `load_Hermitte_Curve_EBO`).
3. **Discrepància de signatura a `quatern.h:34` vs `quatern.cpp:267`:** `MatrixToQuat` es declara amb `double pMatrix` al `.h` i `double *pMatrix` al `.cpp`.
4. **Regeneració d'òrbites per frame a `EsferaReal::update` (`escenari.cpp:406-430`):** cada actualització recalcula `getOrbitStates(..., 20)` i reconstrueix el VAO `m_orbitVAO` a la GPU sense memòria cau d'època (funcional, però optimitzable si calgués més rendiment).
5. **Alliberament global de kernels a `Escenari::alliberaEscenari()` (`escenari.h:343`):** crida `unloadCspiceKernels()` (`kclear_c()`); actualment és segur perquè `escenaris[0]` i `escenaris[1]` es destrueixen junts al tancament, però caldria moure-ho si mai s'alliberés un sol `Escenari` en execució.
6. **`obtenirRadiReferenciaSistema()` (`escenari.h:325`):** retorna sempre `210.0` (radi didàctic de Neptú) en ambdós modes.
7. **Destrucció tardana de shaders a `main.cpp:2354-2357`:** `shaderLighting.DeleteProgram()` i `shaderSkyBox.DeleteProgram()` es criden després de `glfwTerminate()`, quan el context OpenGL ja s'ha destruït (i `shader_SkyBoxPanorama`, `shaderLightingNormalMap` i `panoramaTexture` no s'alliberen explícitament).
8. **`glfwWindowHint` després de `glfwCreateWindow` (`main.cpp:2177-2185`):** `GLFW_SAMPLES` ja es crida abans de crear la finestra (`L2141`), però les pistes de versió/perfil/debug continuen cridant-se després.
9. **Codi heretat d'EntornVGI amb petits bugs coneguts:**
   - `main.cpp:1238`: `OnCameraNavega()` escriu `tr_cpvF.x = 0.0` dues vegades en lloc de `tr_cpvF.z`.
   - `glut_geometry.cpp:9303, 9557`: `draw_LINES_EBO` i `draw_TRIANGLES_EBO` fan `glBindVertexArray(eboId)` en lloc de `vaoId` (usar sempre `draw_TriEBO_Object` / `draw_LinEBO_Object`).
   - `glut_geometry.cpp:188`: `netejaVAOList()` comença a `i = 1`, ometent `CUBE_SKYBOX (0)` (compensat a `GestorRecursos::AlliberarTot()`).
   - `visualitzacio.cpp:505, 512-513`: `instancia()` usa `eulerAngleX` per a `tgF.VRota.z` i duplica la translació final (no afecta mentre `transf == false`).
   - `shader.cpp:314`: `loadFileShadersG` assigna el geometry shader a `vs` en lloc de `gs` (no s'utilitza).
   - `objLoader.h:70` i `objLoader.cpp:74`: comentaris menors desactualitzats (`32 bytes/vertex` quan són 44 bytes amb tangents, i `// 1` quan la versió `.mbin` és `2`).
