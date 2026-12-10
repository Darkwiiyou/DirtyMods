[CmdletBinding()]
param([string]$GameDirectory)

$ErrorActionPreference = 'Stop'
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
$root = (Resolve-Path -LiteralPath $GameDirectory).Path
$exe = Join-Path $root 'dirttown.exe'
$supportedGameHashes = @(
    'BDE071012DC9FD1DFF41EBF5CC85C10862AA9F9600DB3478D3D045487915F16F' # 27267753
    '180D7EC06FF178C2AE2ADBF7DEE3D6D5CFC2D6E60701E0561C5132AE6148423E' # 27236198
)
$gameHash = (Get-FileHash -LiteralPath $exe).Hash
if ($gameHash -eq '669F09A3627B38E7CA06119B6F39A6220142EA0DD7D417CF2765D531291C73E1') {
    throw 'Steam staging 27290801 detected. DirtyTools gameplay features are unavailable on this build. DirtyLib station services are available as a separate download.'
}
if ($gameHash -notin $supportedGameHashes) {
    throw 'This DirtyTools release supports Steam staging builds 27267753 and 27236198. The game executable differs.'
}
if (Get-Process -Name dirttown -ErrorAction SilentlyContinue | Where-Object { !$_.Path -or $_.Path -eq $exe }) {
    throw 'Close Dirt Town and run the installer again.'
}
$mod = 'mods\DirtyTools\DirtyTools.dll'
$priorModHash = '559ACADB5056EF493945ABC00543896D61DAA9903149381665CE4DFFD6ED9367', 'F01D94FC19BCC644C64FB242EA0EEF8C67E563E5F40D5923BD7190DD38064BD2', '4181F7D2ACC842F9DB9BC21BD9CACB1EB8D963834AA528A8B5109BC9FC94B6BC', '59F72E50A8F6CC50A46EE3620C6E03DFAB6E43F0A4A5248BC2E305B9CA4E9EF5'
$priorModHash += '4E0501563A63AEC0FB21D21EA676953608DD7F9F133B88C0AF9295C427C5F24A'
$priorModHash += 'B0695065EF7DEA810398930ECF96BC7886053D462D7078E3B8E02A47B2BE8AF6'
$priorModHash += 'B0829512DF3A75A4AD9D80833FD9578DF4B71CBA165739C6886921E20DDAEE34'
$priorModHash += '078A1D5D45F52B0360CA9FBEBD2275C1ABEDFBCDCB3DCFDE53BABFC49F20D97C'
$priorModHash += '98A326D79A00FEF11E71F045A1D2E5A448BA3BA5D51ABEEFE0C66F96723928B4'
$priorModHash += '54E7D78CDAEF9F947178AC1E9E30D3ED01C69EAEF3E970877D1A0EBE3DDE4B0E'
$relativeFiles = @('version.dll', $mod, 'mods\DirtyTools\catalogues\expanded.toml',
    'mods\DirtyTools\catalogues\free.toml','mods\DirtyTools\catalogues\expanded-free.toml')
$priorModHash += '25D080298C10EEB529A1980A904C457C51749D12857142AAA7583DF313F28B2C'
# The calculator-only 27212622 build is also an existing DirtyTools install.
$priorModHash += '23557B54AEC7BEE64028B33AB4DB62BF2E61128A8852483F7625A7CD5426A8ED'
$priorModHash += '89B0D649623C773672434DBD3CF3022CBDFB967683794D5B4667FAFEFD5D750F'
$priorModHash += 'FA07DADB984C932823D0AB34F10D717BFC42F17D5DB7DE606653744D2D91F870'
$priorModHash += 'BB5FADB6918E76A9495FC594BEC144FC1A3F12C0B13D196096DD784A486267B9'
$priorModHash += '5E544859B0E4E23DC5D8E277BD40B3DED6F24DA4A1146FD787E35858331F8B45'
$priorModHash += '51f78602baf37be3debe4abd4384ffaf1bd06ba720888648d9572dc263d956bb'
$priorModHash += 'B08EA4ABF8DAEF69E33480E4F3926AEDC6FB594114417DF3836F6BB8E0002B67'
$priorModHash += '4AEE5C33B1F3AD9643D0B4658B66AA6870BA3748D36D5670ADCE49A6380C6BC9'
$priorModHash += 'F066843391FF1D45A10CF8D7B5B369DA1F5633B3E02D08C2E647FACAF62B55A7'
$priorModHash += 'C89715D24240B56CFB58E0A525E8E518210CF4555488D64AD3BB4755932A7A25'
$priorModHash += '1527228BD5719BFB26A6C280C5B2EA919495E8728F6FD209BD560D356378B4EF'
$priorModHash += 'B6C2E1E4372ED367AC3C46F43BE97BA335C0D8D06565DF8D8CF29B18408E67C5'
$priorModHash += '3E27ABFA72543C50D026A6E8F4AFE4A6CFD66847AD5240102433F430220F3031'
$catalogues = 'mods\DirtyTools\catalogues'
$priorModHash += 'A7B2C0B30C7E929194DA1D3F08F4A91442CC541E2BCF975FF1FA8DDFA950CB64'
$priorModHash += 'AC4F9EF8F12C89A0CBCD868C507AD3DE74FC6A6523BC6BCB50CC68D775754DB4'
$oldFree = 'E64FD1FA92AD836ED044B6D22D2FB881AC65738EF99747B946D4A53D9B4681A9'
$oldExpandedFree = '1072B88E3AAF3582C6BC8CE97071626A476FE4C172669B85091573EBDE7ECEBB'
# Last DLL shipped in the combined project's 27267753 release.
$priorModHash += '055B2D5C9136AF30AAFEA6D8CABA93D0D80F7DE995855DB0AE6F41081B6738FE'
$priorModHash += '6A86AF1F72E3F8AD5DFE49A1EFEB0B56A10767AA88FAF41CC64719F5C5FEBAB4'
# Matching release from the other DirtyTools distribution.
$priorModHash += '5CECC7B210145D25C7873C811BA2760124B4C569137DF7401BD14357F579FDB4'
$priorModHash += 'B86E313F4DE574BAFA593AAF21D9104B322D5FE2EB7B1A3176469CDDDAE2FCD1'
$priorModHash += '19333DE5E4CBB391D30738B4363F210AC6C00F1B5B566203BA93D52948BA068B'
$priorModHash += 'BB445632C9F2B09F5110A047C5023D44778A2A9D9269996F08B1205A18B84C0D'
$priorModHash += 'E56781278ACCAAE2FCB22C88D38380717CB4ED8EC6DCD4D3C401EE42D6F84A63'
$priorModHash += '624A911243F7FAE326F71EC1EC2622681E0FD587F91978EBCD1A94451EBA32B7' # public r6
$allowed = @{ $mod = $priorModHash }
$allowed["$catalogues\free.toml"] = @($oldFree)
$allowed["$catalogues\expanded-free.toml"] = @($oldExpandedFree)
$oldProfiles = @{
    '0ed546e9a082551c70b35f28ef5c33876a125cdfaace0dcc8ca70fb6930b2d2e' = 'free.toml'
    'b5e68e67b6a7ee838586a8a68d8ea2a02fc4ee4ef30f175e52789109d696dc17' = 'expanded-free.toml'
    '3bcd53ac81eca4a4b545c7351519261cce18758161717febb06b0282d7b5e27a' = 'expanded.toml'
    $oldFree = 'free.toml'
    $oldExpandedFree = 'expanded-free.toml'
}
foreach ($entry in $oldProfiles.GetEnumerator()) {
    $key="$catalogues\$($entry.Value)"
    $allowed[$key]=@($allowed[$key]) + $entry.Key
}
$sources = @{}
foreach ($relative in $relativeFiles) { $sources[$relative] = Join-Path $PSScriptRoot $relative }
$manifestPath = Join-Path $PSScriptRoot 'release.json'
if (!(Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
    throw 'Extract the complete DirtyTools release ZIP, then run Install.cmd from that folder.'
}
$manifest = Get-Content -Raw -LiteralPath $manifestPath | ConvertFrom-Json
if (@($manifest.PSObject.Properties).Count -ne $relativeFiles.Count) { throw 'Unexpected DirtyTools release manifest.' }
foreach ($relative in $relativeFiles) {
    $name = $relative.Replace('\', '/')
    if ((Get-FileHash -LiteralPath $sources[$relative]).Hash -ne $manifest.$name) {
        throw "Package verification failed for $name. Extract a fresh copy of the release ZIP."
    }
}
# Only an exact previously shipped profile qualifies for migration. Preserve a custom active catalogue.
$active = 'mods\DirtyTools\override\shop.toml'
$activePath = Join-Path $root $active
if (Test-Path -LiteralPath $activePath) {
    $activeHash = (Get-FileHash -LiteralPath $activePath).Hash
    if ($oldProfiles.ContainsKey($activeHash)) {
        $name = $oldProfiles[$activeHash]
        $sources[$active] = $sources["$catalogues\$name"]
        $allowed[$active] = @($activeHash)
        $relativeFiles += $active
    }
}
foreach ($relative in $relativeFiles) {
    $target = Join-Path $root $relative
    $hash = (Get-FileHash -LiteralPath $sources[$relative]).Hash
    if (!(Test-Path -LiteralPath $target)) { continue }
    $current = (Get-FileHash -LiteralPath $target).Hash
    if ($current -ne $hash -and $current -notin $allowed[$relative]) {
        throw "A different file already exists at $target. Installation stopped before copying files."
    }
}
$created = @()
$backups = [ordered]@{}
$staged = $null
try {
    foreach ($relative in $relativeFiles) {
        $target = Join-Path $root $relative
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
        $source = $sources[$relative]
        if (Test-Path -LiteralPath $target) {
            $current = (Get-FileHash -LiteralPath $target).Hash
            if ($current -eq (Get-FileHash -LiteralPath $source).Hash) { continue }
            if ($current -notin $allowed[$relative]) { throw "File changed during installation at $target." }
            $staged = "$target.$([guid]::NewGuid()).tmp"
            $saveAs = "$target.$([guid]::NewGuid()).bak"
            if ($relative -eq $active) {
                $saveAs = Join-Path $root "mods\DirtyTools\shop.toml.$([guid]::NewGuid()).bak"
            }
            [IO.File]::Copy($source, $staged, $false)
            [IO.File]::Replace($staged, $target, $saveAs)
            $backups[$target] = $saveAs
            if ((Get-FileHash -LiteralPath $saveAs).Hash -notin $allowed[$relative]) { throw "File changed during installation at $target." }
        } else {
            [IO.File]::Copy($source, $target, $false)
            $created += $target
        }
        if ((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $source).Hash) {
            throw "Copy verification failed for $target."
        }
    }
} catch {
    foreach ($entry in $backups.GetEnumerator()) {
        [IO.File]::Copy($entry.Value, $entry.Key, $true)
        Remove-Item -LiteralPath $entry.Value
    }
    foreach ($file in $created) { Remove-Item -LiteralPath $file -ErrorAction SilentlyContinue }
    throw
} finally {
    if ($staged -and (Test-Path -LiteralPath $staged)) { Remove-Item -LiteralPath $staged }
}
foreach ($entry in $backups.GetEnumerator()) { Write-Output "Previous file saved at $($entry.Value)" }
Write-Output "DirtyTools is installed in $root. Start Dirt Town through Steam and press Ctrl+F6."
