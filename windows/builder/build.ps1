# Makes the finished PS4 package. Started by BUILD_FOR_PS4.bat.
# It uses only what Windows 10 and 11 already have, downloads nothing and installs nothing.
param([string]$Rom, [string]$Patch, [switch]$Test)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$top = Split-Path $here
$out = Join-Path $top 'READY_FOR_PS4'

function Say($text, $color = 'Gray') { foreach ($l in "$text" -split "`n") { Write-Host "  $l" -ForegroundColor $color } }
function Finish($code) {
    Write-Host ''
    if (-not $Test) { [void](Read-Host '  Press Enter to close this window') }
    exit $code
}
function Pick($title, $filter, $folder) {
    $d = New-Object System.Windows.Forms.OpenFileDialog
    $d.Title = $title; $d.Filter = $filter
    if ($folder -and (Test-Path -LiteralPath $folder)) { $d.InitialDirectory = $folder }
    $front = New-Object System.Windows.Forms.Form -Property @{ TopMost = $true; ShowInTaskbar = $false }
    try { if ($d.ShowDialog($front) -eq 'OK') { return $d.FileName } } finally { $front.Dispose() }
    Say 'Nothing was chosen, so nothing was made. Double-click BUILD_FOR_PS4 to try again.' 'Yellow'
    Finish 1
}
# the plain message, also when the packer's error is wrapped by PowerShell
function Message($err) { $e = $err.Exception; while ($e.InnerException) { $e = $e.InnerException }; $e.Message }

Write-Host ''
Say 'WRESTLEFEST PLUS FOR PS4' 'Cyan'
Say "This makes the finished package from your own files. Keep this window open.`n"
try {
    $self = Join-Path $here 'core\wrestlefestplus_libretro_ps4.self'
    $info = Join-Path $here 'core\wrestlefestplus_libretro.info'
    foreach ($f in $self, $info, (Join-Path $here 'packer.cs')) {
        if (-not (Test-Path -LiteralPath $f)) { throw "A file of this builder is missing: $(Split-Path $f -Leaf). Unzip the whole download again." }
    }
    $code = [IO.File]::ReadAllText((Join-Path $here 'packer.cs'))
    if ($PSVersionTable.PSEdition -eq 'Core') { Add-Type -TypeDefinition $code -CompilerOptions '-langversion:5' -WarningAction SilentlyContinue }
    else {
        Add-Type -AssemblyName System.Windows.Forms
        Add-Type -TypeDefinition $code -ReferencedAssemblies 'System.IO.Compression', 'System.IO.Compression.FileSystem'
    }
    $downloads = Join-Path ([Environment]::GetFolderPath('UserProfile')) 'Downloads'

    # 1. the ROM: the window opens where a wwfwfest.zip is, if one is close by
    $start = $top, (Split-Path $top), (Split-Path (Split-Path $top)), $downloads | Where-Object { $_ -and (Test-Path -LiteralPath (Join-Path $_ 'wwfwfest.zip')) } | Select-Object -First 1
    if (-not $start) { $start = $downloads }
    Say '1 of 3  Your ROM' 'White'
    while ($true) {
        if (-not $Rom) {
            Say 'Choose your own WWF WrestleFest ROM: wwfwfest.zip (World set). Do not unzip it.'
            $Rom = Pick 'Choose your WWF WrestleFest ROM (wwfwfest.zip)' 'Zip files (*.zip)|*.zip' $start
        }
        try { [Packer]::CheckRom($Rom); Say "OK: $Rom`n" 'Green'; break }
        catch { Say (Message $_) 'Yellow'; if ($Test) { throw }; $Rom = '' }
    }

    # 2. the patch: looks next to the builder and in Downloads, asks only if it is not there
    Say '2 of 3  The WrestleFest Plus v3.1.5 patch' 'White'
    $kind = 'none'; $newer = $false
    if ($Patch) { $kind = [Packer]::WhichPatch($Patch) }
    else {
        $places = @($top, (Split-Path $top), (Split-Path $Rom), $downloads) | Where-Object { $_ } | Select-Object -Unique
        $found = foreach ($p in $places) {
            Get-ChildItem -LiteralPath $p -Filter '*WrestleFest*Patch*' -ErrorAction SilentlyContinue | Where-Object { $_.PSIsContainer -or $_.Extension -eq '.zip' }
        }
        foreach ($f in $found) {
            $k = [Packer]::WhichPatch($f.FullName)
            if ($k -eq 'other') { $newer = $true }
            if ($k -eq 'tested') { $Patch = $f.FullName; $kind = $k; break }
            if ($k -eq 'first' -and $kind -eq 'none') { $Patch = $f.FullName; $kind = $k }
        }
    }
    while ($kind -notin 'tested', 'first') {
        if ($kind -eq 'other' -or $newer) {
            Say "Found another version of the patch. This builder works only with the v3.1.5 files from`nbefore the evening of December 31, 2026, not with 3.1.5B or anything newer or older." 'Yellow'
        } elseif ($Patch) { Say 'That file is not the WrestleFest Plus patch (MAME build).' 'Yellow' }
        if ($Test) { throw 'no usable patch' }
        $newer = $false
        Say 'Choose the patch: WrestleFest_Plus_Patch_v3.1.5.zip'
        $Patch = Pick 'Choose WrestleFest_Plus_Patch_v3.1.5.zip' 'Zip files (*.zip)|*.zip' $downloads
        $kind = [Packer]::WhichPatch($Patch)
    }
    Say "OK: $Patch" 'Green'
    if ($kind -eq 'first') { Say "This is the first v3.1.5, before it was refreshed. It works, but RetroArch may show a ROM warning,`nand for online play everybody needs the same files." 'Yellow' }
    Write-Host ''

    # 3. the package, in the same folders as on the PS4
    Say '3 of 3  Making the package (about a minute, longer on a slow computer)' 'White'
    $games = Join-Path $out 'data\games'.Replace('\', [IO.Path]::DirectorySeparatorChar)
    $cores = Join-Path $out 'data\self\retroarch\cores'.Replace('\', [IO.Path]::DirectorySeparatorChar)
    $infos = Join-Path $out 'data\retroarch\info'.Replace('\', [IO.Path]::DirectorySeparatorChar)
    foreach ($d in $games, $cores, $infos) { [void][IO.Directory]::CreateDirectory($d) }
    $clock = [Diagnostics.Stopwatch]::StartNew()
    [Packer]::Build($Rom, $Patch, (Join-Path $games 'wwfwfestp.zip'), [Action[string]] { param($t) Say "- $t ..." })
    Copy-Item -LiteralPath $self $cores -Force
    Copy-Item -LiteralPath $info $infos -Force
    Copy-Item -LiteralPath (Join-Path $here 'HOW_TO_COPY_TO_PS4.txt') $out -Force
    Write-Host ''
    Say "DONE in $([int]$clock.Elapsed.TotalSeconds) seconds. Everything was checked and is right." 'Green'
    Say "Your package is in the folder READY_FOR_PS4:`n$out`n`nThe file HOW_TO_COPY_TO_PS4 in it shows how to copy it to your PS4." 'White'
    if (-not $Test) {
        Invoke-Item -LiteralPath $out
        Start-Sleep 2
        Start-Process notepad.exe ('"' + (Join-Path $out 'HOW_TO_COPY_TO_PS4.txt') + '"')
    }
    Finish 0
}
catch {
    Write-Host ''
    Say 'It did not work:' 'Red'
    Say (Message $_) 'Red'
    Remove-Item -LiteralPath (Join-Path $out 'data\games\wwfwfestp.zip.part') -ErrorAction SilentlyContinue
    Say "`nFix that and double-click BUILD_FOR_PS4 again. Still stuck? Open an issue with a picture of this window:`nhttps://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/issues"
    Finish 1
}
