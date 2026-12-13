# Shared by the 27314317 fleet installers. Windows PowerShell 5.1, no player-side Python.
function Read-DirtyFleetIni($File, $Section, $Key, $Default = '') {
    if (!(Test-Path -LiteralPath $File -PathType Leaf)) { return $Default }
    $active = $false
    foreach ($line in Get-Content -LiteralPath $File) {
        if ($line -match '^\s*\[(.+?)\]') { $active = $Matches[1] -eq $Section }
        elseif ($active -and $line -match '^\s*([^=;]+?)\s*=(.*)$' -and $Matches[1] -eq $Key) {
            return $Matches[2].Trim()
        }
    }
    return $Default
}

function Assert-DirtyFleetDirectory($Path) {
    $entry = Get-Item -Force -LiteralPath $Path
    if (!$entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected a regular directory at $Path."
    }
}

function Assert-DirtyFleetDrop($Folder, $Hashes, $Id, $Owner, $Revision) {
    Assert-DirtyFleetDirectory $Folder
    $root = (Get-Item -LiteralPath $Folder).FullName
    $expected = @($Hashes.PSObject.Properties.Name)
    $count = 0
    $size = 0
    # Enumerate actual files first. Never interpret unverified manifest keys as paths.
    $folders = [Collections.Generic.Queue[string]]::new()
    $folders.Enqueue($root)
    $entries = 0
    while ($folders.Count) {
        foreach ($file in Get-ChildItem -LiteralPath $folders.Dequeue() -Force) {
            $name = $file.FullName.Substring($root.Length + 1).Replace('\','/')
            if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Link in drop $Id at $name." }
            if ($name -cne 'ready.ini' -and $name -cne 'vehicle') {
                $entries++
                if ($entries -gt 256 -or $name -cnotmatch '^vehicle/') { throw "Invalid drop entry $name in $Id." }
            }
            if ($file.PSIsContainer) {
                if ($name -ceq 'ready.ini') { throw "Invalid marker in $Id." }
                $folders.Enqueue($file.FullName)
                continue
            }
            $count++
            if ($name -cne 'ready.ini') {
                $size += $file.Length
                if ($file.Length -gt 128MB -or $size -gt 256MB -or
                    $name -cnotmatch '^vehicle/.+\.(toml|mesh|jpg|png|luau|coarse|wav)$') {
                    throw "Unsupported drop file $name in $Id."
                }
            }
            if ($name -cnotin $expected -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne $Hashes.$name) {
                throw "Conflicting or damaged $Id file $name in $Folder. Keep the original revision."
            }
        }
    }
    if ($count -ne $expected.Count -or 'ready.ini' -cnotin $expected -or 'vehicle/mod.toml' -cnotin $expected) {
        throw "Incomplete drop $Id in $Folder."
    }
    $ini = Join-Path $root 'ready.ini'
    if ((Read-DirtyFleetIni $ini Vehicle Owner) -cne $Owner -or
        (Read-DirtyFleetIni $ini Vehicle Revision) -cne "$Revision" -or
        (Read-DirtyFleetIni $ini Vehicle Price) -cnotmatch '^[0-9]{1,9}$' -or
        (Read-DirtyFleetIni $ini Vehicle Title) -cnotmatch '^[ -~]{1,80}$') {
        throw "Invalid $Id owner, revision, price or title."
    }
    # The fleet builder emits a canonical one-item format-2 manifest.
    $mod = Get-Content -LiteralPath (Join-Path $root 'vehicle/mod.toml') -Raw
    $ids = [regex]::Matches($mod, '(?m)^\s*id\s*=\s*"([^"]+)"\s*$')
    if ($mod -cnotmatch '(?m)^\s*format\s*=\s*2\s*$' -or
        [regex]::Matches($mod,'(?m)^\s*\[\[item\]\]\s*$').Count -ne 1 -or
        $ids.Count -ne 2 -or $ids[0].Groups[1].Value -cne $Id -or $ids[1].Groups[1].Value -cne $Id -or
        $mod -cnotmatch '(?m)^\s*file\s*=\s*"([^"/\\]+\.toml)"\s*$' -or "vehicle/$($Matches[1])" -cnotin $expected) {
        throw "Expected one format-2 item matching $Id."
    }
}

function Test-DirtyFleetSupport($Support, $Target, $Contracts) {
    if ($Support.abi -ne 1 -or $Support.build -ne '27314317' -or
        $Support.exe_sha256 -ne $Target.exe_sha256 -or $Support.pack_sha256 -ne $Target.pack_sha256 -or
        [int]$Support.fleet_revision -lt 1) { return $false }
    foreach ($name in 'station-offers','station-prices','station-shipments') {
        if ($name -cnotin $Support.capabilities) { return $false }
    }
    foreach ($name in $Contracts) {
        if ($name -cnotin $Support.client_contracts) { return $false }
    }
    return $true
}

function Initialize-DirtyFleet {
    [CmdletBinding(DefaultParameterSetName='Startup')]
    param(
        [Parameter(Mandatory)][string]$GameDirectory,
        [Parameter(Mandatory)][string]$Client,
        [string[]]$Contracts = @(),
        [Parameter(Mandatory,ParameterSetName='Startup')][string]$StartupReason,
        [Parameter(Mandatory,ParameterSetName='Drop')][string]$DropDirectory,
        [Parameter(Mandatory,ParameterSetName='Drop')]$DropHashes,
        [Parameter(Mandatory,ParameterSetName='Drop')][string]$ItemId,
        [Parameter(Mandatory,ParameterSetName='Drop')][string]$Owner,
        [Parameter(Mandatory,ParameterSetName='Drop')][ValidateRange(1,999999999)][int]$Revision
    )
    $ErrorActionPreference = 'Stop'
    $game = (Resolve-Path -LiteralPath $GameDirectory).Path
    $exe = Join-Path $game 'dirttown.exe'
    $homeDir = Join-Path $game 'mods/DirtyLib'
    $payload = $PSScriptRoot
    if (!(Test-Path -LiteralPath (Join-Path $payload 'release.json') -PathType Leaf)) {
        $payload = Join-Path $PSScriptRoot 'build/package-27314317'
    }
    $receipt = Get-Content -Raw -LiteralPath (Join-Path $payload 'release.json') | ConvertFrom-Json
    $relative = 'mods/DirtyLib/compatibility.json'
    $manifest = Join-Path $payload $relative
    if ((Get-FileHash -LiteralPath $manifest).Hash -ne $receipt.$relative) { throw 'Damaged DirtyLib compatibility manifest.' }
    $target = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json
    if ((Get-FileHash -LiteralPath $exe).Hash -ne $target.exe_sha256 -or
        (Get-FileHash -LiteralPath (Join-Path $game 'data.pack')).Hash -ne $target.pack_sha256) {
        throw "$Client requires the matching 27314317 executable and data.pack."
    }
    $processes = @(Get-Process -Name dirttown -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -eq $exe })
    $live = $processes.Count -gt 0
    if ($live -and $StartupReason) { throw "Restart required. Close Dirt Town before installing $Client. $StartupReason" }
    $Contracts += @('capability-status-v1','station-reconcile-v1')
    if ($DropDirectory) {
        $Contracts += @('vehicle-drop-v1','runtime-import-v1','live-definition-update-v1','versioned-item-id-v1')
    }
    if (!(Test-DirtyFleetSupport $target $target $Contracts)) { throw "Bundled DirtyLib lacks required $Client contracts ($Contracts)." }
    foreach ($folder in @((Join-Path $game 'mods'),$homeDir)) {
        if (Test-Path -LiteralPath $folder) { Assert-DirtyFleetDirectory $folder }
    }
    $installed = Join-Path $game $relative
    $support = $null
    if (Test-Path -LiteralPath $installed -PathType Leaf) {
        $support = Get-Content -Raw -LiteralPath $installed | ConvertFrom-Json
    }
    $dll = Join-Path $homeDir 'DirtyLib.dll'
    $loader = Join-Path $game 'version.dll'
    $newer = $support.build -eq $target.build -and [int]$support.fleet_revision -gt [int]$target.fleet_revision
    $usable = (Test-DirtyFleetSupport $support $target $Contracts) -and
        (Test-Path -LiteralPath $loader -PathType Leaf) -and (Get-FileHash -LiteralPath $loader).Hash -eq $receipt.'version.dll' -and
        (Test-Path -LiteralPath $dll -PathType Leaf) -and
        ($newer -or (Get-FileHash -LiteralPath $dll).Hash -eq $receipt.'mods/DirtyLib/DirtyLib.dll')
    if (!$usable -and $newer) { throw "Newer DirtyLib found. Repair that runtime with $Client support before installing." }
    if ($live -and !$usable) { throw "Restart required. Close Dirt Town to install the matching DirtyLib for $Client." }

    if ($DropDirectory) {
        if ($ItemId.Length -gt 64 -or $ItemId -cnotmatch "^([a-z0-9][a-z0-9_]*)_r$Revision$") { throw "Invalid revision ID $ItemId." }
        $series = $Matches[1]
        if ((Read-DirtyFleetIni (Join-Path $homeDir 'DirtyLib.ini') DirtyLib VehicleDrops '1') -ne '1') {
            throw 'Restart required. Enable VehicleDrops=1 in [DirtyLib] before launching Dirt Town. Disabled drops also disable replay.'
        }
        if ($live) {
            if ($processes.Count -ne 1 -or !$processes[0].Path) { throw 'Close Dirt Town. Could not identify one running installation.' }
            $signal = $null
            try {
                $signal = [Threading.EventWaitHandle]::OpenExisting("Local\DirtyLib.VehicleDrops.v1.$($processes[0].Id)")
                if (!$signal.WaitOne(0)) { throw 'Inactive importer.' }
            } catch { throw 'Restart required. No active DirtyLib drop service in this game. Check VehicleDrops and restart.' }
            finally { if ($signal) { $signal.Dispose() } }
        }
        Assert-DirtyFleetDrop $DropDirectory $DropHashes $ItemId $Owner $Revision
        $present = $null
        foreach ($kind in 'drops','revisions') {
            $folder = Join-Path $homeDir $kind
            if (!(Test-Path -LiteralPath $folder)) { continue }
            Assert-DirtyFleetDirectory $folder
            foreach ($entry in Get-ChildItem -LiteralPath $folder -Force) {
                if ($entry.Name -notmatch "^$($series)_r[0-9]+$") { continue }
                Assert-DirtyFleetDirectory $entry.FullName
                $marker = Join-Path $entry.FullName 'ready.ini'
                if ($entry.Name -eq $ItemId) {
                    Assert-DirtyFleetDrop $entry.FullName $DropHashes $ItemId $Owner $Revision
                    $present = $kind
                } elseif (Test-Path -LiteralPath $marker -PathType Leaf) {
                    $prior = Read-DirtyFleetIni $marker Vehicle Owner
                    if ($prior -cne $Owner) { throw "Conflicting owner '$prior' for $($entry.Name). Expected $Owner." }
                }
            }
        }
    }
    if (!$usable) {
        & (Join-Path $PSScriptRoot 'Install-DirtyLib.ps1') -GameDirectory $game | Out-Host
    }
    if (!$DropDirectory) { return 'Closed' }
    $inbox = Join-Path $homeDir 'drops'
    if (!$present) {
        [void][IO.Directory]::CreateDirectory($inbox)
        $stage = Join-Path $homeDir ('.submit-' + [guid]::NewGuid())
        try {
            [void][IO.Directory]::CreateDirectory($stage)
            foreach ($name in $DropHashes.PSObject.Properties.Name) {
                $dest = Join-Path $stage $name
                [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
                [IO.File]::Copy((Join-Path $DropDirectory $name),$dest)
            }
            Assert-DirtyFleetDrop $stage $DropHashes $ItemId $Owner $Revision
            [IO.Directory]::Move($stage,(Join-Path $inbox $ItemId))
        } finally {
            if ([IO.Directory]::Exists($stage)) { [IO.Directory]::Delete($stage,$true) }
        }
    }
    if ($present -eq 'revisions') { Write-Host "Already installed. Retained identical $ItemId." }
    else { Write-Host "Submitted $ItemId. Close the station and check $homeDir\DirtyLib.log for publication before ordering." }
    if ($live) { return 'Live' }
    return 'Closed'
}
