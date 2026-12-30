# Dependencias

*(English: [DEPENDENCIES.md](DEPENDENCIES.md))*

## Lo que traen los guiones, y en qué versión

`preparar.ps1` trae el juego y las bibliotecas en esos commits exactos, y comprueba el compilador por su SHA-256.

| | Versión |
|---|---|
| [Zelda 3 HD-2D](https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster), el código del juego | 1.2.1, commit `f568ee6e`, del 2026-12-29. MIT; el decodificador de Opus que lleva dentro, BSD |
| SDL2 2.28.5, ya compilada para la consola | De [worleydl/uwp-dep](https://github.com/worleydl/uwp-dep), commit `0ec87d24`. zlib |
| Mesa 25.2.6, ya compilada para la consola | De [XboxEmulationHub/uwp-dep](https://github.com/XboxEmulationHub/uwp-dep), commit `b794346c`. MIT; viene con zlib, y con `dxil.dll`, de Microsoft, con las condiciones de Microsoft |
| [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), de donde salen el compilador y el enlazador. No va en el paquete | 20260616, con clang 22.1.8 |
| [Pillow](https://pypi.org/project/pillow/) y [PyYAML](https://pypi.org/project/PyYAML/), con los que el juego saca los datos de la ROM. No van en el paquete | Las que haya ese día, en una carpeta propia: tu Python no se toca |

**Con otra versión del juego**, lo que puede no encajar es `patches/01-xbox.patch`: son 42 renglones en cinco archivos. Aquí nadie lo ha
probado.

## Lo que pones tú

| | |
|---|---|
| Visual Studio 2022 | Con **Desktop development with C++** y **Universal Windows Platform tools**. De ahí salen las bibliotecas y las cabeceras de la consola, y `makeappx` y `signtool` |
| Git | Cualquier versión reciente |
| Python | 3.10 o más nuevo. No se le instala nada |
| PowerShell | La **5.1** que trae Windows. Las órdenes llevan `-ExecutionPolicy Bypass` porque un Windows recién puesto no ejecuta guiones |
| Tu propia ROM | La de abajo |
| Una Xbox | En **modo desarrollador**, con un perfil iniciado |

## Las ROM que admite

La lista es del propio juego, y no admite ninguna otra. Da igual que lleve o no la cabecera de 512 bytes que ponen algunos copiadores.
Para saber cuál es la tuya, en PowerShell: `Get-FileHash -Algorithm SHA1 'ruta de la ROM'`. Con cabecera, el resultado será otro.

**Para `-Rom`**, solo la americana: *Legend of Zelda, The - A Link to the Past (USA)*, SHA-1 `6d4f10a8b10e10dbe624cb23cf03b88bb8252973`.

**Para `-Idioma`**, si quieres los diálogos en otro:

| Idioma | Cuál es | SHA-1 |
|---|---|---|
| Alemán | La alemana | `2e62494967fb0afdf5da1635607f9641df7c6559` |
| Francés | La francesa | `229364a1b92a05167cd38609b1aa98f7041987cc` |
| Francés de Canadá | La canadiense | `c1c6c7f76fff936c534ff11f87a54162fc0aa100` |
| Inglés europeo | La europea | `7c073a222569b9b8e8ca5fcb5dfec3b5e31da895` |
| Español | La que deja [este parche](https://www.romhacking.net/translations/2195/) | `461fcbd700d1332009c0e85a7a136e2a8e4b111e` |
| Polaco | La de [este](https://www.romhacking.net/translations/5760/) | `3c4d605eefda1d76f101965138f238476655b11d` |
| Portugués | La de [este](https://www.romhacking.net/translations/6530/) | `d0d09ed41f9c373fe6afdccafbf0da8c88d3d90d` |
| Holandés | La de [este](https://www.romhacking.net/translations/1124/) | `fa8adfdba2697c9a54d583a1284a22ac764c7637` |
| Sueco | La de [este](https://www.romhacking.net/translations/982/) | `43cd3438469b2c3fe879ea2f410b3ef3cb3f1ca4` |
| Inglés, traducido de nuevo | La de [Redux](https://www.romhacking.net/translations/6657/), o la de [su versión anterior](https://www.romhacking.net/hacks/2594/) | `b2a07a59e64c498bc1b2f28728f9bf4014c8d582` o `9325c22eb0a2a1f0017157c8b620bc3a605cede1` |

En la consola se ha probado con el español. Los demás los admite el juego, y aquí nadie los ha mirado.
