[CmdletBinding()]
param([string]$GameDirectory)
$ErrorActionPreference = 'Stop'
$build = '27535554'
$release = "https://github.com/Darkwiiyou/DirtyMods/releases/download/staging-$build-r2"
$report = Get-Content -LiteralPath (Join-Path $PSScriptRoot "verified-packages-$build.json") -Raw | ConvertFrom-Json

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
foreach ($file in 'dirttown.exe', 'data.pack') {
    $path = Join-Path $game $file
    if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
        (Get-FileHash -LiteralPath $path).Hash -ne $report.game.$file) {
        throw "The combined installer requires Dirt Town build $build. Check $path."
    }
}

$work = Join-Path ([IO.Path]::GetTempPath()) "DirtyMods-$([guid]::NewGuid())"
[void][IO.Directory]::CreateDirectory($work)
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $packages = [ordered]@{ DirtyLib = "DirtyLib-v1-$build.zip"; DirtyTools = "DirtyTools-$build.zip" }
    foreach ($name in $packages.Keys) {
        $file = $packages[$name]
        $archive = Join-Path $work $file
        $local = Join-Path $PSScriptRoot $file
        if (Test-Path -LiteralPath $local -PathType Leaf) {
            Copy-Item -LiteralPath $local -Destination $archive
        } else {
            Write-Host "Downloading $file from GitHub..."
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            Invoke-WebRequest -UseBasicParsing -Uri "$release/$file" -OutFile $archive
        }
        if ((Get-FileHash -LiteralPath $archive).Hash -ne $report.zip_sha256.$name) {
            throw "SHA-256 mismatch for $file. Download a fresh copy from GitHub."
        }
        [IO.Compression.ZipFile]::ExtractToDirectory($archive, (Join-Path $work $name))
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
    Write-Host "DirtyLib and DirtyTools installed for build $build."
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force
}
