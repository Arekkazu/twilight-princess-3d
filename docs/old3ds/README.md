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
| Old 3DS real | **Sin probar** con el modo de 80 MB. La primera prueba (96 MB) hacía fallar el menú HOME |
| Velocidad en la consola | **No se sabe.** El emulador no la mide: usa la potencia del PC |
| Versión normal de New 3DS | Compila igual: todo lo de aquí está tras la opción `DUSK_OLD3DS`, apagada por defecto |

## Por qué cuesta tanto

| | New 3DS | Old 3DS |
| --- | --- | --- |
| Procesador | 804 MHz, 4 núcleos | 268 MHz, 2 núcleos (el segundo, solo en parte) |
| Memoria para el juego | 124 MB | 80 MB |
| GPU | La misma | La misma |

El problema es la memoria y el procesador, no la GPU.

## Qué se cambió

| Cambio | Dónde |
| --- | --- |
| Ya no exige una New 3DS | `Source/platforms/3ds/main.cpp` |
| Reparto de memoria para 80 MB | `runtime/memory_budget.hpp`, `runtime/native_heap_partition.hpp` |
| Memoria gráfica en dos extremos: mapas a un lado, lo pequeño al otro | `runtime/two_ended_pool.hpp`, `runtime/linear_heap_ctru.cpp` |
| Los hilos que piden un núcleo que no existe se rechazan | `runtime/thread_backend_ctru.cpp` |
| El sonido va en el núcleo 1, al 30 % | `runtime/audio_ndsp.cpp` |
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

1. Probar el CIA de 80 MB en una Old 3DS real y leer `3ds/zeldatp/log.txt`.
2. Jugar más zonas con la v1.2. En la última partida con la v1.1 la memoria gráfica quedó casi
   llena y faltaron unos pocos objetos pequeños durante un momento.
3. Medir la velocidad en la consola y decidir qué más recortar.
4. Ver si cabe alguna parte de los sonidos.

## Reglas de este fork

- **Nunca subir nada ni abrir un *pull request* al repositorio original** (`EstebanPdN/twilight-princess-3d`).
- Nunca subir discos, `data.twilight`, partidas ni CIA.
- Apuntar en la [bitácora](BITACORA.md) cada cambio importante.
