# Zelda: A Link to the Past 3D en Xbox — un port UWP

Cómo coger [Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster) 1.2.1, una versión de *A Link to the Past*
(Super Nintendo, 1991) hecha por un aficionado, con el mundo en 3D y los personajes en píxeles, y ejecutarla **en una Xbox Series X o
Series S en modo desarrollador**.

*(English: [README.md](README.md))*

No es un emulador. Es la decompilación del juego, compilada para la consola, con tu propia ROM. Va a 60 FPS a 1080p en las dos, y si sales
a la pantalla de inicio y vuelves, sigue donde lo dejaste.

**Para compilarlo e instalarlo: [docs/INSTALL.es.md](docs/INSTALL.es.md)**, de una carpeta vacía al juego en la consola.

⚠ **Si tu paquete salió de la 1.0.0 o de la 1.0.1, hazlo otra vez.** Con él, usar el arco, el martillo, un cetro o el Bastón de Somaria deja a
Link atrapado para siempre, y el juego no se puede terminar. [Cómo actualizar](docs/INSTALL.es.md#9-actualizarlo-o-quitarlo): tus partidas se quedan.

## En qué consola se probó

**En una Xbox Series X y en una Xbox Series S**, las dos en modo desarrollador, manejándolas desde un ordenador, con las teclas de un
teclado: la portada, una partida nueva, 14 sitios de los dos mundos, los menús, los ajustes, los hechizos, y salir a la pantalla de inicio y
volver. **También se ha jugado con un mando, en la Series S, y va bien.** Con él todavía no ha llegado nadie al final, pero una Series X ha
pasado sola, del principio al final, por las 13 partidas grabadas que su autor guarda con el código. Lo que está probado y lo que no, en [cómo
se verificó](docs/HOW-IT-WORKS.es.md#cómo-se-verificó).

Si lo juegas, [di aquí cómo te ha ido](https://github.com/jajdp/zelda-alttp-3d-xbox/issues).

## Qué hay aquí

| | |
|---|---|
| `tools/` | Cuatro guiones que van de una carpeta vacía a un paquete firmado: descargan, compilan, sacan los datos de tu ROM y empaquetan, con todo en la versión exacta con la que esto se probó. Y los que usan ellos |
| `patches/` | Lo que cambia en el juego, en un solo parche: 55 renglones |
| `src/` | La entrada para la consola, y lo que tiene listos los sombreadores |
| `package/` | El manifiesto. No hay nada que editar en él |
| `docs/` | [El paso a paso](docs/INSTALL.es.md), [cómo funciona](docs/HOW-IT-WORKS.es.md), [las versiones exactas](docs/DEPENDENCIES.es.md) y [las imágenes del paquete](docs/ASSETS.es.md), en inglés y en español |

## Qué **no** hay aquí

Ni ROM, ni nada sacado de una, ni programa compilado, ni paquete, ni arte, ni certificado de firma, ni ninguna de las bibliotecas que van en el
paquete: los guiones las traen de donde las publican sus autores. Mira [`NOTICE.es.md`](NOTICE.es.md).

## Lo que hace falta antes

| | |
|---|---|
| Un PC | Con Windows 10 u 11, Git, Python 3 y Visual Studio 2022. [INSTALL.es.md](docs/INSTALL.es.md) dice qué partes de él |
| Tu propia ROM | *A Link to the Past* de Super Nintendo, la americana. Con la de otro idioma, además, los diálogos salen en él: español, alemán, francés, portugués, polaco, holandés o sueco |
| Una Xbox | Series X o Series S, en modo desarrollador |

## Lo que hubo que resolver

Esto es lo que costó tiempo. La receta ya se ocupa de todo:

| | Síntoma | Arreglo |
|---|---|---|
| 1 | La consola solo abre aplicaciones UWP, y no tiene OpenGL | Una entrada propia, con SDL2, y Mesa, que pasa de OpenGL a Direct3D 12 |
| 2 | El bosque va a 21 FPS en una Series S | La gráfica de la Xbox tarda unas seis veces más cuando cada vértice le manda más de cuatro paquetes de datos, y el juego mandaba seis. Ahora van en cuatro. **Le pasa a cualquier juego que mande más de cuatro** |
| 3 | Con **GLOW AND DEPTH**, la imagen se congela y el juego se cierra sin decir nada (`0x887A0006`) | Un bucle de un sombreador cambia su propio contador. En un PC va bien; en la Xbox no termina nunca. Se escribió de otra manera, con el mismo resultado |
| 4 | La portada se para 4 segundos, cada vez que se abre | El controlador de la consola no guarda ningún sombreador compilado, y pedírselo lo tumba. Lo que se guarda es de qué está hecho cada uno, y cinco hilos los hacen otra vez en cada arranque |
| 5 | Salir a la pantalla de inicio termina el juego | Guarda su estado cada 10 segundos, aparte de tus partidas, y vuelve ahí |
| 6 | El juego sale en una esquina de la pantalla | SDL se cree la ventana que pidió, aunque la consola le dé otra. Se le pide el tamaño de verdad |
| 7 | Se instala, y no se abre: `0x8027025B` | Las bibliotecas de C++ van como dependencia, y no dentro del paquete |
| 8 | El paquete no cabe, aunque hay sitio | La primera instalación pasa por una zona pequeña de la consola. Entra primero un paquete mínimo, y el de verdad después, como actualización |
| 9 | Usar el arco, el martillo, un cetro o el Bastón de Somaria deja a Link atrapado para siempre, y la estatua de la aldea del Mundo Oscuro no se abre | El juego lee un puesto más allá del final de una tabla, y no lo usa. clang lo toma como una promesa de que eso no pasa nunca, y quita la pregunta que acaba la acción. Ahora ese puesto existe, y a clang se le dice que no razone así. **Le puede pasar a cualquier decompilación compilada con clang** |
| 10 | El juego se cierra al entrar en dos zonas del Mundo Oscuro, y de vez en cuando en otras | La versión 1.2.1 busca trozos del suelo en 3D fuera de sus listas, también en un PC. Ahora no |

[HOW-IT-WORKS.es.md](docs/HOW-IT-WORKS.es.md) tiene el detalle.

## Créditos y licencia

**Casi nada de lo que hace que esto funcione es nuestro.** Este repositorio es una receta que junta el trabajo de otras personas; sin
cualquiera de estas piezas no habría port.

| Qué hace | Quién lo hizo | Licencia |
|---|---|---|
| **[Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster)** — el mundo en 3D, la luz, los efectos, los ajustes: lo que se compila aquí | **promptnpray** | MIT |
| **[zelda3](https://github.com/snesrev/zelda3)** — la decompilación de *A Link to the Past* de la que parte | **snesrev**, y las personas que nombra su README | MIT |
| **[LakeSnes](https://github.com/angelo-wf/LakeSnes)** — dentro de ella, el vídeo y el sonido de la Super Nintendo | **elzo_d** | MIT |
| **[Opus](https://opus-codec.org)** y **[stb](https://github.com/nothings/stb)** — dentro de ella, los que leen música y dibujos aparte | **Xiph.Org** y sus colaboradores; **Sean Barrett** | BSD; MIT o dominio público |
| **[Mesa](https://mesa3d.org)** — el OpenGL de la consola. Lleva **[zlib](https://zlib.net)**, y `dxil.dll`, de Microsoft | los colaboradores de **Mesa**; para UWP, **[aerisarn](https://github.com/aerisarn/mesa-uwp)**; esta compilación, **SternXD**, en [uwp-dep](https://github.com/XboxEmulationHub/uwp-dep). zlib, **Jean-loup Gailly** y **Mark Adler** | MIT; zlib; y las condiciones de Microsoft |
| **[SDL](https://github.com/libsdl-org/SDL)** — ventana, mando y sonido en la consola | **Sam Lantinga** y los colaboradores de SDL; compilada para la consola por **Daniel Worley**, en [uwp-dep](https://github.com/worleydl/uwp-dep) | zlib |
| **[llvm-mingw](https://github.com/mstorsjo/llvm-mingw)** — el compilador. No va en el paquete | **Martin Storsjö** y los colaboradores de LLVM | cada pieza, la suya |

**La entrada para la consola, los guiones y esta documentación** son de **Recompilaciones**, bajo la [licencia MIT](LICENSE).

Ninguna de estas personas hizo esta versión para la Xbox. Si algo falla en la consola,
[dilo aquí](https://github.com/jajdp/zelda-alttp-3d-xbox/issues), y no a ellas.

*The Legend of Zelda: A Link to the Past* es © Nintendo. Este proyecto no está afiliado con ellos, ni con Microsoft, ni con los autores de los
proyectos de arriba, y no distribuye nada que les pertenezca: mira [`NOTICE.es.md`](NOTICE.es.md). Los titulares de derechos pueden escribir a
**jajdpmail@gmail.com**.
