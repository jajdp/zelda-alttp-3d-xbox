# Dependencies

*(Español: [DEPENDENCIES.es.md](DEPENDENCIES.es.md))*

## What the scripts bring, and in which version

`preparar.ps1` fetches the game and the libraries at those exact commits, and checks the compiler by its SHA-256.

| | Version |
|---|---|
| [Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster), the game's code | 1.2.1, commit `f568ee6e`, of 2026-12-29. MIT; the Opus decoder inside it, BSD |
| SDL2 2.28.5, already built for the console | From [worleydl/uwp-dep](https://github.com/worleydl/uwp-dep), commit `0ec87d24`. zlib |
| Mesa 25.2.6, already built for the console | From [XboxEmulationHub/uwp-dep](https://github.com/XboxEmulationHub/uwp-dep), commit `b794346c`. MIT; it comes with zlib, and with Microsoft's `dxil.dll`, under Microsoft's terms |
| [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), where the compiler and the linker come from. It is not in the package | 20260616, with clang 22.1.8 |
| [Pillow](https://pypi.org/project/pillow/) and [PyYAML](https://pypi.org/project/PyYAML/), with which the game takes the data out of the ROM. They are not in the package | The ones of that day, in a folder of their own: your Python is not touched |

**With another version of the game**, what may not fit is `patches/01-xbox.patch`: 55 lines in seven files. Nobody has tried it here.

## What you bring

| | |
|---|---|
| Visual Studio 2022 | With **Desktop development with C++** and **Universal Windows Platform tools**. The console's libraries and headers, `makeappx` and `signtool` come from there |
| Git | Any recent version |
| Python | 3.10 or newer. Nothing is installed in it |
| PowerShell | The **5.1** that comes with Windows. The commands carry `-ExecutionPolicy Bypass` because a fresh Windows does not run scripts |
| Your own ROM | The one below |
| An Xbox | In **Developer Mode**, with a profile signed in |

## The ROMs it takes

The list is the game's own, and it takes no other. Having or not having the 512-byte header that some copiers add makes no difference to
it. To know which one yours is, in PowerShell: `Get-FileHash -Algorithm SHA1 'path of the ROM'`. With a header, the result is another one.

**For `-Rom`**, only the American one: *Legend of Zelda, The - A Link to the Past (USA)*, SHA-1 `6d4f10a8b10e10dbe624cb23cf03b88bb8252973`.

**For `-Idioma`**, if you want the story in another language:

| Language | Which one | SHA-1 |
|---|---|---|
| German | The German one | `2e62494967fb0afdf5da1635607f9641df7c6559` |
| French | The French one | `229364a1b92a05167cd38609b1aa98f7041987cc` |
| Canadian French | The Canadian one | `c1c6c7f76fff936c534ff11f87a54162fc0aa100` |
| European English | The European one | `7c073a222569b9b8e8ca5fcb5dfec3b5e31da895` |
| Spanish | The one [this patch](https://www.romhacking.net/translations/2195/) makes | `461fcbd700d1332009c0e85a7a136e2a8e4b111e` |
| Polish | The one of [this one](https://www.romhacking.net/translations/5760/) | `3c4d605eefda1d76f101965138f238476655b11d` |
| Portuguese | The one of [this one](https://www.romhacking.net/translations/6530/) | `d0d09ed41f9c373fe6afdccafbf0da8c88d3d90d` |
| Dutch | The one of [this one](https://www.romhacking.net/translations/1124/) | `fa8adfdba2697c9a54d583a1284a22ac764c7637` |
| Swedish | The one of [this one](https://www.romhacking.net/translations/982/) | `43cd3438469b2c3fe879ea2f410b3ef3cb3f1ca4` |
| English, translated again | The one of [Redux](https://www.romhacking.net/translations/6657/), or of [its earlier version](https://www.romhacking.net/hacks/2594/) | `b2a07a59e64c498bc1b2f28728f9bf4014c8d582` or `9325c22eb0a2a1f0017157c8b620bc3a605cede1` |

On the console it was tried with the Spanish one. The game takes the others, and nobody has looked at them here.
