# Saca de tu ROM lo que el juego necesita —mapas, dibujos, música y textos— y lo deja en datos\. A la ROM no le hace nada.
#   datos.ps1 -Rom 'D:\roms\Legend of Zelda, The - A Link to the Past (USA).sfc'
#   datos.ps1 -Rom '...' -Idioma 'D:\roms\Legend of Zelda, The - A Link to the Past (France).sfc'
#
# La primera tiene que ser la americana. Con -Idioma, los diálogos salen además en el idioma de esa otra, y empiezan en él: en los
# ajustes del juego se pasa de uno a otro. Cuáles admite: docs\DEPENDENCIES.
param(
    [Parameter(Mandatory)][string]$Rom,
    [string]$Idioma
)
. (Join-Path $PSScriptRoot 'comun.ps1')
Confirm-Ruta "$venv\listo.txt" 'Falta preparar.ps1.'
$python = "$venv\Scripts\python.exe"
# Los de hd2d\language.c, por su número: así los guarda el juego en sus ajustes
$idiomas = 'us', 'de', 'fr', 'fr_c', 'en', 'es', 'pl', 'pt', 'redux', 'nl', 'sv'

$Rom = (Get-Item -LiteralPath $Rom).FullName
New-Item -ItemType Directory -Force $datos | Out-Null
Invoke-Paso 'datos-1-juego' { & $python -X utf8 "$juego\assets\restool.py" --extract-from-rom --rom $Rom }
Confirm-Ruta "$juego\zelda3_assets.dat" 'La herramienta del juego no lo ha dejado.'
Move-Item -LiteralPath "$juego\zelda3_assets.dat" "$datos\zelda3_assets.dat" -Force

if ($Idioma) {
    $Idioma = (Get-Item -LiteralPath $Idioma).FullName
    Invoke-Paso 'datos-2-idioma' { & $python -X utf8 "$juego\assets\extract_language.py" $Idioma $datos }
    $cual = @(Get-Content -LiteralPath "$registros\datos-2-idioma.log" | Where-Object { $_ -match '^zelda3_language_(\w+)\.dat$' })[-1]
    $codigo = [regex]::Match($cual, '^zelda3_language_(\w+)\.dat$').Groups[1].Value
    Set-Content -LiteralPath "$datos\idioma.txt" -Value ([array]::IndexOf($idiomas, $codigo)) -Encoding ascii
}
Get-ChildItem -LiteralPath $datos -Filter *.dat | ForEach-Object { Write-Host ('listo: {0}  ({1:N0} KB)' -f $_.FullName, ($_.Length / 1KB)) -ForegroundColor Green }
