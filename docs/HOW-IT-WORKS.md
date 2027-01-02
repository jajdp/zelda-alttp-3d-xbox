# How it works

*(Español: [HOW-IT-WORKS.es.md](HOW-IT-WORKS.es.md))*

## The way there, script by script

| Script | What it does |
|---|---|
| `preparar.ps1` | Fetches the game's code at its commit, puts `patches/01-xbox.patch` in it, and downloads SDL2 and Mesa already built for the console, clang, and what reads the data in the ROM |
| `compilar.ps1` | Builds the game for the console (`construir.py`): the same files as its author's Makefile, plus the ones in `src/` |
| `datos.ps1` | With the game's own tool, takes the maps, the pictures, the music and the text out of your ROM |
| `empaquetar.ps1` | Puts the program, the libraries and that data together, with your certificate's name and the version in the manifest; draws the images that are missing (`imagenes.ps1`), and packages and signs |

What they share is in `comun.ps1`: where each thing goes, how Visual Studio and Python are found, and how each step leaves its log.

## The pieces

The game is [`zelda3`](https://github.com/snesrev/zelda3), *A Link to the Past* written again in C from the cartridge: the same rules, the
same maps, the same random numbers. Zelda 3 HD-2D adds a part that on every frame looks at how the game stands —the map, the figures, the
effects— and draws it in 3D, with OpenGL 3.3. The game does not notice, and that is why it plays as it always did.

The Xbox has no OpenGL, only Direct3D 12. **Mesa** turns one into the other as the game runs, and **SDL2** brings the window, the controller
and the sound. The rest is what a PC program takes for granted and the console does not do, and `src/main.cpp` takes care of that:

| The game expects | On the console | What is done |
|---|---|---|
| The `main()` to be its own | It is the system's | Its own changes its name, and is called from the other one |
| To write next to the program | That folder is read-only | It works in `LocalState`. What travels in the package is copied there: the data, if it changes; the settings, only if they are missing |
| A window of the size it asks for | The console pays no attention, SDL believes it did, and the game draws in a corner | It is asked for the real size of the screen |
| To show frames from the first one on | With Mesa, showing the first ones leaves OpenGL unable to create anything else | The first 32 are not shown |
| Waits of a millisecond | `Sleep` goes in steps of up to 15 | A precise timer |
| What it writes to be seen | There is nowhere | It goes to files: [What it leaves on the console](#what-it-leaves-on-the-console) |

`src/uwp.h` goes in front of every file of the game as it is built, and changes those calls for ours. That way its code is not touched for it.

The compiler is clang because the code uses GCC extensions that Visual C++ does not have, and the console wants programs made the way
Visual C++ makes them. clang understands the first and does the second.

## Four packets per vertex

Just after porting it, the forest ran at 21 frames per second on a Series S. Nothing like that happens on a PC.

Each vertex of what is drawn sends some data to the shader that paints the pixels: where it is, which piece of a texture it gets, which way it
faces. They travel in packets of four numbers. **The GPU of the Xbox has a step there: with four packets it does well, and with five it takes
some six times as long.** The same drawing, on a Series S: 0.8 ms with four, 3.7 ms with five.

The game sent six. Now the data is squeezed into four, and what does not fit —the depth, and where the shadow is looked up— is worked out
again in each pixel. It is in `hd2d/shaders.h`. **It is not about this game: it happens to anyone who sends more than four.**

The other thing made lighter is the window that opens around Link when something hides him. Everything in front was drawn three more times over
the whole screen, and outside of that window nothing of it was left. Now it is drawn only in its rectangle, which is a twentieth of it.

The picture is the same. Compared on a PC, pixel by pixel, in 39 situations: without **GLOW AND DEPTH** at most 1 in every 1,500 changes, and
with it, 1 in every 80, by differences that cannot be seen.

## The loop that hangs the GPU

With **GLOW AND DEPTH** on, the game froze on one picture and closed, without any error. The GPU was lost: `0x887A0006`, “not responding”.

To soften the edge of a shadow, a shader looks at twelve points. It starts with the outer ones, and if they all say the same it does not look at
the rest; to do that, the loop jumped from one to another **changing its own counter from the inside**. On a PC it works. On the Xbox it never
ends.

Now the counter only goes forward, and another number says which point is next: the same points, in the same order. The shadow of the leaves did
the same, and was changed too. We do not know whether the fault is Mesa's or the console's driver's.

## The question clang left out

With 1.0.0 and 1.0.1, using the bow left Link stuck for good: he went on making strange movements, and nothing brought him back. So did the
hammer, the Fire Rod, the Ice Rod and the Cane of Somaria. And in the Village of Outcasts, pulling the statue's trident did not open it, which is
the way into Thieves' Town: **the game could not be finished.** On a PC none of it happens.

The cartridge has in a table how long each of the three steps of the action lasts, and on ending one it looks up the next before asking whether
there is a next one:

```c
static const uint8 kBowDelays[] = { 3, 3, 8 };
// ...
player_handler_timer++;
link_delay_timer_spin_attack = kBowDelays[player_handler_timer];
if (player_handler_timer != 3)
  return;
```

After the third comes one that is not in the table. On a Super Nintendo it is the next byte of the cartridge, and nobody uses it. In C that is not
allowed, and clang takes it at its word: if it has just read place `player_handler_timer` of a table with three, that number is 0, 1 or 2; it is
never 3, and there is no need to ask. So it leaves the question out, and with it everything that comes after: shooting the arrow, and giving Link
back. GCC, which builds the PC game, does not go that far.

Now there are two things, and either one is enough: the tables have that place, and what came out of the cartridge, `src/`, is built with
`-fwrapv-pointer`, which keeps clang from reasoning like that.

To look for more of the same, there are the 13 recorded games its author keeps with the code: the whole story, five hours of it. Played on a PC
without a picture, what GCC builds and what clang builds have to have the same memory on every frame. Before, it was so in 3 of the 13. Now, in all
of them. **This can happen to any decompilation of a cartridge that is built with clang.**

## The ground outside of its lists

On playing those games, the Series X closed the game. It had read memory that was not its own, which a PC more often lets pass. So it was built for
the PC with every reading watched, and every area of the map, every entrance, every room and 650 moments of those games were drawn in 3D. Three
places came out, all in the 3D ground of version 1.2.1:

| Where | What it read |
|---|---|
| Two areas of the Dark World, north of the Ice Palace: the bridge with the pegs, and the one to its east | The palace is at the edge of what is drawn, and the game looked for its picture 1 MB past the end. **It closed every time**, on a PC too |
| A wall in the third row of a map | The roof it stands under, before the beginning of the list. It closed the game now and then |
| The hedges around the Palace of Darkness | What is below the last row. Here it has not closed it |

The first two are corrected the way later versions of Zelda 3 HD-2D do it.

## The shaders, made again on every start

On a PC, the graphics driver keeps the shaders it compiles. **The Xbox's keeps nothing**, and asking it for what it has compiled, to keep it
elsewhere, brings it down. The one that draws the world takes almost 4 seconds, with the picture stopped, and it was like that on every
start.

So what is kept is not the result but what it is made from: the code Mesa hands over, its signature and its settings. Those are the
**recipes**, `LocalState\recetas.bin` (`src/recetas.cpp`). The first time something comes up, the console takes note. From the next start on, five
low-priority threads compile them all while the title is on the screen, and the game finds them ready. Neither the game nor Mesa notices: two
functions in Direct3D 12's table are changed.

Measured on a Series S, with the package this guide builds, just installed: the first time, as the title came up, the picture stopped for
4.2 seconds. The second time, the 8 shaders it had noted were made in 3.0 seconds while it was on the screen, with no stop at all.

- If the game needs one that is halfway, it waits for it to finish instead of starting it again.
- If it closes while they are being made, on the next start they are not made ahead: that way a bad one could not keep it from opening.
- There are 59 of them once everything has been seen.

**To skip even that first time** on a second console, or after removing the game: with it closed, download that file with the portal, leave it as
`package\recetas.bin`, and `empaquetar.ps1` puts it in the package. The ones from a Series S are good on a Series X, and the other way round.
⚠ It has compiled code inside, which is why Git ignores it: it is for you.

## Going back to where you were

Developer Mode ends the game a while after you go out to Home. So every 10 seconds, and also on the way out, the game keeps a copy of its
whole state in `saves\save99.sav`, with the function it already has for that. **Your saves are not touched.** It is written aside and
swapped at once: if the console cuts it halfway, the one before is still there.

On opening it, the console says how the last time ended. If the console closed it, the game goes on from where it was; if you did, it starts at
the title. That notice arrives before SDL calls the game, and SDL does not pass it on: that is why `main.cpp` stands in front of SDL to
hear it.

## How it runs

Measured on 2026-12-30, at 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| Frames per second | 60 | 60 |
| The longest one, without changing screens | 18 ms | 18 ms |
| Work per frame, out of the 16.7 ms there are | 1.0 to 9.4 ms | 1.8 to 5.0 ms |
| Going to another screen | 0.17 s | 0.16 s |
| Going into a dungeon | 0.05 s | 0.05 s |
| Opening it and being back where you were, with the recipes made | 2.2 to 2.3 s | 2.1 to 2.2 s |

The pause on changing screens is the game's, which raises the relief of the one that comes. It is there on a PC too, and shorter. On a Series
S, some two seconds after the first picture there is one that takes half a second: it is the console's, and other games measured the same.

## What it leaves on the console

In `LocalState`, which the portal's **File explorer** shows:

| | |
|---|---|
| `saves\sram.dat` | Your saves: the game's three slots |
| `saves\save99.sav` | The copy that takes you back to where you were |
| `saves\hd2d_settings.txt` | The settings |
| `zelda3.ini` | The controls, and the options that are not in the settings. If you change it, it stays the way you leave it |
| `zelda3_assets.dat`, and `zelda3_language_….dat` if you asked for one | What came out of your ROM |
| `recetas.bin` | The recipes of the shaders. It can be deleted: they are made again as you play |
| `arranque.txt` and `arranque-anterior.txt` | The start step by step, and the crashes, with the place in the code. The last one, and the one before |
| `ritmo.txt` and `ritmo-anterior.txt` | Every 10 seconds, how many frames per second it ran at and how long the longest one took |
| `salida.txt` and `errores.txt` | What the game itself writes |

The places in `arranque.txt` (`zelda3.exe+0x…`) are looked up in `compilado\zelda3.map`.

## Switches for testing

Two text files in `LocalState`. Without them, everything is as it should be:

- `argumentos.txt`, with one of the game's options on each line. While it is there, the game does not go back to where you were.
- `mesa-env.txt`, with variables for Mesa, one per line: `GALLIUM_HUD=fps`.

## How this was verified

**The recipe.** The guide was followed from an empty folder, with the PowerShell that comes with Windows, and the package it gave was installed
and opened on a Series S. The program is the same one that had been tested on both consoles: in the linker's maps, its 5,768 code symbols have
the same name and sit in the same place. The data taken from the ROM is identical, byte by byte.

For this version it was followed again, as someone who already had 1.0.1 does: [update](INSTALL.md#9-update-it-or-remove-it), build, and package.
The program is once more the one tested on both consoles, and with the package it gave, on a Series X, the six cases and the two areas in the
table below were tried again.

**The game**, on a Series X and a Series S, with keys sent from a PC and pictures of the screen:

| Test | Detail |
|---|---|
| From the title to playing | Introduction, name, new game and dialogues, in Spanish |
| 14 places | Forest, rain, caves, dungeons, both worlds |
| The menus | Items, map at two heights, settings, filters |
| The effects | Spells, boomerang, cape, mirror, the Triforce room |
| **GLOW AND DEPTH** | From the menu and from the start, in the rain too |
| Changing screen and entering a dungeon | On foot |
| Going back to where you were | Closed by the console, it goes on; closed by the player, the title |
| A save from a PC | Copied to the console, it shows up in its slot and it plays |
| Updating | A package with a higher version, installed on top: the save stays |
| What left Link stuck | The five items and the statue. With 1.0.1, on the Series X, the six of them fail. With this version, on both consoles, he comes back every time, and the statue opens |
| The two areas that closed it | On both consoles, they are drawn and the game goes on |
| The 13 recorded games, on a Series X | With the 3D off, each one ends in the same place, and with the same saves, as on a PC. With the 3D on they cannot be compared, not even on a PC: that view wakes up enemies that are farther away, and the game takes another course. But it goes through all of them without closing |

**With a controller**, one person has played it on the Series S, and it goes well. The game's own record of that session, on 2026-12-30, has 19
minutes in a row at 59.8 frames per second on average; leaving out the start, the longest frame took 0.27 s. That was before this version: with
this one, nobody has played it with a controller yet.

**Not tested on the console:** the game from beginning to end with a controller, the sound compared with the PC game's, MSU-1 music and the
dialogues in other languages. Nor, on the Series X, a controller.
