# Bitácora

Lo importante de cada día: qué pasó, por qué y qué se hizo. Lo más nuevo, arriba.
El resumen y las instrucciones están en el [README](README.md).

## 31 de diciembre de 2026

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
- Dos cierres fueron del emulador (Vulkan, `ErrorDeviceLost`), no del juego.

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
