# Compilarlo e instalarlo

*(English: [INSTALL.md](INSTALL.md))*

De una carpeta vacía al juego en la consola. Se siguió así, con las órdenes de esta página, antes de publicarla. Los pasos 2, 3, 4 y
6 tardan unos minutos, y casi todo ese rato es la descarga, de unos 200 MB.

## 1. Lo que necesita el PC

| | |
|---|---|
| **Windows** | 10 u 11, de 64 bits, y unos 2 GB libres en la unidad donde se compila |
| **[Git](https://git-scm.com/downloads/win)** | Cualquier versión reciente |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 o más nuevo |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Basta el Community, que es gratis. En su instalador: la carga de trabajo **Desarrollo para el escritorio con C++** (*Desktop development with C++*) y, en **Componentes individuales**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), que su buscador encuentra por el nombre |
| **Tu propia ROM** | *A Link to the Past* de Super Nintendo, la americana. De ella salen los mapas, los dibujos y la música. Para tener los diálogos en otro idioma, además la de ese idioma: [cuáles valen](DEPENDENCIES.es.md#las-rom-que-admite) |

Si falta algo, los guiones se paran enseguida y dicen qué.

**Todas las órdenes de esta página van en el mismo sitio:**

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde la carpeta que se crea para esto, `C:\z3d`.

## 2. Bajarlo todo

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Estas líneas crean la carpeta, `C:\z3d`, y entran en ella.

```powershell
mkdir C:\z3d
cd C:\z3d
git clone https://github.com/jajdp/zelda-alttp-3d-xbox
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\preparar.ps1
```

La carpeta puede ser otra, siempre que su ruta sea corta y **no lleve espacios**.

`preparar.ps1` trae el código del juego y le pone nuestros cambios, y baja lo que hace falta para compilarlo: clang, y SDL2 y Mesa ya
compiladas para la consola.

**Ha ido bien si** termina con una línea verde, `todo listo en C:\z3d`. Si se corta a medias, vuelve a ejecutarlo: lo que ya
está se queda como está.

## 3. Compilar el juego

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\z3d` (escribe antes `cd C:\z3d`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\compilar.ps1
```

**Ha ido bien si** la última línea empieza por `listo: C:\z3d\compilado\zelda3.exe`.

## 4. Sacar los datos de tu ROM

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\z3d` (escribe antes `cd C:\z3d`).

Cambia la ruta por la de tu ROM, entre comillas:

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\datos.ps1 -Rom 'D:\roms\zelda.sfc'
```

Para tener además los diálogos en otro idioma, da también la ROM de ese idioma:

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\datos.ps1 -Rom 'D:\roms\zelda.sfc' -Idioma 'D:\roms\zelda-es.sfc'
```

A la ROM no le pasa nada: solo se lee.

**Ha ido bien si** dice `listo: C:\z3d\datos\zelda3_assets.dat`, y otra línea con el idioma, si lo pediste. Si contesta `ROM with hash …
not supported`, no es la americana: [así se comprueba](DEPENDENCIES.es.md#las-rom-que-admite).

## 5. El certificado

Una consola solo instala paquetes firmados, y la firma es tuya. **Una vez y nunca más**, crea un certificado:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde cualquier carpeta.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

Se queda en tu usuario de Windows, y la consola no necesita una copia.

## 6. El paquete

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\z3d` (escribe antes `cd C:\z3d`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**Ha ido bien si** termina con `listo: C:\z3d\paquetes\ZeldaALTTP3D_1.0.0.0_x64.msix`. Al lado deja
`Microsoft.VCLibs.x64.14.00.appx`, las bibliotecas de C++ de Microsoft, que la consola pide. Si ya tenías otros certificados tuyos,
se para y los enumera: elige uno con `-Certificado 'CN=My Xbox packages'`.

⚠ Ese paquete lleva dentro lo que salió de tu ROM: es para tus consolas, no para compartirlo.

El paquete sale con unas imágenes sencillas: las letras Z3D sobre un fondo verde. Para poner las tuyas, mira
[ASSETS.es.md](ASSETS.es.md).

## 7. Instalarlo

La consola tiene que estar en **modo desarrollador** ([cómo se activa](https://learn.microsoft.com/es-es/windows/uwp/xbox-apps/devkit-activation)),
**con un perfil iniciado** y con su portal encendido: en **Dev Home**, pestaña **Home**, **Remote Access Settings**, marca
**Enable Xbox Device Portal** y pon un usuario y una contraseña. La dirección la enseña ahí el propio Dev Home.

1. En el PC, abre esa dirección en un navegador: `https://`, los números de la consola y `:11443` al final. El navegador avisa de
   que el sitio no es de confianza, porque el certificado es de la propia consola: sigue adelante y escribe ese usuario y esa
   contraseña.
2. En **Home**, dentro de **My games & apps**, pulsa **Add**.
3. Elige `C:\z3d\paquetes\ZeldaALTTP3D_1.0.0.0_x64.msix` y pulsa **Next**.
4. Como dependencia, elige `C:\z3d\paquetes\Microsoft.VCLibs.x64.14.00.appx`, y pulsa **Start**.

**Ha ido bien si** **Zelda: A Link to the Past 3D** aparece en esa lista. Si la consola dice que no hay sitio, mira
[ese apartado](#si-la-consola-dice-que-no-hay-sitio).

## 8. Jugar

La primera vez que sale cada cosa, la consola prepara cómo se dibuja, y la imagen se para: unos 4 segundos en la portada, y menos
después. Lo apunta, y la próxima vez que abras el juego ya lo hace por adelantado ([cómo](HOW-IT-WORKS.es.md#los-sombreadores-hechos-otra-vez-en-cada-arranque)).

| Qué | Mando de Xbox | Teclado USB |
|---|---|---|
| Andar | La cruceta o la palanca izquierda | Las flechas |
| Espada | **A** | `Z` |
| Coger, hablar, correr | **B** | `X` |
| Usar el objeto | **X** | `A` |
| El mapa del mundo | **Y** | `S` |
| Objeto anterior y siguiente | **LB** y **RB** | `C` y `V` |
| La pantalla de objetos | **Menú** | `Intro` |
| El mapa de la mazmorra; guardar y salir | **Ver** | `Mayús` derecha |
| Los ajustes | Pulsar la palanca izquierda, **L3** | `Esc` |
| (propio del port) Contador de imágenes | Pulsar la palanca derecha, **R3**. Empieza encendido, abajo a la izquierda | `F` |
| (propio del port) Cambiar entre el 3D y la imagen original | **LT** | `H` |

- **Guardar:** como en el cartucho, con **Ver** y **Save and Quit**.
- **Los ajustes** están en inglés o en alemán. Los diálogos, en el idioma que les diste en el paso 4: se cambia en **LANGUAGE OF THE
  GAME**.
- **Al pasar a otra pantalla** hay una pausa de menos de dos décimas de segundo: el juego levanta el relieve de la que viene. En un PC
  también está.
- **Salir con el botón Xbox:** la consola cierra el juego al rato, que es lo que hace el modo desarrollador. Al abrirlo otra vez vuelve él
  solo **a donde estabas**. Si lo cierras tú desde la guía, empieza por la portada. ⚠ No sustituye a guardar la partida.
- **Las partidas del PC valen**: es la misma carpeta `saves`, que en la consola está en `LocalState`. Cópiala con el juego cerrado,
  desde el portal: **File explorer** → **LocalAppData** → la carpeta que empieza por `ZeldaALTTP3D` → `LocalState`.

## 9. Actualizarlo o quitarlo

**Un paquete nuevo**, con otras imágenes o porque esta receta ha cambiado: `git -C zelda-alttp-3d-xbox pull`, y después otra
vez los pasos 2 (solo su última línea), 3 y 6, subiendo la versión cada vez: la consola no admite un paquete distinto con el mismo
número, ni uno más bajo. Cierra el juego e instálalo encima, como en el paso 7: las partidas y los ajustes se quedan.

**Quitarlo de la consola**: en Dev Home, sobre el juego, el botón **Ver** y **Uninstall**. ⚠ Se lleva **tus partidas**: están en
`LocalState\saves`, y el **File explorer** del portal deja bajarlas antes, archivo por archivo.

**Del PC**: borra `C:\z3d`. Y el certificado, si no lo quieres para nada más: en `certmgr.msc`, dentro de **Personal**, y la
copia que Windows deja en **Entidades de certificación intermedias**.

## Si la consola dice que no hay sitio

La primera instalación de un programa pasa por una zona de la consola de solo 5 GB, que comparten todos los que instales. Si está casi
llena contesta `There is not enough space on the disk` (`0x80070070`), aunque quede sitio de sobra en el resto. Las actualizaciones
van a otro lado. Así que se instala primero un paquete mínimo, la **semilla**, y después el de verdad, que ya es una actualización:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\z3d` (escribe antes `cd C:\z3d`).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Instala `C:\z3d\paquetes\ZeldaALTTP3D_0.9.0.0_x64-semilla.msix` como en el paso 7, no lo abras, y repite el paso 7 con el
paquete de verdad.

## Cuando algo sale mal

| Lo que ves | Lo que es |
|---|---|
| `A Visual Studio 2022 le falta: …` | Ese componente no está instalado: añádelo con el instalador de Visual Studio |
| `Falta Python 3.10 o más nuevo` | No hay Python, o es viejo. Un Windows nuevo trae un `python` que solo abre la Tienda: ese no vale |
| `La carpeta … lleva espacios` | Usa otra carpeta, como `C:\z3d` |
| Falla un paso que empieza por `preparar-` | No hay conexión, o se ha cortado. Vuelve a ejecutarlo |
| `ROM with hash … not supported` | La ROM no es la que hace falta: [cuáles valen](DEPENDENCIES.es.md#las-rom-que-admite) |
| La consola rechaza el paquete, o lo instala y sigue siendo el de antes | La versión no ha subido: el paso 6 con un `-Version` más alto |
| El juego está instalado, y al abrirlo no hace nada | No hay ningún perfil iniciado en la consola: pasa después de cada reinicio |
| Se ve muy oscuro | Es de noche en el juego: en los ajustes, **TIME OF DAY** o **DAY AND NIGHT** |
| Se ve plano, como en una Super Nintendo | La vista 3D está apagada: **LT** |

Lo que el juego cuenta de sí mismo está en `LocalState\arranque.txt`, y lo de la vez anterior, en `arranque-anterior.txt`.
