param(
    [Parameter(Mandatory = $true)]
    [string]$Seed,

    [string]$Only = "outpost,mansion,stronghold,snowfield,end",
    [string]$Name = "",
    [int]$SearchRadiusChunks = 2048,
    [string]$SeedManifest = "",
    [string]$ReplayJsonl = "",
    [string]$McpRebornDir = "",
    [switch]$NoWorld
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$parentDir = Split-Path -Parent $scriptDir
$mcmacroDir = if (Test-Path (Join-Path $parentDir "Native")) { $parentDir } else { $scriptDir }
$workspaceDir = Split-Path -Parent $mcmacroDir
if (-not [string]::IsNullOrWhiteSpace($McpRebornDir)) {
    $rebornDir = $McpRebornDir
} elseif (-not [string]::IsNullOrWhiteSpace($env:MCMACRO_MCP_REBORN_DIR)) {
    $rebornDir = $env:MCMACRO_MCP_REBORN_DIR
} elseif (Test-Path (Join-Path $workspaceDir "MCP-Reborn-1.21\gradlew.bat")) {
    $rebornDir = Join-Path $workspaceDir "MCP-Reborn-1.21"
} else {
    $rebornDir = Join-Path $mcmacroDir "MCP-Reborn-1.21"
}

if ([string]::IsNullOrWhiteSpace($Name)) {
    $safeSeed = $Seed -replace '[^0-9A-Za-z_-]', '_'
    $Name = "seed_$safeSeed"
}

$schemOut = Join-Path $mcmacroDir "schems\$Name"
$runDir = Join-Path $mcmacroDir "worlds\$Name"

New-Item -ItemType Directory -Force -Path $schemOut | Out-Null
New-Item -ItemType Directory -Force -Path $runDir | Out-Null

$gradleArgs = @(
    "exportMCMacroVanillaExamples",
    "-PmcmacroSeed=$Seed",
    "-PmcmacroOnly=$Only",
    "-PmcmacroOut=$schemOut",
    "-PmcmacroRunDir=$runDir",
    "-PmcmacroSearchRadiusChunks=$SearchRadiusChunks"
)

if (-not [string]::IsNullOrWhiteSpace($SeedManifest)) {
    if (-not (Test-Path -LiteralPath $SeedManifest)) {
        throw "Seed manifest does not exist: $SeedManifest"
    }

    $portal = Get-Content -LiteralPath $SeedManifest |
        ForEach-Object {
            try { $_ | ConvertFrom-Json } catch { $null }
        } |
        Where-Object { $_.kind -eq "portal" -and $_.eyes -eq 12 -and $_.frames -eq 12 } |
        Select-Object -First 1

    if ($null -eq $portal) {
        throw "Seed manifest has no verified 12-eye portal row: $SeedManifest"
    }

    $gradleArgs += "-PmcmacroStrongholdPortalX=$($portal.x)"
    $gradleArgs += "-PmcmacroStrongholdPortalY=$($portal.y)"
    $gradleArgs += "-PmcmacroStrongholdPortalZ=$($portal.z)"
    Write-Host "Target 12-eye portal: ($($portal.x),$($portal.y),$($portal.z))"
}

if (-not [string]::IsNullOrWhiteSpace($ReplayJsonl)) {
    if (-not (Test-Path -LiteralPath $ReplayJsonl)) {
        throw "Replay JSONL does not exist: $ReplayJsonl"
    }
    $gradleArgs += "-PmcmacroReplayJsonl=$ReplayJsonl"
}

if (-not $NoWorld) {
    $gradleArgs += "-PmcmacroWriteWorld=true"
}

Push-Location $rebornDir
try {
    & ".\gradlew.bat" @gradleArgs
} finally {
    Pop-Location
}

Write-Host ""
Write-Host "Schematics: $schemOut"
Write-Host "World run folder: $runDir"
Write-Host "Minecraft world: $(Join-Path $runDir 'MCMacroVanillaWorld')"

$manifestPath = Join-Path $schemOut "vanilla_manifest.json"
$writerManifestPath = Join-Path $schemOut "world_writer_manifest.json"
if (Test-Path $manifestPath) {
    $writerByName = @{}
    if (Test-Path $writerManifestPath) {
        try {
            $writerRows = Get-Content -Raw -Path $writerManifestPath | ConvertFrom-Json
            foreach ($row in @($writerRows)) {
                if ($null -ne $row.name) {
                    $writerByName[$row.name] = $row
                }
            }
        } catch {
            Write-Warning "Could not read world writer manifest: $writerManifestPath"
        }
    }

    try {
        $rows = Get-Content -Raw -Path $manifestPath | ConvertFrom-Json
        $changed = @($rows | Where-Object { $_.kind -eq "replay_mutation" -and $_.world_written -eq $true })
        if ($changed.Count -gt 0) {
            Write-Host ""
            Write-Host "Changed world areas:"
            foreach ($row in $changed) {
                $min = @($row.min)
                $size = @($row.size)
                $centerX = [int]($min[0] + [math]::Floor($size[0] / 2))
                $centerY = [int]($min[1] + [math]::Floor($size[1] / 2))
                $centerZ = [int]($min[2] + [math]::Floor($size[2] / 2))
                $writer = $writerByName[$row.name]
                if ($null -ne $writer) {
                    Write-Host ("  {0} [{1}] center=({2},{3},{4}) min=({5},{6},{7}) size=({8},{9},{10}) blocks_written={11} entities_written={12}" -f `
                        $row.name, $row.dimension, $centerX, $centerY, $centerZ, `
                        $min[0], $min[1], $min[2], $size[0], $size[1], $size[2], `
                        $writer.blocks_written, $writer.entities_written)
                } else {
                    Write-Host ("  {0} [{1}] center=({2},{3},{4}) min=({5},{6},{7}) size=({8},{9},{10}) queued_blocks={11} queued_entities={12}" -f `
                        $row.name, $row.dimension, $centerX, $centerY, $centerZ, `
                        $min[0], $min[1], $min[2], $size[0], $size[1], $size[2], `
                        $row.world_blocks_queued, $row.world_entities_queued)
                }
                if ($row.summary) {
                    Write-Host ("      {0}" -f $row.summary)
                }
                $centerGroups = @(
                    @{ Label = "useful blast"; Values = @($row.route_useful_blast_centers) },
                    @{ Label = "underground miss"; Values = @($row.route_underground_miss_centers) },
                    @{ Label = "surface miss"; Values = @($row.route_surface_miss_centers) }
                )
                foreach ($group in $centerGroups) {
                    $formattedCenters = @($group.Values | ForEach-Object {
                            $p = @($_)
                            if ($p.Count -ge 3) { "($($p[0]),$($p[1]),$($p[2]))" }
                        }) | Where-Object { -not [string]::IsNullOrWhiteSpace($_) }
                    if ($formattedCenters.Count -gt 0) {
                        Write-Host ("      {0}: {1}" -f $group.Label, ($formattedCenters -join ", "))
                    }
                }
            }
        }
    } catch {
        Write-Warning "Could not read vanilla manifest: $manifestPath"
    }
}
