# Building and installing it

*(Español: [INSTALL.es.md](INSTALL.es.md))*

From an empty folder to the game on the console. It was followed that way, with the commands on this page, before publishing it.
Steps 2, 3, 4 and 6 take a few minutes, and most of that is the download, some 200 MB.

## 1. What the PC needs

| | |
|---|---|
| **Windows** | 10 or 11, 64-bit, and some 2 GB free on the drive you build on |
| **[Git](https://git-scm.com/downloads/win)** | Any recent version |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 or newer |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Community is enough, and free. In its installer: the **Desktop development with C++** workload, and under **Individual components**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), which its search box finds by name |
| **Your own ROM** | *A Link to the Past* for the Super Nintendo, the American one. The maps, the pictures and the music come out of it. To have the story in another language, that language's ROM as well: [these are the ones it takes](DEPENDENCIES.md#the-roms-it-takes) |

If something is missing, the scripts stop at once and say what.

**Every command on this page goes in the same place:**

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From the folder made for this, `C:\z3d`.

## 2. Download everything

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. These lines make the folder, `C:\z3d`, and go into it.

```powershell
mkdir C:\z3d
cd C:\z3d
git clone https://github.com/jajdp/zelda-alttp-3d-xbox
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\preparar.ps1
```

The folder can be another one, as long as its path is short and **has no spaces**.

`preparar.ps1` fetches the game's code and puts our changes in it, and downloads what it takes to build it: clang, and SDL2 and Mesa
already built for the console.

**It worked if** it ends with a green line, `todo listo en C:\z3d` (“everything ready”). If it is cut halfway, run it again: what is
already there stays as it is.

## 3. Build the game

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\z3d` (type `cd C:\z3d` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\compilar.ps1
```

**It worked if** the last line starts with `listo: C:\z3d\compilado\zelda3.exe`.

## 4. Take the data out of your ROM

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\z3d` (type `cd C:\z3d` first).

Change the path for your ROM's, between quotes:

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\datos.ps1 -Rom 'D:\roms\zelda.sfc'
```

To have the story in another language too, give that language's ROM as well:

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\datos.ps1 -Rom 'D:\roms\zelda.sfc' -Idioma 'D:\roms\zelda-es.sfc'
```

Nothing happens to the ROM: it is only read.

**It worked if** it says `listo: C:\z3d\datos\zelda3_assets.dat`, and another line with the language, if you asked for one. If it answers
`ROM with hash … not supported`, it is not the American one: [this is how to check](DEPENDENCIES.md#the-roms-it-takes).

## 5. The certificate

A console only installs signed packages, and the signature is yours. **Once and never again**, create a certificate:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From any folder.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

It stays in your Windows user, and the console does not need a copy.

## 6. The package

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\z3d` (type `cd C:\z3d` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**It worked if** it ends with `listo: C:\z3d\paquetes\ZeldaALTTP3D_1.0.0.0_x64.msix`. Next to it, it leaves
`Microsoft.VCLibs.x64.14.00.appx`, Microsoft's C++ libraries, which the console asks for. If you already had certificates of
your own it stops and lists them: pick one with `-Certificado 'CN=My Xbox packages'`.

⚠ That package has what came out of your ROM inside: it is for your consoles, not for sharing.

The package comes out with plain images: the letters Z3D on a green background. To use your own, see [ASSETS.md](ASSETS.md).

## 7. Install it

The console has to be in **Developer Mode** ([how to turn it on](https://learn.microsoft.com/windows/uwp/xbox-apps/devkit-activation)),
**with a profile signed in**, and with its portal enabled: in **Dev Home**, on the **Home** tab, **Remote Access Settings**,
tick **Enable Xbox Device Portal** and set a user name and a password. Dev Home shows the address there.

1. On the PC, open that address in a browser: `https://`, the console's numbers and `:11443` at the end. The browser warns that
   the site is not trusted, because the certificate is the console's own: go on anyway, and type that user name and password.
2. On **Home**, under **My games & apps**, press **Add**.
3. Choose `C:\z3d\paquetes\ZeldaALTTP3D_1.0.0.0_x64.msix` and press **Next**.
4. As a dependency, choose `C:\z3d\paquetes\Microsoft.VCLibs.x64.14.00.appx`, and press **Start**.

**It worked if** **Zelda: A Link to the Past 3D** shows up in that list. If the console says there is no room, see
[that section](#if-the-console-says-there-is-no-room).

## 8. Play

The first time each thing comes up, the console works out how to draw it, and the picture stops: some 4 seconds on the title, and less
afterwards. It takes note, and from the next time you open the game it does all of that ahead ([how](HOW-IT-WORKS.md#the-shaders-made-again-on-every-start)).

| What | Xbox controller | USB keyboard |
|---|---|---|
| Walk | The D-pad or the left stick | The arrows |
| Sword | **A** | `Z` |
| Pick up, talk, run | **B** | `X` |
| Use the item | **X** | `A` |
| The map of the world | **Y** | `S` |
| Item before and after | **LB** and **RB** | `C` and `V` |
| The item screen | **Menu** | `Enter` |
| The dungeon's map; save and quit | **View** | Right `Shift` |
| The settings | Click the left stick, **L3** | `Esc` |
| (the port's own) Frame counter | Click the right stick, **R3**. It starts turned on, at the bottom left | `F` |
| (the port's own) Change between 3D and the original picture | **LT** | `H` |

- **Saving:** as on the cartridge, with **View** and **Save and Quit**.
- **The settings** are in English or German. The story, in the language you gave it in step 4: change it in **LANGUAGE OF THE GAME**.
- **On going to another screen** there is a pause of less than two tenths of a second: the game raises the relief of the one that comes. It
  is there on a PC too.
- **Going out with the Xbox button:** after a while the console closes the game, which is what Developer Mode does. Open it again and it
  goes back by itself **to where you were**. If you close it yourself from the guide, it starts at the title. ⚠ It does not replace saving.
- **The saves of the PC work here**: it is the same `saves` folder, which on the console is in `LocalState`. Copy it
  with the game closed, from the portal: **File explorer** → **LocalAppData** → the folder that starts with `ZeldaALTTP3D` → `LocalState`.

## 9. Update it, or remove it

**A new package**, with new images or because this recipe has changed: `git -C zelda-alttp-3d-xbox pull`, then steps 2 (only its
last line), 3 and 6 again, with the version one higher each time — the console refuses a different package with the same number, and a
lower one. Close the game and install it on top, as in step 7: the saves and the settings stay.

**Remove it from the console**: in Dev Home, on the game, the **View** button and **Uninstall**. ⚠ It takes **your saves** with it:
they are in `LocalState\saves`, and the portal's **File explorer** lets you download them first, one file at a time.

**From the PC**: delete `C:\z3d`. And the certificate, if you do not want it for anything else: in `certmgr.msc`,
under **Personal**, and the copy Windows leaves under **Intermediate Certification Authorities**.

## If the console says there is no room

A program's first installation goes through a part of the console of only 5 GB, which everything you install shares. When it is almost
full it answers `There is not enough space on the disk` (`0x80070070`), however much is free elsewhere. Updates go somewhere else. So a
minimal package goes in first, the **seed**, and then the real one, which by then is an update:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\z3d` (type `cd C:\z3d` first).

```powershell
powershell -ExecutionPolicy Bypass -File zelda-alttp-3d-xbox\tools\empaquetar.ps1 -Version 0.9.0.0 -Semilla
```

Install `C:\z3d\paquetes\ZeldaALTTP3D_0.9.0.0_x64-semilla.msix` as in step 7, do not open it, and do step 7 again with the
real package.

## When it goes wrong

| What you see | What it is |
|---|---|
| `A Visual Studio 2022 le falta: …` | That component is not installed: add it with the Visual Studio Installer |
| `Falta Python 3.10 o más nuevo` | There is no Python, or it is an old one. A new Windows has a `python` that only opens the Store: that is not it |
| `La carpeta … lleva espacios` | The path has spaces: use another folder, such as `C:\z3d` |
| A step that starts with `preparar-` fails | There is no connection, or it was cut. Run it again |
| `ROM with hash … not supported` | It is not the ROM it needs: [these are the ones it takes](DEPENDENCIES.md#the-roms-it-takes) |
| The console rejects the package, or installs it and it is still the old one | The version did not go up: step 6 with a higher `-Version` |
| The game is installed, and opening it does nothing | Nobody is signed in on the console: it happens after every restart |
| It looks very dark | It is night in the game: in the settings, **TIME OF DAY** or **DAY AND NIGHT** |
| It looks flat, as on a Super Nintendo | The 3D view is off: **LT** |

What the game says about itself is in `LocalState\arranque.txt`, and what it said the time before, in `arranque-anterior.txt`.
