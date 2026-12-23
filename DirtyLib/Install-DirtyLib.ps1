[CmdletBinding()]
param([string]$GameDirectory)
$ErrorActionPreference='Stop'
function Find-Game {
    $steam = @(foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam') {
        $settings = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
        if ($settings.SteamPath) { $settings.SteamPath }
        if ($settings.InstallPath) { $settings.InstallPath }
    })
    $steam += Join-Path ${env:ProgramFiles(x86)} 'Steam'
    $roots = @($steam | Sort-Object -Unique)
    foreach ($root in $roots) {
        $list = Join-Path $root 'steamapps/libraryfolders.vdf'
        if (!(Test-Path -LiteralPath $list -PathType Leaf)) { continue }
        foreach ($line in Get-Content -LiteralPath $list) {
            if ($line -match '"path"\s+"([^"]+)"') { $steam += $Matches[1].Replace('\\', '\') }
        }
    }
    $found = @(foreach ($root in $steam | Sort-Object -Unique) {
        $path = [IO.Path]::GetFullPath([IO.Path]::Combine($root, 'steamapps/common/Dirt Town'))
        if ([IO.File]::Exists([IO.Path]::Combine($path, 'dirttown.exe'))) {
            $path
        }
    }) | Sort-Object -Unique
    if (@($found).Count -ne 1) { throw 'Could not select a single Dirt Town installation. In Steam choose Manage > Browse local files, then run Install.cmd -GameDirectory with that folder in quotes.' }
    return $found
}

if (!$GameDirectory) { $GameDirectory = Find-Game }
$game=(Resolve-Path -LiteralPath $GameDirectory).Path
$exe=Join-Path $game 'dirttown.exe'
$payloadRoot=$PSScriptRoot
$compatibility='mods/DirtyLib/compatibility.json'
if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'package_release.py') -PathType Leaf) {
    $payloadRoot=Join-Path $PSScriptRoot 'build/package'
    $manifestName='compatibility.json'
    $packageCommand='python package_release.py'
    $gameHash=(Get-FileHash -LiteralPath $exe).Hash
    foreach ($build in '27489676','27427751','27397682','27345207','27314317','27290801') {
        $name="compatibility-$build.json"
        $stationManifest=Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot $name) | ConvertFrom-Json
        if ($gameHash -ne $stationManifest.exe_sha256) { continue }
        $payloadRoot=Join-Path $PSScriptRoot "build/package-$build"
        $manifestName=$name
        $packageCommand+=" --station-$build"
        if ($build -in '27397682','27427751','27489676') { $packageCommand+=' --game "' + $game + '"' }
        break
    }
    $staged=Join-Path $payloadRoot $compatibility
    if (!(Test-Path -LiteralPath $staged -PathType Leaf) -or
        !(Test-Path -LiteralPath (Join-Path $payloadRoot 'release.json') -PathType Leaf) -or
        (Get-FileHash -LiteralPath $staged).Hash -ne (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $manifestName)).Hash) {
        throw "In the DirtyLib project folder, run $packageCommand. You can also run Install.cmd from the extracted release ZIP."
    }
}
$support=Get-Content -Raw -LiteralPath (Join-Path $payloadRoot $compatibility) | ConvertFrom-Json
if ((Get-FileHash -LiteralPath $exe).Hash -ne $support.exe_sha256) {throw "DirtyLib requires the executable for build $($support.build)."}
if ($support.edition -eq 'station' -and (Get-FileHash -LiteralPath (Join-Path $game 'data.pack')).Hash -ne $support.pack_sha256) {throw "DirtyLib requires the pack for build $($support.build)."}
if (Get-Process dirttown -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -eq $exe }) {throw 'Close Dirt Town before installing DirtyLib.'}
$manifest=Get-Content -Raw -LiteralPath (Join-Path $payloadRoot 'release.json') | ConvertFrom-Json
$payloads=@('version.dll','mods/DirtyLib/DirtyLib.dll','mods/DirtyLib/compatibility.json')
$names=@($manifest.PSObject.Properties.Name)
if ($names.Count -ne $payloads.Count -or @($names | Where-Object {$_ -cnotin $payloads}).Count) {
    throw 'Unexpected DirtyLib release manifest. Extract a complete matching release.'
}
$pending=@()
foreach ($file in $manifest.PSObject.Properties) {
    $src=Join-Path $payloadRoot $file.Name
    $dst=Join-Path $game $file.Name
    if ((Get-FileHash -LiteralPath $src).Hash -ne $file.Value) {throw "Package verification failed for $src."}
    if (Test-Path -LiteralPath $dst) {
        if ((Get-FileHash -LiteralPath $dst).Hash -eq $file.Value) {continue}
        if ($file.Name -eq 'version.dll') {throw "A different loader is installed at $dst."}
    }
    $pending+= [pscustomobject]@{src=$src; dst=$dst; stage="$dst.$([guid]::NewGuid()).new"; backup=$null; done=$false; hash=$file.Value}
}
try {
    foreach ($job in $pending) {
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($job.dst))
        [IO.File]::Copy($job.src,$job.stage)
        if ((Get-FileHash -LiteralPath $job.stage).Hash -ne $job.hash) {throw "Staging failed for $($job.dst)."}
    }
    foreach ($job in $pending) {
        if ([IO.File]::Exists($job.dst)) {
            $job.backup="$($job.dst).$([guid]::NewGuid()).bak"
            [IO.File]::Replace($job.stage,$job.dst,$job.backup)
        } else { [IO.File]::Move($job.stage,$job.dst) }
        $job.done=$true
    }
} catch {
    foreach ($job in $pending | Where-Object done) {
        if($job.backup) { [IO.File]::Replace($job.backup,$job.dst,$job.stage) } else { [IO.File]::Delete($job.dst) }
    }
    throw
} finally {
    foreach ($job in $pending) { if([IO.File]::Exists($job.stage)){[IO.File]::Delete($job.stage)} }
}
Write-Output "DirtyLib verified at $game\mods\DirtyLib\DirtyLib.dll"
if ($support.build -eq '27489676') {
    Write-Output "Staging3 27489676. Keep both revisions and saved-revisions under mods/DirtyLib with saves that use live imports. See VERIFICATION.md for test limits."
} elseif ($support.build -in '27397682','27427751') {
    Write-Output "Staging3 $($support.build) test build. Keep both revisions and saved-revisions under mods/DirtyLib with saves that use live imports. See VERIFICATION.md for test limits."
} elseif ($support.build -eq '27314317') {
    $drops=Join-Path $game 'mods/DirtyLib/drops'
    [void][IO.Directory]::CreateDirectory($drops)
    Write-Output "Staging 27314317. For solo testing, place trusted versioned vehicle folders in $drops with the station closed. See sdk/DROPS.md."
} elseif ($support.edition -eq 'station') {Write-Output "Build $($support.build) supports station offers, prices and shipment registration. The bundled manifest lists supported vehicle contracts. General terrain editing is unavailable."}

