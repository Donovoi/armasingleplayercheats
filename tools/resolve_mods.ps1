# Resolve the read-only selection before starting the game. Only fixed flags,
# uppercase project IDs and constrained version numbers go back to cmd.exe.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$profileDir = Join-Path $env:SAVES 'profile'
$statusPath = Join-Path $profileDir 'OmegaModStatus.txt'
$status = [Collections.Generic.List[string]]::new()
function Write-OmegaPlan($addons, $roots, $auto) {
    $status.Insert(0, "SUMMARY|$roots|$auto")
    if ($env:CHECK) {
        foreach ($line in $status) { 'STATUS=' + $line }
    } else {
        [void][IO.Directory]::CreateDirectory($profileDir)
        [IO.File]::WriteAllLines($statusPath, $status, [Text.Encoding]::ASCII)
    }
    'ADDONS=' + $addons
}
$kit = '72EF9596CA7BD813'

$filter = $env:OMEGA_FILTER
$preference = Join-Path $profileDir 'OmegaStockMaps.txt'
if (!$filter -and !$env:OMEGA_ALL -and [IO.File]::Exists($preference) -and [IO.File]::ReadAllText($preference).Trim() -ceq '1') {
    $filter = 'S'
}
if ($filter -eq 'S') { 'FILTER=S' }
$commotio = @('6B21542902D66761','6B2154031EDEB5E5','6B130C7A1D0FCE0D')
$aiPreference = Join-Path $profileDir 'OmegaSkipCommotio.txt'
$skipCommotio = !$env:OMEGA_ALL -and $filter -ne 'G' -and ($env:OMEGA_NO_COMMOTIO -or
    ([IO.File]::Exists($aiPreference) -and [IO.File]::ReadAllText($aiPreference).Trim() -ceq '1'))

$hex = '\A[A-F0-9]{16}\z'
$versionPattern = '\A(?=.{1,32}\z)[0-9]+(?:\.[0-9]+)*\z'
$internal = @('58D0FB3206B6F859', '5614BBCCBB55ED1C', '6566A2D70498DA6B')
$retired = @('6B2AD6725E657A37','A392BDBB82E3211F','6AEB2761B0E507BD','5EE2A8E344EB84B6','632C2B734029A75B','6088438E8ED8BB2A')
$acm = '6A213917891BFA8E'
$rhs = '595F2BF2F44836FB'
$darc = '689EDED542F881AF'
$bomber = '6BB5803AA1E87B9F'
$crewCore = '631EE12D448D7FCC'
$selected = @{}
if ([IO.File]::Exists($env:CHOICES)) {
    foreach ($id in [IO.File]::ReadLines($env:CHOICES)) {
        if ($id -cmatch $hex -and $id -notin $internal -and !$id.StartsWith('72EF9596CA7BD8')) {
            $selected[$id] = $true
        }
    }
}
$requested = @{}
foreach ($id in $selected.Keys) { $requested[$id] = $true }
if ($env:PATROL) { $requested[$acm] = $true }

# Mirror the original F8 catalog's required packs, including support mods
# which are deliberately absent from some Workshop projects.
$catalog = [ordered]@{}
$base = @'
5ABD0CB57F7E9EB1|
5AB301290317994A|
5CA125536EE7430A|5AB301290317994A 5ABD0CB57F7E9EB1
5B3ED33ADA805340|5ABD0CB57F7E9EB1
629B2BA37EFFD577|
5C721177A220B42F|5E389BB9F58B79A6 629B2BA37EFFD577
5B02128D896F7DE8|5E389BB9F58B79A6 629B2BA37EFFD577
5D1880C4AD410C14|5E389BB9F58B79A6 629B2BA37EFFD577
595F2BF2F44836FB|1337C0DE5DABBEEF BADC0DEDABBEDA5E
5D6ABA88F8781C1C|5ABD0CB57F7E9EB1 5B3ED33ADA805340 5CF0C3158AB2337E 5D0551624969C92E
5CF0C3158AB2337E|
5B383D4CB27E0D54|5E389BB9F58B79A6 629B2BA37EFFD577
5E0AB16BEB16D6A4|5E389BB9F58B79A6 629B2BA37EFFD577
5E524E4FEECCA92B|5E389BB9F58B79A6 629B2BA37EFFD577
684CE0507D2F8AD2|629B2BA37EFFD577
6A3E76326382FB6A|629B2BA37EFFD577
5CCCC1DFB9C93581|5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577
59D64ADD6FC59CBF|5AAF6D5352E5FCAB
5D5A20A8AE33C21E|5E389BB9F58B79A6 629B2BA37EFFD577
5C961A93A16EB866|5CCCC1DFB9C93581 5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577
97DD041C5E2A28FB|692829D79F7A3D48
7CA4A3C1D0F5E201|23F7A0944D481D04 6A1502DE87DE7924 6A391ACE98228BA0
5AC2954C784671B3|5ABD0CB57F7E9EB1
5CA8F34E77DD532C|5AB301290317994A 5ABD0CB57F7E9EB1
5AD299F4421F1D6A|5ABD0CB57F7E9EB1
5AD6FDAC65418DEA|5AB301290317994A 5ABD0CB57F7E9EB1
5CA6BA2F63DE1174|5AB301290317994A 5ABD0CB57F7E9EB1
6AFAEDC5936FE7CC|
6B1E036CD7AB7C7E|6AD6D366D4544C15 6AD77633B54435A9
82F0497073CE6269|
6B22F4D9CE3EEEDA|
6B1F5DC5CE5831C1|
6A94CB0D4DB8E511|
6A213917891BFA8E|6A1502DE87DE7924 6A391ACE98228BA0
6F35B2C0C0F35B01|
'@
foreach ($row in $base.Split([char]10)) {
    $id, $deps = $row.Trim().Split('|')
    $catalog[$id] = @($deps.Split([char[]]' ', [StringSplitOptions]::RemoveEmptyEntries))
}
# These three non-terrain categories also contribute optional custom maps.
$maps = @{'622CD3A9533E4430'=1; '6B10E5EDA37EFA1F'=1; '94A6650CD9BD9959'=1}
$workshop = $env:WORKSHOP
if (![IO.File]::Exists($workshop)) { $workshop = Join-Path $root 'Workshop\OmegaWorkshop.txt' }
if ([IO.File]::Exists($workshop)) {
    foreach ($row in [IO.File]::ReadLines($workshop)) {
        $fields = $row.Split('|')
        if ($fields.Count -ne 4 -or !$fields[1] -or !$fields[3]) { continue }
        $id = $fields[0]
        if ($id -cnotmatch $hex -or $id.StartsWith('72EF9596CA7BD8') -or $catalog.Contains($id) -or $id -in $internal) { continue }
        $catalog[$id] = @($fields[2].Split([char[]]' ', [StringSplitOptions]::RemoveEmptyEntries))
        if ($fields[3] -eq 'Terrains') { $maps[$id] = 1 }
    }
}
if ($catalog.Contains($darc)) { $catalog[$darc] += $crewCore }

$presets = @{}
$spaceCore = @{}
$maxSize = 0
if ([IO.File]::Exists($env:TESTED)) {
    foreach ($row in [IO.File]::ReadLines($env:TESTED)) {
        $fields = $row.Split('|')
        if ($fields.Count -ne 3 -or $fields[0] -cnotmatch $hex) { continue }
        $presets[$fields[0]] = $fields[1]
        if ($fields[1].StartsWith('M')) { $maxSize++ }
        if ($fields[2] -eq 'WCS') { $spaceCore[$fields[0]] = 1 }
    }
} elseif ($filter -eq 'G') {
    throw 'Missing gear preset.'
}

# Reject ambiguous or redirected installations. Read each requested
# project's metadata only once, even when several packs share a library.
$locations = @{}
$failure = @{}
$reparse = [IO.FileAttributes]::ReparsePoint
foreach ($folder in $env:PACKS,(Join-Path $env:SAVES 'addons')) {
    if (![IO.Directory]::Exists($folder)) { continue }
    foreach ($dir in [IO.DirectoryInfo]::new($folder).EnumerateDirectories()) {
        if ($dir.Name -cnotmatch '_([0-9A-F]{16})\z' -or ($dir.Attributes -band $reparse)) { continue }
        $id = $Matches[1]
        if ($locations.ContainsKey($id)) { $failure[$id] = "Duplicate|$id" }
        $locations[$id] = $dir
    }
}
$versions = @{}
$warnings = @{}
$wanted = @{}
function Read-OmegaMetadata([string]$id) {
    $dir = $locations[$id]
    $projects = @($dir.GetFiles('*.gproj') | Where-Object { $_.Extension -eq '.gproj' })
    $db = [IO.FileInfo]::new((Join-Path $dir.FullName 'resourceDatabase.rdb'))
    if (!$db.Exists -or ($db.Attributes -band $reparse) -or $projects.Count -ne 1 -or
        ($projects[0].Attributes -band $reparse) -or $projects[0].Length -gt 1MB) { throw 'Invalid installation' }
    # Check for short copies without reading the archive or changing Workshop files.
    $reader = [IO.BinaryReader]::new($db.OpenRead())
    try { $header = $reader.ReadBytes(24) } finally { $reader.Dispose() }
    if ($header.Length -ne 24 -or [Text.Encoding]::ASCII.GetString($header, 0, 4) -cne 'FORM' -or
        [Text.Encoding]::ASCII.GetString($header, 8, 4) -cne 'RDBC') { throw 'Invalid resource index' }
    if ([BitConverter]::ToUInt32($header, 12) -in 6,7 -and [BitConverter]::ToUInt64($header, 16) -ne $db.Length) {
        throw 'Incomplete resource index'
    }
    $text = [IO.File]::ReadAllText($projects[0].FullName)
    $guids = [regex]::Matches($text,'(?m)^[ \t]*GUID[ \t]+"([A-Fa-f0-9]{16})"[ \t]*\r?$')
    if ($guids.Count -ne 1 -or $guids[0].Groups[1].Value -ne $id) { throw 'Invalid GUID' }
    $edges = [ordered]@{}
    foreach ($dep in $catalog[$id]) {
        if ($dep -cnotmatch $hex -or $dep.StartsWith('72EF9596CA7BD8') -or $dep -in $internal) { throw 'Invalid list' }
        $edges[$dep] = 1
    }
    $blocks = [regex]::Matches($text,'(?i)\bDependencies\s*\{([^{}]*)\}')
    if ($blocks.Count -ne [regex]::Matches($text,'(?i)\bDependencies\s*\{').Count) { throw 'Malformed dependency block' }
    foreach ($block in $blocks) {
        $body = $block.Groups[1].Value -replace '(?m)//[^\r\n]*',''
        # A few working projects contain empty editor placeholders.
        if (($body -replace '(?i)"(?:[a-f0-9]{16})?"','').Trim()) { throw 'Invalid project dependency' }
        foreach ($token in [regex]::Matches($body,'(?i)"([a-f0-9]{16})"')) {
            $edges[$token.Groups[1].Value.ToUpperInvariant()] = 1
        }
    }
    $server = [IO.FileInfo]::new((Join-Path $dir.FullName 'ServerData.json'))
    if ($server.Exists) {
        if (($server.Attributes -band $reparse) -or $server.Length -gt 4MB) { throw 'Invalid Workshop metadata' }
        $data = [IO.File]::ReadAllText($server.FullName) | ConvertFrom-Json
        if ($data.id -ne $id -or !$data.revision) { throw 'Invalid Workshop ID' }
        $version = $data.revision.version
        if ($version -is [string] -and $version -cmatch $versionPattern) { $versions[$id] = $version }
        if ($data.revision.corrupted -eq $true) { $warnings[$id] = 1 }
        foreach ($entry in $data.revision.dependencies) {
            if ($entry.assetId -isnot [string] -or $entry.assetId -notmatch $hex) { throw 'Invalid Workshop dependency' }
            $dep = $entry.assetId.ToUpperInvariant()
            $edges[$dep] = 1
            if ($entry.version -is [string] -and $entry.version -cmatch $versionPattern) {
                $wanted["$id|$dep"] = $entry.version
            }
        }
    }
    foreach ($dep in $edges.Keys) {
        if ($dep.StartsWith('72EF9596CA7BD8')) { throw 'Reserved dependency' }
        if ($dep -notin $internal) { $dep }
    }
}

# Cache complete, dependency-first branches. A failed root never contributes
# a partial branch. A shared child can still load through another valid root.
$closure = @{}
$children = @{}
$visiting = @{}
$bridges = @{}
foreach ($name in 'OmegaCampaign','OmegaSight','OmegaBarrett','OmegaFlight','OmegaRescue','OmegaAirCrew') {
    $path = Join-Path $root "Mods\$name"
    $bridges[$name] = [IO.File]::Exists("$path\resourceDatabase.rdb") -and [IO.File]::Exists("$path\addon.gproj")
}
function Resolve-OmegaBranch([string]$id) {
    if ($id -in $retired) { return "Retired|$id" }
    if ($failure[$id]) { return $failure[$id] }
    if ($closure.ContainsKey($id)) { return }
    if (!$locations.ContainsKey($id)) { return "Missing|$id" }
    if ($visiting[$id]) { return "Cycle|$id" }
    if ($visiting.Count -ge 128) { return "Invalid|$id" }
    if (($id -eq $rhs -and !$bridges.OmegaCampaign) -or ($id -eq $darc -and (!$bridges.OmegaAirCrew -or !$catalog.Contains($darc)))) {
        return "Bridge|$id"
    }
    try { $deps = @(Read-OmegaMetadata $id) }
    catch { $failure[$id] = "Invalid|$id"; return $failure[$id] }
    $visiting[$id] = 1
    $branch = [ordered]@{}
    foreach ($dep in $deps) {
        $problem = Resolve-OmegaBranch $dep
        if ($problem) {
            $visiting.Remove($id)
            $failure[$id] = $problem
            return $problem
        }
        foreach ($item in $closure[$dep]) { $branch[$item] = 1 }
    }
    $visiting.Remove($id)
    $branch[$id] = 1
    $closure[$id] = @($branch.Keys)
    $children[$id] = $deps
}

$all = @{}
$skips = @{}
$known = 0
foreach ($id in ($requested.Keys | Sort-Object)) {
    if ($id -in $retired) { $skips[$id] = "Retired|$id" }
    elseif (!$catalog.Contains($id)) { $skips[$id] = "Unknown|$id" }
    elseif ($skipCommotio -and $id -in $commotio) { $skips[$id] = "Ambient|$id" }
    elseif ($filter -eq 'S' -and $maps[$id]) { $skips[$id] = "Map|$id" }
    elseif ($filter -eq 'G' -and $presets[$id] -notlike '*G*') { $skips[$id] = "Gear|$id" }
    else {
        $problem = Resolve-OmegaBranch $id
        if ($problem) { $skips[$id] = $problem }
        else {
            if ($presets.ContainsKey($id)) { $known++ }
            foreach ($dep in $closure[$id]) { $all[$dep] = 1 }
        }
    }
}

# Apply Max to conflicting selections, also when a custom pack would
# reintroduce a conflicting project through a transitive dependency.
$limit = ($maxSize -gt 0 -and $known -gt $maxSize) -or ($all['60CC94C046837439'] -and $all['6AE154B835197EE7'])
if ($all[$bomber]) {
    foreach ($id in $spaceCore.Keys) { if ($all[$id]) { $limit = $true; break } }
}
$limit = $limit -and !$env:OMEGA_ALL
if ($limit) { 'TESTED=1' }
$mounted = [ordered]@{}
$roots = @{}
foreach ($id in $catalog.Keys) {
    if (!$requested[$id] -or $skips[$id]) { continue }
    if ($limit) {
        foreach ($dep in $closure[$id]) {
            if ($presets.ContainsKey($dep) -and !$presets[$dep].StartsWith('M')) {
                $skips[$id] = "Conflict|$dep"
                break
            }
        }
        if ($skips[$id]) { continue }
    }
    foreach ($dep in $closure[$id]) { $mounted[$dep] = 1 }
    if ($selected[$id]) { $roots[$id] = 1 }
}
foreach ($id in ($skips.Keys | Sort-Object)) {
    if (!$mounted.Contains($id)) { $status.Add("$id|" + $skips[$id]) }
}
$parents = @{}
foreach ($id in $mounted.Keys) {
    foreach ($dep in $children[$id]) {
        if (!$parents[$dep]) { $parents[$dep] = $id }
    }
    if ($warnings[$id]) { $status.Add("$id|Integrity|$id") }
}
foreach ($pair in ($wanted.Keys | Sort-Object)) {
    $id, $dep = $pair.Split('|')
    if ($mounted.Contains($id) -and $versions[$dep] -and $wanted[$pair] -ne $versions[$dep]) {
        $status.Add("$id|Version|$dep|" + $versions[$dep] + '|' + $wanted[$pair])
    }
}
foreach ($id in $mounted.Keys) {
    if ($roots[$id]) { continue }
    $parent = $parents[$id]
    if (!$parent) { $parent = $id } # ACM requested explicitly by --skywatch or --atlas
    $status.Add("$id|Dependency|$parent")
}
if ($env:PATROL -and (!$mounted.Contains($acm) -or !$bridges.OmegaFlight)) {
    throw 'The flight requires the ACM F-35B, its dependencies and OmegaFlight.'
}

# Add compatibility projects only after all their upstream projects pass.
$load = [Collections.Generic.List[string]]::new()
$load.Add($kit)
foreach ($id in $mounted.Keys) { $load.Add($id) }
if ($mounted.Contains($darc) -and $mounted.Contains($crewCore) -and $bridges.OmegaAirCrew) { $load.Add('72EF9596CA7BD829') }
if ($mounted.Contains('629B2BA37EFFD577') -and $bridges.OmegaSight) { $load.Add('72EF9596CA7BD816') }
if ($mounted.Contains($rhs) -and $bridges.OmegaCampaign) { $load.Add('72EF9596CA7BD817') }
if ($mounted.Contains('5AC2954C784671B3') -and $bridges.OmegaBarrett) { $load.Add('72EF9596CA7BD818') }
if ($mounted.Contains($acm) -and $bridges.OmegaFlight) {
    $load.Add('72EF9596CA7BD819')
    if ($mounted.Contains('6F35B2C0C0F35B01') -and $bridges.OmegaRescue) { $load.Add('72EF9596CA7BD828') }
}
if ($env:ATLAS) { $load.Add('72EF9596CA7BD821') }
if ($mounted.Contains('5A78300A9F2D7A65') -and $versions['5A78300A9F2D7A65'] -ceq '1.0.5') { 'PATCH=HMAS' }
if ($mounted.Contains('607890C143259412') -and $versions['607890C143259412'] -ceq '3.0.0' -and
    $mounted.Contains($rhs) -and $versions[$rhs] -ceq '0.17.5335') { 'PATCH=BWRHS' }
# Leave room for both directories and switches within cmd.exe's line limit.
$line = $load -join ','
if ($line.Length + $env:GAME.Length + $env:SAVES.Length + $env:MODS.Length -gt 7800) { throw 'The selected add-on list exceeds the launcher size limit.' }
Write-OmegaPlan $line $roots.Count ($mounted.Count - $roots.Count)
