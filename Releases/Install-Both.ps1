[CmdletBinding()]
param([string]$GameDirectory, [switch]$UseBundledLoader, [switch]$RestoreKeemm4)
$ErrorActionPreference = 'Stop'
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
$tag = 'staging-27601761-r2'
switch ($exeHash) {
    '9F02CD8C62056B51927AFB3ED1F094F2FFA8D0E5589C74083D604A2231CC906C' {
        $build = '27535554'
    }
    '6161434FDF27273DC8DF018DA12A4FA0EE2C0E48658223E863AA693CC386D0C6' {
        $build = '27601761'
    }
    default { throw 'Install requires public build 27535554 or staging4 build 27601761.' }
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
$backup = "$loader.keemm4-4.1.1.bak"
$keemm4 = '3AD0BB31947B55F476C6EABCD5F6602EFF4C67BF9755DE553E7D7DF5FFC9A6E2'
$keemm4Loader412 = @(
    '6A347E93665B48F16BFAE26BA46E0CFB2F7F35E6EAA847ACC364A769122E3F79' # Official player ZIP
    '62F6C7E598644D4EC80FC8B1BBC006FEE50A61DF194917F8F6A9968BCAB6863B' # Tested local build
)
$bundled = $report.runtime.DirtyLib.'version.dll'
$current = if ([IO.File]::Exists($loader)) { (Get-FileHash -LiteralPath $loader).Hash }
if ($current -in $keemm4Loader412 -and ($UseBundledLoader -or $RestoreKeemm4)) {
    throw 'Keemm4 4.1.2 works on both branches. Run Install.cmd without loader switches to keep it.'
}
if ($UseBundledLoader -and $build -ne '27601761') { throw '-UseBundledLoader is only for staging4.' }
if ($RestoreKeemm4 -and $build -ne '27535554') { throw 'Switch to public in Steam before using -RestoreKeemm4.' }
if ($build -eq '27601761' -and $current -eq $keemm4 -and !$UseBundledLoader) {
    throw 'Keemm4 4.1.1 disables native mods on staging4. Upgrade to 4.1.2 or run Install.cmd -UseBundledLoader to back up version.dll and use the bundled loader. Keemm4 features will be unavailable.'
}
if ($RestoreKeemm4 -and $current -ne $keemm4 -and
    ($current -ne $bundled -or ![IO.File]::Exists($backup) -or (Get-FileHash -LiteralPath $backup).Hash -ne $keemm4)) {
    throw "Expected the bundled loader and an intact Keemm4 backup at $backup."
}
$switched = $false
$installed = $false

# Select the same dual-build DirtyTools in a source checkout and an offline bundle.
$toolsBuild = '27601761'
$toolsManifest = Join-Path $PSScriptRoot "verified-packages-$toolsBuild.json"
$toolsReport = Get-Content -LiteralPath $toolsManifest -Raw | ConvertFrom-Json
if ($report.build -ne $build -or $toolsReport.build -ne $toolsBuild) {
    throw 'Unexpected package manifest. Extract a fresh copy of the bundle.'
}
$work = Join-Path ([IO.Path]::GetTempPath()) "DirtyMods-$([guid]::NewGuid())"
[void][IO.Directory]::CreateDirectory($work)
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $library = if ($build -eq '27535554') { 'DirtyLib-v1-27535554-412.zip' } else { "DirtyLib-v1-$build.zip" }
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
        $expected = if ($name -eq 'DirtyTools') { $toolsReport.zip_sha256.DirtyTools } elseif ($build -eq '27535554') { $toolsReport.public_dirtylib_sha256 } else { $report.zip_sha256.DirtyLib }
        if ((Get-FileHash -LiteralPath $archive).Hash -ne $expected) {
            throw "SHA-256 mismatch for $file. Download a fresh copy from GitHub."
        }
        [IO.Compression.ZipFile]::ExtractToDirectory($archive, (Join-Path $work $name))
    }

    if ($UseBundledLoader -and $current -eq $keemm4) {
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
    if ($RestoreKeemm4 -and $current -ne $keemm4) {
        if ((Get-FileHash -LiteralPath $loader).Hash -ne $bundled -or
            (Get-FileHash -LiteralPath $backup).Hash -ne $keemm4) { throw 'Loader files changed. Restore stopped.' }
        $previous = "$loader.$([guid]::NewGuid()).tmp"
        [IO.File]::Replace($backup, $loader, $previous)
        [IO.File]::Delete($previous)
        Write-Host 'Restored Keemm4 4.1.1 for public.'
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
