# Laedt die freien Modelle und Boeden (Poly Haven, CC0) aus natur.txt in den Ordner Quellen des Projekts.
# Mehrfach startbar: Vorhandene Dateien mit richtiger Groesse werden uebersprungen.
param([string]$Ziel = (Join-Path $PSScriptRoot '..\Goetterhand\Quellen'), [int]$Minuten = 8)
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; [Net.ServicePointManager]::DefaultConnectionLimit = 8
$ende = (Get-Date).AddMinutes($Minuten); $neu = 0; $da = 0; $fehlt = 0
$Ziel = [IO.Path]::GetFullPath($Ziel); $web = New-Object Net.WebClient
function Save-Datei($url, $pfad, $groesse) {
    if ((Test-Path -LiteralPath $pfad) -and (Get-Item -LiteralPath $pfad).Length -eq $groesse) { $script:da++; return }
    if ((Get-Date) -gt $script:ende) { $script:fehlt++; return }
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($pfad)) | Out-Null
    $script:web.Headers['User-Agent'] = 'asset-fetch'; $script:web.DownloadFile($url, $pfad); $script:neu++
}
foreach ($zeile in Get-Content (Join-Path $PSScriptRoot 'natur.txt')) {
    if (-not $zeile.Trim() -or $zeile.StartsWith('#')) { continue }
    $art, $name, $stufe = $zeile.Trim() -split '\s+'
    $web.Headers['User-Agent'] = 'asset-fetch'; $d = $web.DownloadString("https://api.polyhaven.com/files/$name") | ConvertFrom-Json
    if ($art -eq 'model') {
        $g = $d.gltf.$stufe.gltf; $ordner = Join-Path $Ziel "Modelle\$name"
        Save-Datei $g.url (Join-Path $ordner "$name.gltf") $g.size
        foreach ($p in $g.include.PSObject.Properties) {
            $pfad = [IO.Path]::GetFullPath((Join-Path $ordner $p.Name)); if (-not $pfad.StartsWith($ordner)) { throw "Unerwarteter Pfad $($p.Name)" }
            Save-Datei $p.Value.url $pfad $p.Value.size
        }
        foreach ($p in $d.PSObject.Properties) { if ($p.Name -match '(?i)alpha$' -and $p.Value.$stufe.jpg) { Save-Datei $p.Value.$stufe.jpg.url (Join-Path $ordner ('durchsicht_' + $p.Name.ToLower() + '.jpg')) $p.Value.$stufe.jpg.size } }
    } else {
        foreach ($k in @(@('Diffuse', 'farbe'), @('nor_dx', 'normal'), @('arm', 'arm'), @('Displacement', 'hoehe'))) {
            $j = $d.($k[0]).$stufe.jpg; if ($j) { Save-Datei $j.url (Join-Path $Ziel "Boeden\$($name)_$($k[1]).jpg") $j.size }
        }
    }
}
"Neu: $neu, schon da: $da, offen: $fehlt"
