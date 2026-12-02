$ErrorActionPreference = 'Stop'

$toolsDirectory = Join-Path (Split-Path $PSScriptRoot) '.tools'
$watcom = Join-Path $toolsDirectory 'watcom'
$archive = Join-Path $toolsDirectory 'ow-snapshot.tar.xz'
$version = '2026-11-01-Build'
$sha256 = '89e90b7544cf3ea4a38124ec4c104a5027f31101405d7115c3f833daa465bb48'
$compiler = Join-Path $watcom 'binnt64\wcc386.exe'
$ready = Join-Path $watcom "$version.ready"

if ((Test-Path -LiteralPath $ready) -and (Test-Path -LiteralPath $compiler)) {
    Write-Output $watcom
    return
}

New-Item -ItemType Directory -Path $toolsDirectory, $watcom -Force | Out-Null
if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $sha256) {
    $partial = "$archive.download"
    curl.exe --fail --location --silent --show-error --retry 2 `
        "https://github.com/open-watcom/open-watcom-v2/releases/download/$version/ow-snapshot.tar.xz" `
        --output $partial
    if ($LASTEXITCODE -ne 0) { throw 'Open Watcom download failed.' }
    if ((Get-FileHash -LiteralPath $partial).Hash -ne $sha256) { throw 'Open Watcom checksum mismatch.' }
    Move-Item -LiteralPath $partial -Destination $archive -Force
}

tar.exe -xf $archive -C $watcom
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $compiler)) { throw 'Open Watcom extraction failed.' }
New-Item -ItemType File -Path $ready -Force | Out-Null
Write-Output $watcom
