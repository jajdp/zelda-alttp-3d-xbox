# Zelda: A Link to the Past 3D on Xbox — a UWP port

How to take [Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster) 1.2.1, a fan-made version of *A Link to the
Past* (Super Nintendo, 1991) with the world in 3D and the figures in pixels, and run it **on an Xbox Series X or Series S in Developer
Mode**.

*(Español: [README.es.md](README.es.md))*

It is not an emulator. It is the decompilation of the game, built for the console, with your own ROM. It runs at 60 FPS at 1080p on both, and
if you go out to Home and come back it goes on from where you left it.

**To build it and install it: [docs/INSTALL.md](docs/INSTALL.md)**, from an empty folder to the game on the console.

⚠ **If your package came out of 1.0.0 or 1.0.1, build it again.** With it, using the bow, the hammer, either rod or the Cane of Somaria leaves
Link stuck for good, and the game cannot be finished. [How to update](docs/INSTALL.md#9-update-it-or-remove-it): your saves stay.

## Which console this was tested on

**An Xbox Series X and an Xbox Series S**, both in Developer Mode, driving them from a computer with the keys of a keyboard: the title, a
new game, 14 places in both worlds, the menus, the settings, the spells, and going out to Home and coming back. **It has also been played with
a controller, on the Series S, and it goes well.** Nobody has got to the end of it there with one yet, but a Series X has gone on its own, from
the beginning to the end, through the 13 recorded games that its author keeps with the code. What was tested and what was not is in [how this
was verified](docs/HOW-IT-WORKS.md#how-this-was-verified).

If you play it, [say how it went here](https://github.com/jajdp/zelda-alttp-3d-xbox/issues).

## What is here

| | |
|---|---|
| `tools/` | Four scripts that go from an empty folder to a signed package: they download, build, take the data out of your ROM, and package, with everything in the exact version this was tested with. And the ones they lean on |
| `patches/` | What changes in the game, in a single patch: 55 lines |
| `src/` | The way in for the console, and what has the shaders ready |
| `package/` | The manifest. There is nothing to edit in it |
| `docs/` | [The step-by-step](docs/INSTALL.md), [how it works](docs/HOW-IT-WORKS.md), [the exact versions](docs/DEPENDENCIES.md) and [the package's images](docs/ASSETS.md), in English and Spanish |

## What is **not** here

No ROM, nothing taken out of one, no built program, no package, no artwork, no signing certificate, and none of the libraries that go in the
package: the scripts bring them from where their authors publish them. See [`NOTICE.md`](NOTICE.md).

## What you need first

| | |
|---|---|
| A PC | With Windows 10 or 11, Git, Python 3 and Visual Studio 2022. [INSTALL.md](docs/INSTALL.md) says which parts of it |
| Your own ROM | *A Link to the Past* for the Super Nintendo, the American one. With another language's as well, the story comes in it: Spanish, German, French, Portuguese, Polish, Dutch or Swedish |
| An Xbox | Series X or Series S, in Developer Mode |

## What it had to solve

These are the things that cost time. The recipe already deals with all of them:

| | Symptom | Fix |
|---|---|---|
| 1 | The console only opens UWP apps, and has no OpenGL | A way in of its own, with SDL2, and Mesa, which turns OpenGL into Direct3D 12 |
| 2 | The forest runs at 21 FPS on a Series S | The Xbox's GPU takes some six times as long when each vertex sends it more than four packets of data, and the game sent six. Now they go in four. **It happens to any game that sends more than four** |
| 3 | With **GLOW AND DEPTH**, the picture freezes and the game closes without a word (`0x887A0006`) | A loop in a shader changes its own counter. On a PC it does well; on the Xbox it never ends. It was written another way, with the same result |
| 4 | The title stops for 4 seconds, every time it is opened | The console's driver keeps no compiled shader, and asking it for one brings it down. What is kept is what each one is made from, and five threads make them again on every start |
| 5 | Going out to Home ends the game | It keeps its state every 10 seconds, apart from your saves, and goes back there |
| 6 | The game comes out in a corner of the screen | SDL believes in the window it asked for, though the console gives it another. It is asked for the real size |
| 7 | It installs, and does not open: `0x8027025B` | The C++ libraries go as a dependency, and not inside the package |
| 8 | The package does not fit, though there is room | A first installation goes through a small part of the console. A minimal package goes in first, and the real one as an update |
| 9 | Using the bow, the hammer, either rod or the Cane of Somaria leaves Link stuck for good, and the statue in the Village of Outcasts does not open | The game reads one place past the end of a table, and does not use it. clang takes it as a promise that this never happens, and leaves out the question that ends the action. Now that place exists, and clang is told not to reason that way. **It can happen to any decompilation built with clang** |
| 10 | The game closes on going into two areas of the Dark World, and now and then in others | Version 1.2.1 looks for pieces of the 3D ground outside of its lists, on a PC too. Now it does not |

[HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) has the detail.

## Credits and license

**Almost none of what makes this work is ours.** This repository is a recipe that glues together other people's work; without any one
of these pieces there would be no port at all.

| What it does | Who made it | License |
|---|---|---|
| **[Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster)** — the world in 3D, the light, the effects, the settings: what is built here | **promptnpray** | MIT |
| **[zelda3](https://github.com/snesrev/zelda3)** — the decompilation of *A Link to the Past* it starts from | **snesrev**, and the people its README names | MIT |
| **[LakeSnes](https://github.com/angelo-wf/LakeSnes)** — inside it, the Super Nintendo's picture and sound | **elzo_d** | MIT |
| **[Opus](https://opus-codec.org)** and **[stb](https://github.com/nothings/stb)** — inside it, what reads music and pictures kept apart | **Xiph.Org** and its contributors; **Sean Barrett** | BSD; MIT or public domain |
| **[Mesa](https://mesa3d.org)** — the console's OpenGL. It carries **[zlib](https://zlib.net)**, and Microsoft's `dxil.dll` | the **Mesa** contributors; for UWP, **[aerisarn](https://github.com/aerisarn/mesa-uwp)**; this build, **SternXD**, in [uwp-dep](https://github.com/XboxEmulationHub/uwp-dep). zlib, **Jean-loup Gailly** and **Mark Adler** | MIT; zlib; and Microsoft's terms |
| **[SDL](https://github.com/libsdl-org/SDL)** — window, controller and sound on the console | **Sam Lantinga** and the SDL contributors; built for the console by **Daniel Worley**, in [uwp-dep](https://github.com/worleydl/uwp-dep) | zlib |
| **[llvm-mingw](https://github.com/mstorsjo/llvm-mingw)** — the compiler. It is not in the package | **Martin Storsjö** and the LLVM contributors | each piece, its own |

**The way in for the console, the scripts and this documentation** are by **Recompilaciones**, under the [MIT License](LICENSE).

None of these people made this version for the Xbox. If something fails on the console,
[say so here](https://github.com/jajdp/zelda-alttp-3d-xbox/issues), and not to them.

*The Legend of Zelda: A Link to the Past* is © Nintendo. This project is not affiliated with them, with Microsoft or with the authors of the
projects above, and it distributes nothing that belongs to them: see [`NOTICE.md`](NOTICE.md). Rights holders can write to
**jajdpmail@gmail.com**.
