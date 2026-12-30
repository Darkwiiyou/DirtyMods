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
    $manifestName=$null
    $packageCommand='python package_release.py'
    $gameHash=(Get-FileHash -LiteralPath $exe).Hash
    foreach ($build in '27700264','27535554') {
        $name="compatibility-$build.json"
        $stationManifest=Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot $name) | ConvertFrom-Json
        if ($gameHash -ne $stationManifest.exe_sha256) { continue }
        $payloadRoot=Join-Path $PSScriptRoot "build/package-$build"
        $manifestName=$name
        $packageCommand+=" --station-$build"
        $packageCommand+=' --game "' + $game + '"'
        break
    }
    if (!$manifestName) {throw "DirtyLib supports only public 27535554 and staging5 27700264."}
    $staged=Join-Path $payloadRoot $compatibility
    if (!(Test-Path -LiteralPath $staged -PathType Leaf) -or
        !(Test-Path -LiteralPath (Join-Path $payloadRoot 'release.json') -PathType Leaf) -or
        (Get-FileHash -LiteralPath $staged).Hash -ne (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $manifestName)).Hash) {
        throw "In the DirtyLib project folder, run $packageCommand. You can also run Install.cmd from the extracted release ZIP."
    }
}
$support=Get-Content -Raw -LiteralPath (Join-Path $payloadRoot $compatibility) | ConvertFrom-Json
if ($support.build -notin '27535554','27700264') {throw "Unsupported DirtyLib package."}
if ((Get-FileHash -LiteralPath $exe).Hash -ne $support.exe_sha256) {throw "DirtyLib requires the executable for build $($support.build)."}
if ($support.edition -eq 'station' -and (Get-FileHash -LiteralPath (Join-Path $game 'data.pack')).Hash -ne $support.pack_sha256) {throw "DirtyLib requires the pack for build $($support.build)."}
if (Get-Process dirttown -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -eq $exe }) {throw 'Close Dirt Town before installing DirtyLib.'}
$manifest=Get-Content -Raw -LiteralPath (Join-Path $payloadRoot 'release.json') | ConvertFrom-Json
$payloads=@('version.dll','mods/DirtyLib/DirtyLib.dll','mods/DirtyLib/compatibility.json')
$names=@($manifest.PSObject.Properties.Name)
if ($names.Count -ne $payloads.Count -or @($names | Where-Object {$_ -cnotin $payloads}).Count) {
    throw 'Unexpected DirtyLib release manifest. Extract a complete matching release.'
}
$keemm4Loader411 = '3AD0BB31947B55F476C6EABCD5F6602EFF4C67BF9755DE553E7D7DF5FFC9A6E2'
$keemm4Loader413 = '8644110B2C2BF70017FF7FBDC14AA35725B72333F4FE1A57089BB5D1DDF0A838'
$keemm4Loader414 = '654B66434C0940D0836647F8587C039E4A313E0E0385AC08BA9A03B46E0DF013'
$keemm4Loader415 = '01BCFCFB88D78CC31D1475C15A22CD53EB5E81F54529A2A7084EA00EE38C3566'
$keemm4Loader416 = '98334F748CA38A4102EDB6007FE7D9FCF5E5FB186D70A57C5DD101ED1E802ED9'
$keemm4Loader418 = 'F457B26010B018E78F28ADAEC5754358DC835CCE8B1FC2AE4BE694BD25EA9303'
$keemm4Loader417 = '90115D0D75CC6F46056D542453B0D03FA08B2D05C9FC9C0CB5353668B6A1C473'
$keemm4Loader412 = @(
    '6A347E93665B48F16BFAE26BA46E0CFB2F7F35E6EAA847ACC364A769122E3F79' # Official player ZIP
    '62F6C7E598644D4EC80FC8B1BBC006FEE50A61DF194917F8F6A9968BCAB6863B' # Tested local build
)
$pending=@()
foreach ($file in $manifest.PSObject.Properties) {
    $src=Join-Path $payloadRoot $file.Name
    $dst=Join-Path $game $file.Name
    if ((Get-FileHash -LiteralPath $src).Hash -ne $file.Value) {throw "Package verification failed for $src."}
    if (Test-Path -LiteralPath $dst) {
        $current = (Get-FileHash -LiteralPath $dst).Hash
        if ($current -eq $file.Value) {continue}
        if ($file.Name -eq 'version.dll') {
            if ($current -in $keemm4Loader417,$keemm4Loader418) {
                $version = if ($current -eq $keemm4Loader418) { '4.1.8' } else { '4.1.7' }
                Write-Output "Keeping Keemm4 $version at $dst."
                continue
            }
            if ($support.build -eq '27700264') {
                throw 'Build 27700264 requires Keemm4 4.1.7, 4.1.8 or the bundled version.dll. For Keemm4 4.1.1 through 4.1.6, close the game and run the combined Install.cmd -UseBundledLoader to back up the loader and switch. Other loaders must be preserved manually.'
            }
            if ($current -in $keemm4Loader415,$keemm4Loader416) {
                $version = if ($current -eq $keemm4Loader416) { '4.1.6' } else { '4.1.5' }
                Write-Output "Keeping Keemm4 $version at $dst."
                continue
            }
            if ($current -eq $keemm4Loader414) {
                Write-Output "Keeping Keemm4 4.1.4 at $dst."
                continue
            }
            if ($current -eq $keemm4Loader413) {
                Write-Output "Keeping Keemm4 4.1.3 at $dst."
                continue
            }
            if ($current -in $keemm4Loader412) {
                Write-Output "Keeping Keemm4's Dirt Town Mod Loader 4.1.2 at $dst."
                continue
            }
            if ($current -ne $keemm4Loader411) {throw "Unrecognized loader at $dst (SHA-256 $current). No files were changed."}
            Write-Output "Keeping Keemm4's Dirt Town Mod Loader 4.1.1 at $dst."
            continue
        }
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
            if ($job.dst -eq (Join-Path $game 'version.dll')) {throw 'A loader appeared during installation. Run Install.cmd again.'}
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
Write-Output "Dirt Town $($support.build) ($($support.branch)). Keep both revisions and saved-revisions under mods/DirtyLib with saves that use live imports. See VERIFICATION.md for test limits."
