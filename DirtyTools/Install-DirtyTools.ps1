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
$staging3 = 'E9B60553EFF875A45072DB1B701897813184771BE79452BDEAAA447C6CC4C5EF'
$staging27427751 = '23B81F87B20F689AB21103520D9E616D9DCBD7B0379F2BC5478297323EA14D24'
$staging27535554 = '9F02CD8C62056B51927AFB3ED1F094F2FFA8D0E5589C74083D604A2231CC906C'
$staging27700264 = 'E657244CD510D797DBB0F9DCE853051FDBB509ECB1F228BE1060A4D8A7B14DCC'
$staging27678834 = 'D5D5657287BD2B4AF0D50043383CDAE79B471DFB2A3B7A1C868B30AB93712AE8'
$staging27634278 = 'D89A27086E3216095316DE691B247A2F03C538CCD04F6EC7AAA48A646BDB8876'
$staging27601761 = '6161434FDF27273DC8DF018DA12A4FA0EE2C0E48658223E863AA693CC386D0C6'
$supportedGameHashes = @(
    $staging27700264
    $staging27678834
    $staging27634278
    $staging27601761
    $staging27535554
    $staging27427751
    $staging3 # 27397682
    '7591B6BA38A780C349A2E4F73E5A85C415EC5369A78E1AA24FBD988FD9FDC481' # 27345207
    '8555122314AB4B2A00A3540532561A20BFD71C6757A611952CDB72A008F2FCBD' # 27314317
    '669F09A3627B38E7CA06119B6F39A6220142EA0DD7D417CF2765D531291C73E1' # 27290801
    'BDE071012DC9FD1DFF41EBF5CC85C10862AA9F9600DB3478D3D045487915F16F' # 27267753
    '180D7EC06FF178C2AE2ADBF7DEE3D6D5CFC2D6E60701E0561C5132AE6148423E' # 27236198
)
$gameHash = (Get-FileHash -LiteralPath $exe).Hash
if ($gameHash -notin $supportedGameHashes) {
    throw 'This DirtyTools release supports Steam builds 27700264 and 27678834 (staging5), 27634278 and 27601761 (staging4), 27535554 (public), 27427751 and 27397682 (staging3), 27345207 (staging2), 27314317, 27290801, 27267753 and 27236198. The game executable differs.'
}
$packs = @{
    $staging27700264 = 'C6FF13CA1D48CE50D30B71AFB6C901F40A5A18F630BBD5F2052F2ECD213D3828'
    $staging27678834 = 'F8F09D17848088878F125DA20A7A52FBAB344E3AD11A5258FA9A542F7AB6E13D'
    $staging27634278 = 'CAC0A4744A4045A0402D373859F042172F236F2F49F826000E4D6B6BB28B6782'
    $staging27601761 = '4E3F0D8235B2EDABFF4428042EFAD3DDB6E0B2B81A841D96B35F87382FA3458C'
    $staging27535554 = '3827DC4BD9906FDAE0B8AC4317E82B9D4EF337016A0AD54E84DB0D22AEAD9CB4'
    $staging27427751 = '6D9C05540D34D9BBA3D0C088329ADD2EF46FF1CF2B46156CF885AABAC5C58A8C'
    $staging3 = '33A5D5340F536EB57015924880B116720E0B58479EEE9BE055BA4EAD196287B3'
}
if ($packs.ContainsKey($gameHash)) {
    $pack = Join-Path $root 'data.pack'
    if (!(Test-Path -LiteralPath $pack -PathType Leaf) -or
        (Get-FileHash -LiteralPath $pack).Hash -ne $packs[$gameHash]) {
        throw 'This build requires the matching data.pack.'
    }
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
$priorModHash += '624A911243F7FAE326F71EC1EC2622681E0FD587F91978EBCD1A94451EBA32B7'
$priorModHash += 'C3A73FC70EAC6FBCFE97306B7FDA262DE184041185C1669442ACE913ADA12C0B'
# Prior menu input release, also present in the installed game.
$priorModHash += '8E80C84E94666DA1519708320D2D92A41F098E1161D0D77577DA076027AAFBEF'
# Menu and fixed-cursor tool release, verified against its package and live DLL.
$priorModHash += 'F543C2A28A07E55B0EBB705BEB20669CEC9227BF8F0A0C93D04AF7661EB428C5'
# Continuous brush release, verified against its package and live DLL.
$priorModHash += '723D2EDC46F87324649BC59DE26EBE80A71290CEFFA9C570684B7C06E610EF63'
# Area-density release, verified against its release archive.
$priorModHash += 'ECCC02837AC665E001DEBC0ED9E2CB8CF38D8CFAE2535FB2650CD2C2987F2054'
# Local 27267753 build installed before this package.
$priorModHash += 'ACDC5738FAE4219144FC6037C90A27D152BF34A2523DD135C62796B3A89AC75F'
# Standalone 27267753 ZIP, verified against the installed DLL and its release manifest.
$priorModHash += '662FFE8A8C9371E4C26A9A6C5BC8D50BE6D136E5E423306AF05BAF2FF0A90837'
# DirtyTools-27290801.zip.
$priorModHash += 'FB3011BADEFDB69619189134B96964B4230E3A6E9EC4E34CB05538334B83C8AF'
# First 27314317 fleet release, before the machine position fix.
$priorModHash += '56CB43CF1597CB23DF3DDD36448825CDCD53D417FF0C820704DF0AAE94E4E08B'
# 27314317 before the site-independent Earthworks palette.
$priorModHash += '1083003D96F3A01DDA46B5AAA3570F038A1726EF169ADA098697851B510C8970'
# 27314317 before seated Fly height feedback.
$priorModHash += '9AFD5F580C3DDF4570E483F8B433C398025F66CD48C329CAA1FEAAD3DE4D99C6'
# 27314317 before the seated Fly hover correction.
$priorModHash += '7B8992D904C69129172A4421981DB4F7A109E2A1755AF7BB067B3A42D8073A56'
# Last 27314317 DirtyTools release before the 27345207 port.
$priorModHash += '3B0973A9E0FFB655AF12CC74206379F6145338CA39831A737E454F4860199987'
# First 27345207 DirtyTools release, before the live position-slot 28 fix for vehicle Fly.
$priorModHash += '01B0108DFC9C5EB2DC8ACE244D473F3FC381657F3371A50A01E8884E20FFD8D5'
# Standalone 27314317 package with the same loader and catalogue profiles.
$priorModHash += 'CD5B116471577190956CC70904323D8EA4184C37BA299A8AB5B2DE8685535187'
$priorModHash += 'BC14A6AA0A571CB8C05AB542E454CA09ADEA4765A3350A6B1CF680E06C45893A'
$priorModHash += 'CD6E217D32B8D266150F21363B2958BEE04967F47BF26CB95B90C67FB11D21E4'
# DirtyTools-27397682.zip
$priorModHash += 'AA08745986399EFA912F9FDC18141F3F164865B7661D24EF44D41234DAE6D3EF'
# First 27427751 test package, before the session scan fix.
$priorModHash += 'FB34031A872D3E2951D682E445996526FA64A2935008BA60C6B50136A9D2285C'
# 27427751 test package before the vehicle scan fix.
$priorModHash += '5B18E2AF5DBA62F3BFF16DCEEDC20CEDFC41AD84E88A07E18A4AA4B9F36D459D'
$priorModHash += 'E246ABE2C3BB5406D4462BC05979D5461F342E5701C5DFAD2C496BA0D2D57325'
# 27427751 published release
$priorModHash += '0B421B9F37534A0C4FA7153F7AE1BCE5AA4FFA22570B5D95E86C9D6972863DC7'
# 27535554 public release
$priorModHash += 'E30C00561E88DE8A98B5EEB0EFA24FA1AD65811E0693C9ED93A5B763DD3EDCA3'
# First staging4 playtest build
$priorModHash += 'AAA9ECD95B9D27F91C90FC58D07A3B426ED4DAA4F19A384807C0716524D0CD7D'
$priorModHash += '7D31F6CD1EAA8A93926CFDF4970ECD2B364CFC97A757211036CCCCA838712FA7' # 27601761 r2
$priorModHash += '245A983F095243B9D767941CE30110BCEC25F3E23D127AB165F4880B989F24D9' # 27634278 r1
$priorModHash += '9ECE50E68EBD26754391F20862CEB565BCB8668E6A2B95E2E42916F7CD856F08' # Before Compact
$priorModHash += '308F5A33AD75A8A6FFE3FD4FC86A7D2456F13324C5BF6E743EFBE46DC7C293BE' # Initial Compact test build
$priorModHash += '3F858429A238B4049274B5EB01F6A313CBBB83BD47F9588ED2AFE9156CFA6FDF' # 27634278 r2
$priorModHash += '8BCAE488F9042693707BD9553849F129BF0CF6DBE81CA58AEC4F57D54FDE3E5E' # 27678834 multiplayer test
$priorModHash += '39D9A718137D6662408F9EDE657F91D91515E159AD7F135E96ED40DA64E0F52D' # 27678834 r1
$priorModHash += 'BD35578D10E1B6C9147286650F84D88726338F55D65C5B68AA02D7942498DF44' # 27700264 r1
$priorModHash += '187AE3ADA350AEA187DF1A4A976D6C6B3F7A74A127C45368E7C9DDC3C305400E' # 27700264 r2
$allowed = @{ $mod = $priorModHash }
# Loader shipped in the prior 27236198 release.
$allowed['version.dll'] = @('72EB111691B62A2E910A1581A9376A97FE52A4B1BD280F3134407871773C1793')
$allowed["$catalogues\free.toml"] = @($oldFree)
$allowed["$catalogues\expanded-free.toml"] = @($oldExpandedFree)
$oldProfiles = @{
    '5fd3a10b256baee986dad7f0f80a5625c12c1331ba1051fc4f431cf2dd8483ed' = 'expanded.toml'
    '9aadab99a399b0974ae9d439081525d24b84143d195434124b16dc1a2596d2c4' = 'free.toml'
    'da08d9ba38041b53e351da3b9356f91d0ca82b60d93c2af1196f84f1182dfa58' = 'expanded-free.toml'
    '48afdd3f599af9225c3a3db44ea7c21df4d224015b41ab00a877a8ee26e2c832' = 'expanded.toml'
    '85bd77ed19ded63e4ecfc4b654a23f4a7d891cd7cc88669a50d02a96e6de6b04' = 'free.toml'
    'f507aeb7e03b660e8d5f61258378311bbe8ccc330c15e48cdc5d5c6df0095a87' = 'expanded-free.toml'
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
# This loader can host DirtyTools. Keep it out of the replacement and backup lists.
$keemm4Loader411 = '3AD0BB31947B55F476C6EABCD5F6602EFF4C67BF9755DE553E7D7DF5FFC9A6E2'
$keemm4Loader413 = '8644110B2C2BF70017FF7FBDC14AA35725B72333F4FE1A57089BB5D1DDF0A838'
$keemm4Loader414 = '654B66434C0940D0836647F8587C039E4A313E0E0385AC08BA9A03B46E0DF013'
$keemm4Loader415 = '01BCFCFB88D78CC31D1475C15A22CD53EB5E81F54529A2A7084EA00EE38C3566'
$keemm4Loader416 = '98334F748CA38A4102EDB6007FE7D9FCF5E5FB186D70A57C5DD101ED1E802ED9'
$keemm4Loader417 = '90115D0D75CC6F46056D542453B0D03FA08B2D05C9FC9C0CB5353668B6A1C473'
$keemm4Loader412 = @(
    '6A347E93665B48F16BFAE26BA46E0CFB2F7F35E6EAA847ACC364A769122E3F79' # Official player ZIP
    '62F6C7E598644D4EC80FC8B1BBC006FEE50A61DF194917F8F6A9968BCAB6863B' # Tested local build
)
$loaderPath = Join-Path $root 'version.dll'
$loaderHash = if ([IO.File]::Exists($loaderPath)) { (Get-FileHash -LiteralPath $loaderPath).Hash }
if ($gameHash -eq $staging27700264 -and $loaderHash -and $loaderHash -ne $keemm4Loader417 -and $loaderHash -ne $manifest.'version.dll') {
    throw 'Build 27700264 requires Keemm4 4.1.7 or the bundled version.dll. For Keemm4 4.1.1 through 4.1.6, close the game and run the combined Install.cmd -UseBundledLoader to back up the loader and switch. Other loaders must be preserved manually.'
}
if ($gameHash -eq $staging27678834 -and ($loaderHash -in $keemm4Loader411,$keemm4Loader413,$keemm4Loader414 -or $loaderHash -in $keemm4Loader412)) {
    throw 'Keemm4 through 4.1.4 disables native mods on staging5. Install Keemm4 4.1.6 first or run the combined Install.cmd -UseBundledLoader to back up version.dll and switch loaders.'
}
if ($loaderHash -in $keemm4Loader412 -and $gameHash -eq $staging27634278) { throw 'Keemm4 4.1.2 does not support staging4 build 27634278. Install Keemm4 4.1.3 first or run the combined Install.cmd -UseBundledLoader to back up version.dll and switch loaders.' }
$keepVersion = if ($loaderHash -eq $keemm4Loader417 -and $gameHash -in $staging27535554,$staging27601761,$staging27634278,$staging27678834,$staging27700264) {
    '4.1.7'
} elseif ($loaderHash -in $keemm4Loader415,$keemm4Loader416 -and $gameHash -in $staging27535554,$staging27601761,$staging27634278,$staging27678834) {
    if ($loaderHash -eq $keemm4Loader416) { '4.1.6' } else { '4.1.5' }
} elseif ($loaderHash -eq $keemm4Loader414 -and $gameHash -in $staging27535554,$staging27601761,$staging27634278) {
    '4.1.4'
} elseif ($loaderHash -eq $keemm4Loader413 -and $gameHash -in $staging27535554,$staging27601761,$staging27634278) {
    '4.1.3'
} elseif ($loaderHash -in $keemm4Loader412 -and $gameHash -in $staging27535554,$staging27601761) {
    '4.1.2'
} elseif ($loaderHash -eq $keemm4Loader411) {
    if ($gameHash -in $staging27601761,$staging27634278) { throw 'Keemm4 4.1.1 disables native mods on staging4. Upgrade to 4.1.3 or close Dirt Town and run the combined Install.cmd -UseBundledLoader to back up version.dll and use the bundled loader.' }
    '4.1.1'
}
if ($keepVersion) {
    Write-Output "Keeping Keemm4's Dirt Town Mod Loader $keepVersion at $loaderPath."
    $relativeFiles = @($relativeFiles | Where-Object { $_ -ne 'version.dll' })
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
        if ($relative -eq 'version.dll') { throw "Unrecognized loader at $target (SHA-256 $current). No files were changed." }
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
Write-Output "DirtyTools is installed in $root. Start Dirt Town through Steam and press F6."
