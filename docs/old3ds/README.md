# Twilight Princess 3D en una Old 3DS

Notas de este fork, en español. El port original es solo para New 3DS; aquí se prueba qué
hace falta para que corra en una **Old 3DS**. Lo que pasó, en orden, está en la
[bitácora](BITACORA.md).

## Estado (31 de diciembre de 2026)

| Qué | Cómo está |
| --- | --- |
| Base | Port v1.2 (rama `release/v1.2` del original) |
| Emulador, con la v1.1 | Se jugó el principio, en Ordon y el manantial. Los mapas cargan |
| Emulador, con la v1.2 | Arranca, llega al menú de partidas y lee la partida. **Falta jugarla** |
| Old 3DS real | Arranca, pasa el menú y se juega. A simple vista, de 7 a 12 fps, casi siempre cerca de 10, sin cámara lenta, y carga un poco más rápido. HOME funciona con el núcleo 1 al 30 % |
| Última versión, en el emulador | Aldea de 8 a 12 fps y rancho de 10 a 15; el bosque y el menú, casi igual. **Falta comprobarlo con los registros de la consola** |
| Versión normal de New 3DS | Compila igual: todo lo de aquí está tras la opción `DUSK_OLD3DS`, apagada por defecto |

## Por qué cuesta tanto

| | New 3DS | Old 3DS |
| --- | --- | --- |
| Procesador | 804 MHz, 4 núcleos | 268 MHz, 2 núcleos (el segundo, solo en parte) |
| Memoria para el juego | 124 MB | 80 MB |
| GPU | La misma | La misma |

El problema es la memoria y el procesador, no la GPU.

## Si va lento o algo falla

Archivos de texto en `3ds/zeldatp/` de la tarjeta, para probar sin compilar:

| Archivo | Contenido | Efecto |
| --- | --- | --- |
| `lod.txt` | `far=6000 bg=6 actor=8 parts=0 shadow=1400 grass=600,1400,2800 shadowpx=16 actorfar=3500` | Dibuja tan lejos como en New 3DS, y va más lento. Se pueden poner solo algunos |
| `logic.txt` | `culljoints=0` | Calcula enteros todos los esqueletos. Para probar si un personaje se ve mal |
| `draw-queue.txt` | `w` | Los dibujos van al núcleo 1. Sin archivo, al del juego: en la consola da lo mismo |
| `audio-core.txt` | `1 50` | Pide el 50 % del núcleo 1 en vez del 30 %. **Con el 80 % HOME congela la consola** |

Después de jugar, lo que hace falta para medir es `log.txt`, `perf-summary.csv` y el
`frame-seconds-*.csv` más nuevo. En `log.txt`, la línea `Native build: code`
dice qué versión es.

Para medir sin la consola: Azahar con `cpu_clock_percentage` al 28 da casi sus tiempos en el núcleo
del juego. No imita el núcleo 1 compartido ni la velocidad de la tarjeta.

## Qué se cambió

| Cambio | Dónde |
| --- | --- |
| Ya no exige una New 3DS | `Source/platforms/3ds/main.cpp` |
| Reparto de memoria para 80 MB | `runtime/memory_budget.hpp`, `runtime/native_heap_partition.hpp` |
| Memoria gráfica en dos extremos: mapas a un lado, lo pequeño al otro | `runtime/two_ended_pool.hpp`, `runtime/linear_heap_ctru.cpp` |
| Los hilos que piden un núcleo que no existe se rechazan | `runtime/thread_backend_ctru.cpp` |
| El sonido va en el núcleo 1, al 30 %; los dibujos, en el del juego | `runtime/audio_ndsp.cpp`, `runtime/native_queue_ctru.cpp`, `runtime/memory_budget.hpp` |
| Se dibuja menos lejos | `Source/include/d/d_native_lod.h` |
| Esqueletos a medias si nadie los mira, también las vacas | `Source/include/d/d_native_logic.h`, `d/actor/d_a_cow.cpp` |
| Descansan los animales pequeños lejanos que no se ven | `f_op/f_op_actor.cpp`, `d/actor/d_a_mg_fish.cpp` |
| 30 FPS y sombras simples de fábrica, en `options-old3ds.cfg` | `runtime/player_options.hpp` |
| El menú recuerda 320 dibujos en vez de 64 | `J2DGraph/J2DNative.cpp` |
| El logo del título no para la cola de dibujos | `m_Do/m_Do_graphic.cpp` |
| Compilado según el código que más se usa | `Tools/3ds/old3ds_profile.tar.gz` |
| SELECT hace de ZL | `runtime/pad_native.cpp` |

`runtime/` es `Source/platforms/3ds/runtime/`.

**Lo que se quitó:** los efectos de sonido y buena parte de la música (sus bancos ocupan
unos 10 MB), el 3D estereoscópico y la carga anticipada de modelos. La música que se lee
directamente del disco, como la del título, sí suena.

## Compilar el CIA

Hace falta Nix; no instala nada en el sistema.

```sh
nix-shell --run Tools/3ds/build_old3ds_cia.sh
```

Sale en `Build/old3ds/twilight-old3ds-test.cia`. La primera vez tarda unos 8 minutos.
El CIA no lleva datos del juego.

El perfil `Tools/3ds/old3ds_profile.tar.gz` solo tiene cuántas veces se ejecutó cada parte del
código. Con `PGO= nix-shell --run Tools/3ds/build_old3ds_cia.sh` se compila sin él y se pasan
las comprobaciones de memoria compartida entre hilos: hazlo al tocar los hilos. Si el código
cambia mucho, el perfil deja de servir poco a poco, sin romper nada. Para rehacerlo, en una
copia del repositorio:

1. `git apply Tools/3ds/old3ds_profile.patch` y compila. Ese CIA solo vale para el emulador.
2. Carga una partida y espera unos 7 minutos: salta por 16 sitios y escribe `pgo.gcfn`.
3. `arm-none-eabi-gcov-tool merge-stream pgo.gcfn` deja los `.gcda` en `Build/old3ds`. Mételos
   en el `.tar.gz` con la ruta de la copia cambiada por `@ROOT@`.

## Instalar

1. Pon `data.twilight`, hecho con tu propio disco, en `3ds/zeldatp/` de la tarjeta SD.
2. Instala el CIA con FBI. Una versión nueva se instala encima: no hay que borrar nada.

**Identificador del título: `0xD5E31`.** No usar `0xD0510` (el port oficial) ni `0xD0530`
(Wind Waker 3D): instalar con uno de esos números reemplaza ese juego.

## Controles propios de esta versión

| Botón | Acción |
| --- | --- |
| SELECT | Z: Midna. También con el recuadro **Z** de la pantalla táctil |
| SELECT + X / SELECT + Y | Objetos I y II |
| START | Menú, donde se guarda la partida |

## Partidas

La partida es un archivo normal, igual en la consola y en el emulador:
`3ds/zeldatp/EUR/Card A/01-GZ2P-gczelda2.gci` (con disco europeo). Para pasarla, cierra el
juego y copia la carpeta `EUR`. Reemplaza la que haya en el destino: guarda antes una copia.

## Pendiente

1. Leer los registros de la consola con la última versión, sobre todo en la aldea y el rancho.
2. Jugar más zonas con la v1.2. En la última partida con la v1.1 la memoria gráfica quedó casi
   llena y faltaron unos pocos objetos pequeños durante un momento.
3. Los sitios que siguen lentos (pradera de Hyrule, minas Goron, Kakariko, aldea de Ordon).
4. Ver si cabe alguna parte de los sonidos.

## Reglas de este fork

- **Nunca subir nada ni abrir un *pull request* al repositorio original** (`EstebanPdN/twilight-princess-3d`).
- Nunca subir discos, `data.twilight`, partidas ni CIA.
- Apuntar en la [bitácora](BITACORA.md) cada cambio importante.
