# Cómo funciona

*(English: [HOW-IT-WORKS.md](HOW-IT-WORKS.md))*

## El camino, guion por guion

| Guion | Qué hace |
|---|---|
| `preparar.ps1` | Trae el código del juego en su commit, le pone `patches/01-xbox.patch`, y baja SDL2 y Mesa ya compiladas para la consola, clang, y con qué se leen los datos de la ROM |
| `compilar.ps1` | Compila el juego para la consola (`construir.py`): los mismos archivos que el Makefile de su autor, más los de `src/` |
| `datos.ps1` | Con la herramienta del propio juego, saca de tu ROM los mapas, los dibujos, la música y los textos |
| `empaquetar.ps1` | Junta el programa, las bibliotecas y esos datos, con el nombre de tu certificado y la versión en el manifiesto; dibuja las imágenes que falten (`imagenes.ps1`), y empaqueta y firma |

Lo que comparten está en `comun.ps1`: dónde va cada cosa, cómo se encuentran Visual Studio y Python, y cómo deja cada paso su registro.

## Las piezas

El juego es [`zelda3`](https://github.com/snesrev/zelda3), *A Link to the Past* escrito otra vez en C a partir del cartucho: las mismas
reglas, los mismos mapas, los mismos números al azar. Zelda 3 HD-2D le añade una parte que en cada imagen mira cómo está el juego —el mapa,
los personajes, los efectos— y lo dibuja en 3D, con OpenGL 3.3. El juego no se entera, y por eso la partida es la de siempre.

La Xbox no tiene OpenGL, solo Direct3D 12. **Mesa** pasa de uno a otro mientras se juega, y **SDL2** pone la ventana, el mando y el sonido.
Lo demás es lo que un programa de PC da por hecho y la consola no hace, y de eso se ocupa `src/main.cpp`:

| El juego espera | En la consola | Qué se hace |
|---|---|---|
| Que el `main()` sea suyo | Es del sistema | El suyo cambia de nombre, y se le llama desde el otro |
| Escribir al lado del programa | Esa carpeta es de solo lectura | Trabaja en `LocalState`. Lo que viaja en el paquete se copia ahí: los datos, si cambian; los ajustes, solo si faltan |
| Una ventana del tamaño que pide | La consola no hace caso, SDL se lo cree y el juego dibuja en una esquina | Se pide el tamaño de verdad de la pantalla |
| Enseñar imágenes desde la primera | Con Mesa, enseñar las primeras deja a OpenGL sin poder crear nada más | Las 32 primeras no se enseñan |
| Esperas de un milisegundo | `Sleep` va a saltos de hasta 15 | Un temporizador de precisión |
| Que se vea lo que escribe | No hay dónde | Va a archivos: [Lo que deja en la consola](#lo-que-deja-en-la-consola) |

`src/uwp.h` va delante de cada archivo del juego al compilarlo, y cambia esas llamadas por las nuestras. Así su código no se toca para eso.

El compilador es clang porque el código usa extensiones de GCC que Visual C++ no tiene, y la consola pide programas hechos a la manera de
Visual C++. clang entiende lo primero y hace lo segundo.

## Cuatro paquetes por vértice

Recién portado, el bosque iba a 21 imágenes por segundo en una Series S. En un PC no pasa nada parecido.

Cada vértice de un dibujo le manda unos datos al sombreador que pinta los puntos: dónde está, qué trozo de textura le toca, hacia dónde mira.
Van en paquetes de cuatro números. **La gráfica de la Xbox tiene un escalón: con cuatro paquetes va bien, y con cinco tarda unas seis veces
más.** El mismo dibujo, en una Series S: 0,8 ms con cuatro, 3,7 ms con cinco.

El juego mandaba seis. Ahora los datos van apretados en cuatro, y lo que no cabe —la profundidad, y el sitio donde se mira la sombra— se
vuelve a calcular en cada punto. Está en `hd2d/shaders.h`. **No es cosa de este juego: le pasa a cualquiera que mande más de cuatro.**

Lo otro que se aligera es la ventana que se abre alrededor de Link cuando algo lo tapa. Todo lo que hay delante se dibujaba tres veces más en
toda la pantalla, y fuera de esa ventana no quedaba nada de ello. Ahora se dibuja solo en su recuadro, que es la vigésima parte.

La imagen es la misma. Comparada en un PC, punto por punto, en 39 situaciones: sin **GLOW AND DEPTH** cambia como mucho 1 de cada
1.500, y con él, 1 de cada 80, en diferencias que no se ven.

## El bucle que cuelga la gráfica

Con **GLOW AND DEPTH** encendido, el juego se quedaba en una imagen fija y se cerraba, sin dar ningún error. La gráfica se había perdido:
`0x887A0006`, «no responde».

Para suavizar el borde de una sombra, un sombreador mira doce puntos. Empieza por los de fuera, y si todos dicen lo mismo no mira los demás;
para eso el bucle saltaba de unos a otros **cambiando su propio contador desde dentro**. En un PC funciona. En la Xbox no termina nunca.

Ahora el contador solo avanza, y otro número dice qué punto toca: los mismos puntos y en el mismo orden. La sombra de las hojas hacía igual, y
se cambió también. No sabemos si el fallo es de Mesa o del controlador de la consola.

## La pregunta que clang quitaba

Con la 1.0.0 y la 1.0.1, usar el arco dejaba a Link atrapado para siempre: seguía haciendo movimientos raros, y nada lo sacaba de ahí. Lo mismo
con el martillo, el Cetro de Fuego, el Cetro de Hielo y el Bastón de Somaria. Y en la aldea del Mundo Oscuro, tirar del tridente de la estatua no la
abría, y por ahí se entra en la guarida de los ladrones: **el juego no se podía terminar.** En un PC no pasa nada de esto.

El cartucho tiene en una tabla lo que dura cada uno de los tres pasos de la acción, y al acabar uno mira el siguiente antes de preguntar si lo hay:

```c
static const uint8 kBowDelays[] = { 3, 3, 8 };
// ...
player_handler_timer++;
link_delay_timer_spin_attack = kBowDelays[player_handler_timer];
if (player_handler_timer != 3)
  return;
```

Después del tercero viene uno que no está en la tabla. En una Super Nintendo es el byte siguiente del cartucho, y nadie lo usa. En C eso no está
permitido, y clang se lo toma al pie de la letra: si acaba de leer el puesto `player_handler_timer` de una tabla de tres, ese número es 0, 1 o 2;
nunca es 3, y no hace falta preguntar. Así que quita la pregunta, y con ella todo lo que viene después: disparar la flecha, y soltar a Link. GCC,
con el que se compila el juego de PC, no llega tan lejos.

Ahora hay dos cosas, y con una cualquiera basta: las tablas tienen ese puesto, y lo que salió del cartucho, `src/`, se compila con
`-fwrapv-pointer`, que no deja a clang razonar así.

Para buscar más casos están las 13 partidas grabadas que su autor guarda con el código: la historia entera, cinco horas. Jugadas en un PC sin
imagen, lo que compila GCC y lo que compila clang tienen que tener la misma memoria en todos los cuadros. Antes era así en 3 de las 13. Ahora, en
todas. **Esto le puede pasar a cualquier decompilación de un cartucho que se compile con clang.**

## El suelo fuera de sus listas

Al jugar esas partidas, la Series X cerró el juego. Había leído memoria que no era suya, algo que un PC deja pasar más veces. Así que se compiló para
el PC con cada lectura vigilada, y se dibujaron en 3D todas las zonas del mapa, todas las entradas, todas las salas y 650 momentos de esas partidas.
Salieron tres sitios, todos en el suelo en 3D de la versión 1.2.1:

| Dónde | Qué leía |
|---|---|
| Dos zonas del Mundo Oscuro, al norte del Palacio de Hielo: el puente de las estacas, y la que tiene al este | El palacio queda en el borde de lo que se dibuja, y el juego buscaba su imagen 1 MB más allá del final. **Se cerraba siempre**, también en un PC |
| Una pared en la tercera fila de un mapa | El tejado que tiene encima, antes del principio de la lista. Cerraba el juego de vez en cuando |
| Los setos del Palacio de la Oscuridad | Lo que hay debajo de la última fila. Aquí no lo ha cerrado |

Los dos primeros se corrigen como lo hacen las versiones siguientes de Zelda 3 HD-2D.

## Los sombreadores, hechos otra vez en cada arranque

En un PC, el controlador gráfico guarda los sombreadores que compila. **El de la Xbox no guarda nada**, y pedirle lo compilado para
guardarlo aparte lo tumba. El que dibuja el mundo tarda casi 4 segundos, con la imagen parada, y era así en cada arranque.

Lo que se guarda, entonces, no es el resultado sino de qué está hecho: el código que le da Mesa, su firma y sus ajustes. Son las
**recetas**, `LocalState\recetas.bin` (`src/recetas.cpp`). La primera vez que sale algo, la consola lo apunta. Desde el arranque
siguiente, cinco hilos de poca prioridad las compilan todas mientras se ve la portada, y el juego se las encuentra hechas. Ni él ni Mesa se
enteran: se cambian dos funciones de la tabla de Direct3D 12.

Medido en una Series S, con el paquete de esta guía recién instalado: la primera vez, al salir la portada, la imagen se quedó parada
4,2 segundos. La segunda, los 8 sombreadores que había apuntado se hicieron en 3,0 segundos mientras se veía, sin ninguna parada.

- Si el juego necesita una que está a medias, espera a que termine en vez de empezarla otra vez.
- Si se cierra mientras se están haciendo, en el arranque siguiente no se adelantan: así una mala no impediría abrirlo.
- Son 59 cuando ya se ha visto todo.

**Para no tener ni esa primera vez** en una segunda consola, o después de quitar el juego: con él cerrado, baja ese archivo con el portal, déjalo
como `package\recetas.bin`, y `empaquetar.ps1` lo mete en el paquete. Las de una Series S valen en una Series X, y al revés. ⚠ Lleva dentro
código compilado, y por eso Git no lo mira: es para ti.

## Volver a donde estabas

El modo desarrollador termina el juego un rato después de salir a la pantalla de inicio. Así que cada 10 segundos, y también al salir, el juego
guarda una copia de todo su estado en `saves\save99.sav`, con la función que ya tiene para eso. **Tus partidas no se tocan.** Se escribe
aparte y se cambia de golpe: si la consola corta a la mitad, queda la de antes.

Al abrirlo, la consola dice cómo acabó la vez anterior. Si lo cerró ella, el juego sigue donde estaba; si lo cerraste tú, empieza por la
portada. Ese aviso llega antes de que SDL llame al juego, y SDL no lo pasa: por eso `main.cpp` se pone delante de SDL para oírlo.

## Cómo va

Medido el 2026-12-30, a 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Imágenes por segundo | 60 | 60 |
| La que más tarda, sin cambiar de pantalla | 18 ms | 18 ms |
| Trabajo por imagen, de los 16,7 ms que hay | De 1,0 a 9,4 ms | De 1,8 a 5,0 ms |
| Al pasar a otra pantalla | 0,17 s | 0,16 s |
| Al entrar en una mazmorra | 0,05 s | 0,05 s |
| Abrirlo y volver a donde estabas, con las recetas hechas | De 2,2 a 2,3 s | De 2,1 a 2,2 s |

La pausa al cambiar de pantalla es del juego, que levanta el relieve de la que viene. En un PC también está, más corta. En una Series S, unos
dos segundos después de la primera imagen hay una que tarda medio segundo: es de la consola, y se midió igual con otros juegos.

## Lo que deja en la consola

En `LocalState`, que enseña el **File explorer** del portal:

| | |
|---|---|
| `saves\sram.dat` | Tus partidas: las tres ranuras del juego |
| `saves\save99.sav` | La copia para volver a donde estabas |
| `saves\hd2d_settings.txt` | Los ajustes |
| `zelda3.ini` | Los controles y las opciones que no están en los ajustes. Si lo cambias, se queda como lo dejes |
| `zelda3_assets.dat`, y `zelda3_language_….dat` si lo pediste | Lo que salió de tu ROM |
| `recetas.bin` | Las recetas de los sombreadores. Se puede quitar: se hacen otra vez según se juega |
| `arranque.txt` y `arranque-anterior.txt` | El arranque paso a paso, y las caídas, con el sitio del código. El último, y el de antes |
| `ritmo.txt` y `ritmo-anterior.txt` | Cada 10 segundos, a cuántas imágenes por segundo iba y cuánto tardó la más larga |
| `salida.txt` y `errores.txt` | Lo que escribe el propio juego |

Los sitios que salen en `arranque.txt` (`zelda3.exe+0x…`) se buscan en `compilado\zelda3.map`.

## Interruptores para hacer pruebas

Dos archivos de texto en `LocalState`. Sin ellos, todo está como tiene que estar:

- `argumentos.txt`, con una opción del juego en cada renglón. Mientras esté, el juego no vuelve a donde estabas.
- `mesa-env.txt`, con variables para Mesa, una por renglón: `GALLIUM_HUD=fps`.

## Cómo se verificó

**La receta.** Se siguió la guía desde una carpeta vacía, con la PowerShell que trae Windows, y el paquete que salió se instaló y se abrió en
una Series S. El programa es el mismo que se probó antes en las dos consolas: en los mapas del enlazador, sus 5.768 símbolos de código tienen
el mismo nombre y están en el mismo sitio. Los datos sacados de la ROM son idénticos, byte a byte.

Para esta versión se siguió otra vez, como quien ya tenía la 1.0.1: [actualizar](INSTALL.es.md#9-actualizarlo-o-quitarlo), compilar y empaquetar.
El programa vuelve a ser el que se probó en las dos consolas, y con el paquete que salió, en una Series X, se repitieron los seis casos y las dos
zonas de la tabla de abajo.

**El juego**, en una Series X y una Series S, con teclas mandadas desde un PC y fotos de la pantalla:

| Prueba | Detalle |
|---|---|
| De la portada a jugar | Introducción, nombre, partida nueva y diálogos, en español |
| 14 sitios | Bosque, lluvia, cuevas, mazmorras, los dos mundos |
| Los menús | Objetos, mapa en dos alturas, ajustes, filtros |
| Los efectos | Hechizos, bumerán, capa, espejo, la sala de la Trifuerza |
| **GLOW AND DEPTH** | Desde el menú y desde el arranque, también con lluvia |
| Cambiar de pantalla y entrar en una mazmorra | Andando |
| Volver a donde estabas | Si lo cerró la consola, sigue; si lo cerró el jugador, portada |
| La partida de un PC | Copiada a la consola, sale en su ranura y se juega |
| Actualizar | Un paquete con la versión más alta, instalado encima: la partida se queda |
| Lo que dejaba a Link atrapado | Los cinco objetos y la estatua. Con la 1.0.1, en la Series X, fallan los seis. Con esta versión, en las dos consolas, Link vuelve siempre, y la estatua se abre |
| Las dos zonas que lo cerraban | En las dos consolas, se dibujan y el juego sigue |
| Las 13 partidas grabadas, en una Series X | Con el 3D apagado, cada una acaba en el mismo sitio, y con las mismas partidas guardadas, que en un PC. Con el 3D encendido no se pueden comparar, ni siquiera en un PC: esa vista despierta a enemigos que están más lejos, y el juego toma otro camino. Pero pasa por todas sin cerrarse |

**Con un mando** lo ha jugado una persona en la Series S, y va bien. El registro que lleva el propio juego de esa partida, del 2026-12-30, tiene
19 minutos seguidos a 59,8 imágenes por segundo de media; sin contar el arranque, la que más tardó, 0,27 s. Fue antes de esta versión: con esta
todavía no lo ha jugado nadie con un mando.

**Sin probar en la consola:** el juego de principio a fin con un mando, el sonido comparado con el del juego de PC, la música MSU-1 y los
diálogos en otros idiomas. Tampoco, en la Series X, un mando.
