[CmdletBinding()]
param([string]$GameDirectory, [switch]$UseBundledLoader, [switch]$RestoreKeemm4)
$ErrorActionPreference = 'Stop'
if ($UseBundledLoader -and $RestoreKeemm4) { throw 'Choose only one loader switch.' }
function Find-Game {
    $steam = @(
        foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam') {
            $settings = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
            if ($settings.SteamPath) { $settings.SteamPath }
            if ($settings.InstallPath) { $settings.InstallPath }
        }
        Join-Path ${env:ProgramFiles(x86)} 'Steam'
    )
    foreach ($root in ($steam | Sort-Object -Unique)) {
        $list = Join-Path $root 'steamapps/libraryfolders.vdf'
        if (!(Test-Path -LiteralPath $list -PathType Leaf)) { continue }
        foreach ($line in Get-Content -LiteralPath $list) {
            if ($line -match '"path"\s+"([^"]+)"') { $steam += $Matches[1].Replace('\\', '\') }
        }
    }
    $found = @(foreach ($root in $steam) {
        $path = [IO.Path]::GetFullPath([IO.Path]::Combine($root, 'steamapps/common/Dirt Town'))
        if ([IO.File]::Exists([IO.Path]::Combine($path, 'dirttown.exe'))) { $path }
    }) | Sort-Object -Unique
    if (@($found).Count -ne 1) {
        throw 'Could not select one Steam installation. Run Install.cmd -GameDirectory "path to Dirt Town".'
    }
    return $found
}

if (!$GameDirectory) { $GameDirectory = Find-Game }
$game = (Resolve-Path -LiteralPath $GameDirectory).ProviderPath
$exeHash = (Get-FileHash -LiteralPath (Join-Path $game 'dirttown.exe')).Hash
switch ($exeHash) {
    'E657244CD510D797DBB0F9DCE853051FDBB509ECB1F228BE1060A4D8A7B14DCC' {
        $build = '27700264'
    }
    'D5D5657287BD2B4AF0D50043383CDAE79B471DFB2A3B7A1C868B30AB93712AE8' {
        $build = '27678834'
    }
    '9F02CD8C62056B51927AFB3ED1F094F2FFA8D0E5589C74083D604A2231CC906C' {
        $build = '27535554'
    }
    'D89A27086E3216095316DE691B247A2F03C538CCD04F6EC7AAA48A646BDB8876' {
        $build = '27634278'
    }
    default { throw 'Install requires public build 27535554, staging4 build 27634278 or staging5 build 27700264 or 27678834.' }
}
$release = "https://github.com/Darkwiiyou/DirtyMods/releases/download"
$manifest = Join-Path $PSScriptRoot "verified-packages-$build.json"
if (!(Test-Path -LiteralPath $manifest -PathType Leaf)) {
    throw "This bundle does not include build $build. Use the matching DirtyMods bundle."
}
$report = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
foreach ($file in 'dirttown.exe', 'data.pack') {
    $path = Join-Path $game $file
    if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
        (Get-FileHash -LiteralPath $path).Hash -ne $report.game.$file) {
        throw "The combined installer requires Dirt Town build $build. Check $path."
    }
}

$loader = Join-Path $game 'version.dll'
$keemm4Loader411 = '3AD0BB31947B55F476C6EABCD5F6602EFF4C67BF9755DE553E7D7DF5FFC9A6E2'
$keemm4Loader413 = '8644110B2C2BF70017FF7FBDC14AA35725B72333F4FE1A57089BB5D1DDF0A838'
$keemm4Loader412 = @(
    '6A347E93665B48F16BFAE26BA46E0CFB2F7F35E6EAA847ACC364A769122E3F79' # Official player ZIP
    '62F6C7E598644D4EC80FC8B1BBC006FEE50A61DF194917F8F6A9968BCAB6863B' # Tested local build
)
$bundled = $report.runtime.DirtyLib.'version.dll'
$current = if ([IO.File]::Exists($loader)) { (Get-FileHash -LiteralPath $loader).Hash }
$keemm4Loader414 = '654B66434C0940D0836647F8587C039E4A313E0E0385AC08BA9A03B46E0DF013'
$keemm4Loader415 = '01BCFCFB88D78CC31D1475C15A22CD53EB5E81F54529A2A7084EA00EE38C3566'
$keemm4Loader416 = '98334F748CA38A4102EDB6007FE7D9FCF5E5FB186D70A57C5DD101ED1E802ED9'
$keemm4Loader417 = '90115D0D75CC6F46056D542453B0D03FA08B2D05C9FC9C0CB5353668B6A1C473'
$known = @{
    '4.1.1' = @($keemm4Loader411)
    '4.1.2' = $keemm4Loader412
    '4.1.3' = @($keemm4Loader413)
    '4.1.4' = @($keemm4Loader414)
    '4.1.5' = @($keemm4Loader415)
    '4.1.6' = @($keemm4Loader416)
    '4.1.7' = @($keemm4Loader417)
}
$version = $known.Keys | Where-Object { $current -in $known[$_] }
$needsSwitch = $version -and (($build -eq '27700264' -and $version -ne '4.1.7') -or ($build -eq '27678834' -and $version -notin '4.1.5','4.1.6','4.1.7') -or
    ($build -eq '27634278' -and $version -in '4.1.1','4.1.2'))
if ($version -and !$needsSwitch -and ($UseBundledLoader -or $RestoreKeemm4)) {
    throw "Keemm4 $version already works on this build. Run Install.cmd without loader switches."
}
if ($UseBundledLoader -and $build -eq '27535554') { throw '-UseBundledLoader is only for staging.' }
if ($RestoreKeemm4 -and $build -ne '27535554') { throw 'Switch to public in Steam before using -RestoreKeemm4.' }
if ($needsSwitch -and !$UseBundledLoader) {
    if ($build -eq '27700264') {
        throw "Keemm4 $version does not support this build. Close Dirt Town and install Keemm4 4.1.7 or run Install.cmd -UseBundledLoader to back up version.dll and switch. Keemm4 features will be unavailable."
    }
    throw "Keemm4 $version skips native mods on build $build. Close Dirt Town and install Keemm4 4.1.6 first or run Install.cmd -UseBundledLoader to back up version.dll and switch loaders. Keemm4 features will be unavailable."
}
if ($RestoreKeemm4 -or ($UseBundledLoader -and $needsSwitch)) {
    $backups = @($known.Keys | Where-Object { [IO.File]::Exists("$loader.keemm4-$_.bak") })
    if ($RestoreKeemm4) {
        if ($current -ne $bundled -or $backups.Count -ne 1) {
            throw 'Expected the bundled loader and exactly one Keemm4 backup beside version.dll.'
        }
        $version = $backups[0]
    } elseif ($backups.Count) {
        throw 'A Keemm4 backup already exists beside version.dll. Preserve it before switching again.'
    }
    $backup = "$loader.keemm4-$version.bak"
    $keemm4 = if ($RestoreKeemm4) { (Get-FileHash -LiteralPath $backup).Hash } else { $current }
    if ($keemm4 -notin $known[$version]) { throw "Unrecognized backup at $backup." }
}
$switched = $false
$installed = $false

# Select the same DirtyTools package in a source checkout and an offline bundle.
$toolsBuild = if ($build -eq '27678834') { '27678834' } else { '27700264' }
$tag = if ($toolsBuild -eq '27678834') { 'staging-27678834-r2' } else { 'staging-27700264-r2' }
$toolsManifest = Join-Path $PSScriptRoot "verified-packages-$toolsBuild.json"
$toolsReport = Get-Content -LiteralPath $toolsManifest -Raw | ConvertFrom-Json
if ($report.build -ne $build -or $toolsReport.build -ne $toolsBuild) {
    throw 'Unexpected package manifest. Extract a fresh copy of the bundle.'
}
$library = "DirtyLib-v1-$build.zip"
$libraryHash = $report.zip_sha256.DirtyLib
if ($build -ne $toolsBuild) {
    $library = "DirtyLib-v1-$build-417.zip"
    $other = $toolsReport.other_libraries.$build
    if (!$other.runtime -or !$other.sha256) { throw "Missing DirtyLib package for $build." }
    $report.runtime.DirtyLib = $other.runtime
    $libraryHash = $other.sha256
}
$work = Join-Path ([IO.Path]::GetTempPath()) "DirtyMods-$([guid]::NewGuid())"
[void][IO.Directory]::CreateDirectory($work)
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $packages = [ordered]@{ DirtyLib = $library; DirtyTools = "DirtyTools-$toolsBuild.zip" }
    foreach ($name in $packages.Keys) {
        $file = $packages[$name]
        $archive = Join-Path $work $file
        $local = Join-Path $PSScriptRoot $file
        if (Test-Path -LiteralPath $local -PathType Leaf) {
            Copy-Item -LiteralPath $local -Destination $archive
        } else {
            Write-Host "Downloading $file from GitHub..."
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -UseBasicParsing -Uri "$release/$tag/$file" -OutFile $archive
        }
        $expected = if ($name -eq 'DirtyTools') { $toolsReport.zip_sha256.DirtyTools } else { $libraryHash }
        if ((Get-FileHash -LiteralPath $archive).Hash -ne $expected) {
            throw "SHA-256 mismatch for $file. Download a fresh copy from GitHub."
        }
        [IO.Compression.ZipFile]::ExtractToDirectory($archive, (Join-Path $work $name))
    }

    if ($UseBundledLoader -and $needsSwitch) {
        $exe = Join-Path $game 'dirttown.exe'
        if (Get-Process dirttown -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -eq $exe }) {
            throw 'Close Dirt Town before switching loaders.'
        }
        if ((Get-FileHash -LiteralPath $loader).Hash -ne $keemm4) { throw 'version.dll changed. Run the installer again.' }
        # Move never overwrites an existing backup. DirtyLib supplies the verified replacement.
        [IO.File]::Move($loader, $backup)
        $switched = $true
        Write-Host "Keemm4 saved to $backup. After switching to public, run Install.cmd -RestoreKeemm4."
    }

    # Both packages are verified before either runs. Each installer handles its own
    # failures. Save the first install's targets in case the second one fails.
    $before = @{}
    foreach ($file in 'version.dll', 'mods/DirtyLib/DirtyLib.dll', 'mods/DirtyLib/compatibility.json') {
        $path = Join-Path $game $file
        # DirtyLib never replaces an existing loader, so rollback must leave it alone.
        if (![IO.File]::Exists($path)) {
            $before[$file] = $null
        } elseif ($file -ne 'version.dll' -and (Get-FileHash -LiteralPath $path).Hash -ne $report.runtime.DirtyLib.$file) {
            $before[$file] = Join-Path $work ([IO.Path]::GetFileName($path))
            [IO.File]::Copy($path, $before[$file])
        }
    }
    & "$work\DirtyLib\Install-DirtyLib.ps1" -GameDirectory $game
    try {
        & "$work\DirtyTools\Install-DirtyTools.ps1" -GameDirectory $game
    } catch {
        Write-Warning 'DirtyTools failed. Restoring the previous DirtyLib files.'
        foreach ($file in $before.Keys) {
            $path = Join-Path $game $file
            $expected = $report.runtime.DirtyLib.$file
            if (![IO.File]::Exists($path) -or (Get-FileHash -LiteralPath $path).Hash -ne $expected) {
                Write-Warning "File changed during installation. Check $path manually."
                continue
            }
            if ($before[$file]) {
                [IO.File]::Copy($before[$file], $path, $true)
            } else {
                [IO.File]::Delete($path)
            }
        }
        throw
    }
    if ($RestoreKeemm4) {
        if ((Get-FileHash -LiteralPath $loader).Hash -ne $bundled -or
            (Get-FileHash -LiteralPath $backup).Hash -ne $keemm4) { throw 'Loader files changed. Restore stopped.' }
        $previous = "$loader.$([guid]::NewGuid()).tmp"
        [IO.File]::Replace($backup, $loader, $previous)
        [IO.File]::Delete($previous)
        Write-Host 'Restored Keemm4 for public.'
    }
    $installed = $true
    Write-Host "DirtyLib and DirtyTools installed for build $build."
} finally {
    if ($switched -and !$installed) {
        if (![IO.File]::Exists($loader)) { [IO.File]::Move($backup,$loader) }
        else { Write-Warning "Loader changed. Keemm4 remains at $backup." }
    }
    Remove-Item -LiteralPath $work -Recurse -Force
}
