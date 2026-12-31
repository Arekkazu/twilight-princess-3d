# Bitácora

Lo importante de cada día: qué pasó, por qué y qué se hizo. Lo más nuevo, arriba.
El resumen y las instrucciones están en el [README](README.md).

## 31 de diciembre de 2026

### Menos trabajo en los sitios lentos (código `5871130f4f0a4246`)
**En la consola, a simple vista:** carga un poco más rápido y va algo mejor, de 7 a 12 fps y casi
siempre cerca de 10, sin sensación de cámara lenta. Falta leer los registros de esa partida para
compararla con las cifras del emulador de abajo.

**La tercera prueba en la consola confirmó la causa.** Con el reparto de antes (`d` y `1 30`), HOME
funciona y la tarjeta vuelve a leer en 5 ms (con el 80 %, 150). La velocidad quedó igual: el hilo que
dibujaba en el núcleo 1 no ganaba nada. Ese reparto es ahora el de fábrica.

Medido en el emulador con ese reparto, que en la tercera prueba dio casi las cifras de la consola
en título, menú y bosque:

| fps | Antes | Ahora |
| --- | --- | --- |
| Aldea de Ordon | 7,9 | 11,7–12,5 |
| Rancho | 9,7 | 15 |
| Bosque de Ordon | 22,9 | 24,4 |
| Bosque, donde empieza la partida | 20,2 | 21,5 |
| Título / menú de partidas | 16 / 13 | igual |

Qué se cambió:
- **Se dibuja menos lejos:** objetos grandes hasta 3000 (antes 6000), personajes y animales hasta
  1800 (3500), hierba a la mitad, sombras lejanas como una mancha. El terreno no se recorta. Es lo
  que más da. En las capturas comparadas (rancho y bosque) casi no se nota. El README dice cómo
  volver a las distancias de antes.
- **Los esqueletos que nadie mira se calculan a medias** (`culljoints`, que ya existía apagado).
  No cambia la imagen. Se añadió la vaca: en el rancho hay 20 y gastaban el 21 % del tiempo.
  Comprobado en el juego: 1891 cálculos de vaca comparados, 0 diferencias.
- **Descansan los animales pequeños y las calabazas** que no se ven y están a más de 2000: gallinas,
  ranas, pájaros y peces. Al volver a verlos siguen donde estaban. No es exacto.

**Se probó y no sirvió:** compilar el dibujado con `-O3` y los personajes con `-O2`. Los mismos fps y
350 KB más. Apagar las sombras da menos de 1 fps, así que siguen encendidas.

**Sin comprobar:** `test_kept_panes` entera y parte de `test_repeated_work` no arrancan en esta PC (fallo
al enlazar: `unexpected PLT reloc`). La parte de los esqueletos sí pasa, y las demás pruebas también.

### Segunda prueba en la Old 3DS real: mejora poco, carga peor y se cuelga con HOME
Con el CIA de las mejoras de velocidad (código `1f779490ab451979`). Velocidad según los
registros de la consola, sin contar las paradas de más de 300 ms:

| fps | Antes | Ahora | Lo que prometía el emulador |
| --- | --- | --- | --- |
| Título | 12,6 | 15,0 | 28 |
| Menú de partidas | 10,6 | 13,1 | 23 |
| Bosque de Ordon | 14,9 | 20,7 | 30 |
| Manantial | 9,8 | 15,6 | 25 |
| Aldea de Ordon | 6,5 | 8,4 | 17 |

- **Las lecturas de la tarjeta van unas 15 a 25 veces más lentas** que en la primera prueba, con
  la misma tarjeta: una de 4 a 8 KB pasó de 5,5 a 150 ms. Parado en cuadros de más de 300 ms: 61 s de
  284 (antes 19 de 542). La tarjeta está bien: en la PC da 1 ms y 17 MB/s.
- **Causa más probable:** pedir el 80 % del núcleo 1. Ahí viven los servicios del sistema, también
  el que lee la tarjeta. `audio_ndsp.cpp` ya avisaba: con el 50 u 80 % cada petición a la GPU
  tarda 1 ms, y con el 30 %, 0,05.
- **Por qué falló la previsión:** el emulador se ajustó con el núcleo del juego, pero no se
  comprobó que imitara el reparto del núcleo 1 ni la tarjeta. Sus cifras no valen para eso.
- **Aldea:** hay modelos que no caben en la memoria gráfica (`no room 7`, `not bound 1419`). Su dibujo
  obliga a parar la cola en cada imagen, y el juego dibuja el resto: unos 18 ms en la mitad de
  ellas. Además, al ir lento, el juego hace hasta 4 pasos de lógica por imagen.
- **HOME congela la consola.** El registro acaba sin decir nada. Sin causa probada; en la primera
  prueba no consta que se pulsara HOME.
- **Prueba en marcha, sin compilar:** se dejaron en la tarjeta `draw-queue.txt` con `d` y
  `audio-core.txt` con `1 30`, el reparto de antes. En el emulador dan título 15, menú 14,5 y
  bosque 20 fps, casi lo mismo que da hoy la consola. Si la tarjeta vuelve a leer rápido y HOME no congela,
  el 80 % era la causa.

### Primera prueba en una Old 3DS real: funciona, pero lento
- El CIA de 80 MB arranca, pasa el menú y se juega. La velocidad, según los registros que
  dejó la consola: título y menú de partidas 11 fps, bosque de Ordon 14, manantial 10, aldea
  menos de 7.
- **Por qué:** todo lo hacía un solo núcleo. En New 3DS un segundo núcleo prepara los dibujos;
  aquí ese trabajo (unos 30 ms por imagen) lo hacía el mismo que mueve el juego.
- **Cómo se midió después:** el emulador con el procesador al 28 % da los mismos tiempos que
  la consola (menú 87 ms por imagen, y en la consola 89). Los números de abajo son de ahí:
  **falta confirmarlos en la consola.**

| ms por imagen (menos es mejor) | Antes | Ahora |
| --- | --- | --- |
| Título | 74–79 (13 fps) | 36 (28 fps) |
| Menú de partidas | 88 (11 fps) | 43 (23 fps) |
| Bosque de Ordon | 76 (13 fps) | 33 (30 fps, el máximo) |

Qué se cambió, de más a menos efecto:
- **Los dibujos se preparan en el núcleo 1**, que es del sistema y se comparte: se le pide el
  80 %, lo máximo que da. Si la consola no lo concede, el juego sigue como antes.
- **30 FPS y sombras simples de fábrica.** Se cambian en las opciones. Se guardan en un archivo
  nuevo, `options-old3ds.cfg`, para que no manden las de la versión anterior.
- **El menú recuerda más dibujos** (320 en vez de 64) y no los calcula otra vez en cada imagen.
- **El título y el menú ya no paran a media imagen** para cambiar una sola bandera del logo.
- **El compilador sabe qué código se usa más** (PGO), con un recorrido automático por 16 sitios.
  Menú de 50 a 43 ms.
- La pantalla táctil también se dibuja en el núcleo 1: en el otro podía quedarse en negro más
  de un minuto.

Recorrido por 16 sitios con la versión final: todos cargaron. Los que siguen lentos son la
pradera de Hyrule, sala 3 (9 fps), las minas Goron, sala 3 (12), Kakariko (15) y la aldea de
Ordon (17). Ahí lo que pesa es la lógica del juego, no los dibujos.

**Se probó y no sirvió:** despertar menos veces al hilo que dibuja. Daba lo mismo y se quitó.

### Paso a la v1.2
- La prueba se movió de la v1.1 a la v1.2 del port. Solo hubo un conflicto, en `main.cpp`.
- La v1.2 avisa si falta memoria al arrancar. En esta versión el aviso muestra cuánta hay,
  en lugar de pedir una New 3DS.
- La v1.2 usa ZL para los atajos de objetos. La Old 3DS no tiene ZL: lo hace SELECT.

### Mapas que no aparecían
- **Qué pasaba:** en Ordon solo se veían Link y los objetos pequeños, sin suelo ni árboles.
- **Por qué:** no faltaba memoria, estaba troceada. El suelo del manantial pide 3.3 MB seguidos
  y había 8.3 MB libres en pedazos. En otra zona, 5.4 MB con 6.8 MB libres.
- **Qué se hizo:** los bloques grandes van a un extremo de la memoria y los pequeños al otro.
  Se grabó cada reserva durante un recorrido automático para comparar repartos: con el límite
  en 512 KB, un mapa de 5.4 MB cabía el 29 % de las veces que había memoria; con 1 MB, el 64 %.
- **Resultado:** jugando el mismo camino, los mapas cargaron. No es una garantía para
  todo el juego.

### CitroGX
- Se revisó [CitroGX](https://github.com/EstebanPdN/CitroGX), el motor gráfico que su autor
  separó de sus ports. **No se usa:** sus mejoras son para la GPU, que es igual en las dos
  consolas, y las principales ya están en este código. Sirve como manual.

### Sonido
- Se midió la salida del emulador: la música del título suena. Los efectos y el resto de la
  música faltan porque se quitaron a propósito, por memoria.

### Emulador
- Cuatro cierres fueron del emulador (Vulkan, `ErrorDeviceLost`), no del juego: el mismo fallo
  del controlador gráfico sale con versiones distintas y no se repite en el mismo sitio.

## 30 de diciembre de 2026

### Primera versión de prueba
- `shell.nix` para compilar sin instalar nada, y un CIA sin la restricción de New 3DS.
- **Error de identificador:** las dos primeras versiones usaron `0xD0530`, que es el de Wind
  Waker 3D, y al instalarlas lo reemplazaron. Desde entonces se usa `0xD5E31`. Wind Waker se
  recupera instalando otra vez su CIA; su partida está en la tarjeta y no se toca.

### El menú HOME fallaba al abrir el juego
- **Por qué:** en el modo de 96 MB al sistema le quedan 12 MB, y el menú HOME pide 13.
- **Qué se hizo:** modo de 80 MB, el mismo que usa Wind Waker 3D. A cambio, el juego tiene
  16 MB menos, y por eso se quitaron los sonidos.
