# Trae el código del juego y lo que hace falta para compilarlo, en las versiones con las que está probado, y le pone los cambios de
# esta receta. Se puede repetir: lo que ya está se queda como está, y si la receta ha cambiado, pone los cambios nuevos.
# No baja nada de Nintendo.
#
# ⚠ Lo que cambies a mano en juego\ se pierde cuando la receta cambia.
. (Join-Path $PSScriptRoot 'comun.ps1')
if (-not (Get-Command git -EA SilentlyContinue)) { throw 'Falta Git: https://git-scm.com/downloads/win' }
$python = Find-Python
$env:GIT_TERMINAL_PROMPT = '0'             # si una dirección ya no existe, que falle en vez de pedir una contraseña
$descargas = Join-Path $raiz 'descargas'

# Un repositorio en un commit exacto, sin su historia y con los renglones tal como los publica su autor: el parche los necesita así.
function Get-Commit([string]$destino, [string]$url, [string]$commit) {
    if (-not (Test-Path -LiteralPath "$destino\.git")) { & git init -q $destino }
    & git -C $destino config core.autocrlf false
    & git -C $destino config core.eol lf
    & git -C $destino cat-file -e "$commit^{commit}"
    if ($LASTEXITCODE) { & git -C $destino fetch -q --depth 1 $url $commit }
    if ($LASTEXITCODE -eq 0) { & git -C $destino reset -q --hard $commit }
}

# --- el código del juego, con el parche -------------------------------------------------------------------------------
$commit = 'f568ee6e2657519d42d7e8d40b223e7bf1d5f34d'         # la versión 1.2.1
$parche = Join-Path $repo 'patches\01-xbox.patch'
$receta = "$commit $((Get-FileHash -LiteralPath $parche -Algorithm SHA256).Hash)"
$marca  = Join-Path $juego '.git\receta.txt'                 # lo que lleva puesto; se escribe lo último
if ((Test-Path -LiteralPath $marca) -and (Get-Content -LiteralPath $marca -Raw).Trim() -eq $receta) {
    Write-Host '== el juego ya estaba' -ForegroundColor Cyan
} else {
    Invoke-Paso 'preparar-1-juego' { Get-Commit $juego 'https://github.com/promptnpray/zelda-a-link-to-the-past-3d-remaster' $commit }
    Invoke-Paso 'preparar-2-parche' { & git -C $juego apply --whitespace=nowarn $parche }
    Set-Content -LiteralPath $marca -Value $receta -Encoding ascii
}

# --- las bibliotecas de la consola, ya compiladas --------------------------------------------------------------------
if (Test-Path -LiteralPath "$sdl\x64\bin\SDL2.dll") { Write-Host '== SDL2 ya estaba' -ForegroundColor Cyan } else {
    Invoke-Paso 'preparar-3-sdl2' { Get-Commit $sdl 'https://github.com/worleydl/uwp-dep' '0ec87d2406b47743772e2787654275a6f6c0e284' }
}
# Mesa 25.2.6, la única con la que se ha probado. Está en un commit que ya no cuelga de ninguna rama, y GitHub lo sirve mientras lo
# conserve.
if (Test-Path -LiteralPath "$mesa\x64\bin\opengl32.dll") { Write-Host '== Mesa ya estaba' -ForegroundColor Cyan } else {
    try {
        Invoke-Paso 'preparar-4-mesa' { Get-Commit $mesa 'https://github.com/XboxEmulationHub/uwp-dep' 'b794346c0ec3df6e6c785f9915cbc308bf1129a9' }
    } catch {
        Write-Warning ('No se ha podido bajar la Mesa 25.2.6, la única probada. Si hay conexión, es que GitHub ya no la conserva: el ' +
            'paquete llevará la 25.1.1 que viene con SDL2, y con esa no se ha probado este juego. Para intentarlo otra vez, repite este guion.')
    }
}

# --- con qué se compila ----------------------------------------------------------------------------------------------
if (Test-Path -LiteralPath $llvm) { Write-Host '== clang ya estaba' -ForegroundColor Cyan } else {
    $cual = 'llvm-mingw-20260616-ucrt-x86_64'
    $zip  = Join-Path $descargas "$cual.zip"
    Invoke-Paso 'preparar-5-clang' {
        New-Item -ItemType Directory -Force $descargas | Out-Null
        if (-not (Test-Path -LiteralPath $zip)) {
            & curl.exe --fail -sSL -o "$zip.parte" "https://github.com/mstorsjo/llvm-mingw/releases/download/20260616/$cual.zip"
            if ($LASTEXITCODE -eq 0) { Move-Item -LiteralPath "$zip.parte" $zip }
        }
    }
    $es = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
    if ($es -ne 'B9B68A4D276E16FA25802AABA458E4638F64B3884C290AACCDC2D87083B6CA35') { throw "$zip no es el archivo que se esperaba (SHA-256 $es): apártalo y repite." }
    Invoke-Paso 'preparar-6-clang' { & "$env:SystemRoot\System32\tar.exe" -xf $zip -C $descargas }
    Move-Item -LiteralPath "$descargas\$cual" $llvm
}

# --- con qué se sacan los datos de tu ROM ----------------------------------------------------------------------------
# Lo hace un guion del propio juego, y pide dos bibliotecas de Python. Van en una carpeta aparte: el tuyo no se toca.
if (Test-Path -LiteralPath "$venv\listo.txt") { Write-Host '== Pillow y PyYAML ya estaban' -ForegroundColor Cyan } else {
    Invoke-Paso 'preparar-7-python' {
        & $python -m venv $venv
        if ($LASTEXITCODE -eq 0) { & "$venv\Scripts\python.exe" -m pip install --quiet --disable-pip-version-check Pillow PyYAML }
    }
    Set-Content -LiteralPath "$venv\listo.txt" -Value 'Pillow PyYAML' -Encoding ascii
}

Write-Host "todo listo en $raiz. La carpeta «descargas» ya no hace falta." -ForegroundColor Green
