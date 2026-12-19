# AwesomeLevels

**Luciérnagas**, un juego pequeño hecho con el editor de niveles de Awesome Engine: en cada nivel hay que recoger todas las luciérnagas para encender el farol y pasar al siguiente. Es la muestra del editor de niveles: sus tres niveles (Prado, Bosque y Estanque), sus prefabs y sus comportamientos se abren, se juegan y se retocan en el editor. Se generó con `ae-project` (perfil `level-2d@1`) y usa el motor como dependencia fijada: aquí no hay código del motor.

## Instalarla desde el editor

En el gestor de proyectos, pestaña **Muestras**: «Luciérnagas», **Descargar** y, cuando termine, **Abrir**. El editor de la raíz compila el juego y lo enseña en su vista; el espacio de trabajo **Niveles** tiene los tres niveles. La guía del editor de niveles del motor la recorre paso a paso.

## Compilar y ejecutar

Con el motor en disco (desarrollo local):

```powershell
cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DAE_ENGINE_DIR=<ruta del checkout del motor>
cmake --build Build
Push-Location Build; .\luciernagas.exe; Pop-Location
```

Con un commit fijo del motor, sin tenerlo en disco, en lugar de `AE_ENGINE_DIR`:

```powershell
cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DAE_ENGINE_GIT_REPOSITORY=https://github.com/Arukado01/AwesomeEngine.git -DAE_ENGINE_GIT_TAG=<tag o commit>
```

Esta versión se verificó con el motor en el commit `41042ab4aa5d81c6b45c06343ee4b492d009f81c`. Nunca se usa una rama que se mueve, como `main`: el build lo rechaza.

El ejecutable corre desde `Build/`: allí el build copia la base de `Content/` del motor y encima el `Content/` de este proyecto.

## Cómo está hecho

| Ruta | Contenido |
|---|---|
| `Content/Scenes/Luciernagas/*.json` | Los tres niveles: capas, objetos, cámara, marcadores, disparadores y los parámetros de cada comportamiento |
| `Content/Scenes/Luciernagas/Prefabs/*.json` | Los prefabs: el jugador, la luciérnaga, el árbol con su copa, el arbusto, el agua, las espinas, la piedra, el farol, la flor y el sendero |
| `Content/Textures/Luciernagas/` | Las texturas, dibujadas por `Tools/Art/DrawArt.cpp` |
| `Games/Include`, `Games/Source` | El juego: sus cuatro comportamientos y sus reglas |
| `Games/Projects/Luciernagas.json` | El descriptor: menú y capacidades |
| `Tests/` | Pruebas del proyecto: `ctest --test-dir Build` |

- **Comportamientos** (`Games/Source/Luciernagas.cpp`), cada uno registrado por su nombre con sus parámetros, que el inspector enseña como campos:
  - `Caminante` mueve al jugador con las acciones; las cajas sólidas lo paran y no sale de la cámara.
  - `Luciernaga` se mece alrededor de su sitio (`radio` y `vueltas`) y desaparece cuando el jugador la toca; su brillo es la animación de su imagen.
  - `Espinas` devuelve al jugador al marcador `inicio`.
  - `Farol` se enciende cuando no quedan luciérnagas y lleva al nivel de su parámetro `siguiente`; en el último nivel está vacío y el juego termina.
- **Reglas** (`Luciernagas::Game`): al empezar cada nivel crea el prefab `Jugador` en el marcador `inicio`, así que el jugador es el mismo en todos los niveles, y cuenta las luciérnagas para el marcador de la esquina.
- **Capas**: `fondo`, `suelo`, `mundo` y `frente`. Las copas de los árboles son hijas de su tronco y van en `frente`: el jugador pasa por debajo.
- **Arte**: `luciernagas_art` vuelve a dibujar las texturas con reglas fijas; `luciernagas_art --check`, que es la prueba `luciernagas.art`, comprueba que las de `Content/` son las que salen de ellas.
- **Pruebas**: `luciernagas.levels` lee cada nivel y cada prefab como lo hará el juego, comprueba que se releen con los mismos bytes, sigue la cadena de faroles desde el primer nivel y busca un camino desde el inicio hasta cada luciérnaga y el farol, sin tocar paredes ni espinas.

## Controles

Flechas, WASD o el stick izquierdo para moverse. Esc pausa, R vuelve a empezar desde el primer nivel, M vuelve al menú, F12 guarda una captura y Alt+Enter alterna pantalla completa.

## Licencia

El código y los recursos del proyecto se distribuyen bajo [MIT](LICENSE.md), copyright © 2026 Carlos Cortina.
