param(
    [switch]$Run,
    [switch]$Eject,
    [string]$VBoxManage = (Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe')
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$out = Join-Path $root 'out'
$vm = 'OS/2 warp 4.5'

function Invoke-VBox {
    param([Parameter(ValueFromRemainingArguments = $true)] [string[]]$Arguments)
    & $VBoxManage @Arguments
    if ($LASTEXITCODE -ne 0) { throw "VBoxManage failed ($LASTEXITCODE)." }
}

if ($Run -and $Eject) { throw '-Run and -Eject are mutually exclusive.' }
$info = Invoke-VBox showvminfo $vm '--machinereadable'
if ($Run -and $info -notcontains 'VMState="running"') {
    throw 'Start the development VM and focus a windowed OS/2 command prompt before using -Run.'
}

$floppy = $info | Where-Object { $_ -match '^"Floppy-0-0"=' }
if ($floppy -ne '"Floppy-0-0"="emptydrive"') {
    if ($floppy -notmatch '^"Floppy-0-0"="(.+)"$') { throw 'The development VM has no configured floppy drive.' }
    $mounted = $Matches[1].Replace('\\', '\')
    if ((Split-Path $mounted) -ne $out -or (Split-Path $mounted -Leaf) -notmatch '^invar-\d{17}-[0-9a-f]{8}\.img$') {
        throw "Drive A: contains another disk image: $mounted"
    }
}

if ($Eject) {
    if ($mounted) {
        Invoke-VBox storageattach $vm '--storagectl' Floppy '--port' 0 '--device' 0 '--type' fdd '--medium' emptydrive
        Invoke-VBox closemedium floppy $mounted
    }
    return
}

$exe = & (Join-Path $PSScriptRoot 'build.ps1')
$stamp = (Get-Date).ToString('yyyyMMddHHmmssfff')
$id = [guid]::NewGuid().ToString('N').Substring(0, 8)
$image = Join-Path $out "invar-$stamp-$id.img"
$stage = Join-Path $out 'media'
New-Item -ItemType Directory -Path $stage -Force | Out-Null
$guestFiles = foreach ($name in 'INSTALL.CMD', 'INVAR.CFG', 'RECOVER.CMD') {
    $content = [IO.File]::ReadAllText((Join-Path $root "guest\$name")) -replace '\r?\n', "`r`n"
    [IO.File]::WriteAllText((Join-Path $stage $name), $content, [Text.Encoding]::ASCII)
    Join-Path $stage $name
}
python (Join-Path $PSScriptRoot 'fat12.py') $image $exe @guestFiles
if ($LASTEXITCODE -ne 0) { throw 'FAT12 media creation failed.' }

Invoke-VBox storageattach $vm '--storagectl' Floppy '--port' 0 '--device' 0 '--type' fdd '--medium' $image
if ($mounted) { Invoke-VBox closemedium floppy $mounted }
if ($Run) {
    Invoke-VBox controlvm $vm keyboardputstring 'A:\INSTALL.CMD'
    Invoke-VBox controlvm $vm keyboardputscancode '1c' '9c'
} else {
    Write-Output 'Floppy mounted. Run A:\INSTALL.CMD in the development VM.'
}
Write-Output $image
