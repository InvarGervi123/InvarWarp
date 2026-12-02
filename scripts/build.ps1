param([string]$Watcom = $env:WATCOM)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (!$Watcom) { $Watcom = & (Join-Path $PSScriptRoot 'setup.ps1') }
$Watcom = (Resolve-Path -LiteralPath $Watcom).Path
$bin = Join-Path $Watcom 'binnt64'
$out = Join-Path $root 'out'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$temp = (Resolve-Path -LiteralPath ([IO.Path]::GetTempPath())).Path
$work = Join-Path $temp ('invar-build-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null

$oldWatcom = $env:WATCOM
$oldInclude = $env:INCLUDE
$oldEdPath = $env:EDPATH
$oldPath = $env:PATH
# Watcom's OMF writer requires a working directory without spaces on Windows.
Push-Location -LiteralPath $work
try {
    $env:WATCOM = $Watcom
    $env:INCLUDE = "$Watcom\h;$Watcom\h\os2"
    $env:EDPATH = "$Watcom\eddat"
    $env:PATH = "$bin;$oldPath"

    $objects = foreach ($module in 'main', 'desktop', 'panel', 'overview', 'files', 'settings', 'preferences',
                                   'theme', 'apps', 'tasks', 'workspace', 'preview', 'install', 'text') {
        $source = Join-Path $root "src\$module.c"
        & (Join-Path $bin 'wcc386.exe') -zq -bt=os2 -3r -wx -we -os -s "-fo=$module.obj" $source | Out-Host
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $module.c." }
        "file $module.obj"
    }
    $stackSource = [IO.File]::ReadAllLines((Join-Path $root 'src\stack.asm'))
    [IO.File]::WriteAllLines((Join-Path $work 'stack.asm'), $stackSource, [Text.Encoding]::ASCII)
    & (Join-Path $bin 'wasm.exe') -zq -we stack.asm | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'OS/2 stack assembly failed.' }

    @('system os2v2_pm', 'option quiet', 'option map=invar.map', 'option stack=65536', 'file stack.obj',
      'option nodefaultlibs,nostub,start=invar_entry_', 'library os2386', 'name invar.exe') + $objects |
        Set-Content -LiteralPath 'invar.lnk' -Encoding Ascii
    & (Join-Path $bin 'wlink.exe') '@invar.lnk' | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'OS/2 linking failed.' }
    Copy-Item -LiteralPath 'invar.exe', 'invar.map' -Destination $out -Force
} finally {
    Pop-Location
    $env:WATCOM = $oldWatcom
    $env:INCLUDE = $oldInclude
    $env:EDPATH = $oldEdPath
    $env:PATH = $oldPath
    $resolvedWork = (Resolve-Path -LiteralPath $work).Path
    if ((Split-Path $resolvedWork) -eq $temp -and (Split-Path $resolvedWork -Leaf) -match '^invar-build-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $resolvedWork -Recurse -Force
    }
}

Write-Output (Join-Path $out 'invar.exe')
