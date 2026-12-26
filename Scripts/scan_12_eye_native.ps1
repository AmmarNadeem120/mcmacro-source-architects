param(
    [Int64]$Start = 0,
    [Int64]$Count = 1000000,
    [Int64]$Progress = 100000,
    [Int64]$Stride = 1,
    [int]$ChunkRadius = 32,
    [int]$ScanOffsets = 512,
    [string]$Out = "stronghold_12_eye_native_prefilter.jsonl",
    [string]$State = "",
    [string]$VerifiedOut = "stronghold_12_eye_verified.jsonl",
    [UInt32]$SnowyRadius = 64,
    [UInt32]$SnowyStep = 16,
    [Nullable[Int32]]$SnowyY = $null,
    [string]$McpRebornDir = "",
    [switch]$Reset,
    [switch]$NoBuild,
    [switch]$SkipVerify
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$parentDir = Split-Path -Parent $scriptDir
$root = if (Test-Path (Join-Path $parentDir "Native\build.bat")) { $parentDir } else { $scriptDir }
$nativeDir = if (Test-Path (Join-Path $root "Native\build.bat")) { Join-Path $root "Native" } else { $root }
$workspaceDir = Split-Path -Parent $root
$exe = Join-Path $nativeDir "portal_scan.exe"

if (-not $NoBuild -or -not (Test-Path $exe)) {
    Push-Location $nativeDir
    try {
        & (Join-Path $nativeDir "build.bat")
    } finally {
        Pop-Location
    }
}

if (-not (Test-Path $exe)) {
    throw "portal_scan.exe was not built."
}

$Out = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path $root $Out }
$VerifiedOut = if ([System.IO.Path]::IsPathRooted($VerifiedOut)) { $VerifiedOut } else { Join-Path $root $VerifiedOut }
if ([string]::IsNullOrWhiteSpace($State)) {
    $State = "$Out.state"
} elseif (-not [System.IO.Path]::IsPathRooted($State)) {
    $State = Join-Path $root $State
}

$args = @(
    "--start", "$Start",
    "--count", "$Count",
    "--stride", "$Stride",
    "--progress", "$Progress",
    "--chunk-radius", "$ChunkRadius",
    "--scan-offsets", "$ScanOffsets",
    "--out", "$Out",
    "--state", "$State"
)
if ($Reset) {
    $args += "--reset"
}

Write-Host "Launching native C 12-eye prefilter (modern Xoroshiro portal RNG)."
Write-Host "Output: $Out"
Write-Host "State:  $State"
Write-Host "Chunk radius: $ChunkRadius around each vanilla stronghold ring candidate."
Write-Host "Note: -ScanOffsets is retained for compatibility; modern mode uses the fixed portal-room eye-roll position."
Write-Host "Note: rows from this scanner are prefilter candidates. The exact MCP-Reborn verifier is the final truth."
& $exe @args

if ($SkipVerify) {
    Write-Host "Skipping exact verifier. Candidate rows are not final proof."
    exit 0
}

if (-not [string]::IsNullOrWhiteSpace($McpRebornDir)) {
    $mcpRoot = $McpRebornDir
} elseif (-not [string]::IsNullOrWhiteSpace($env:MCMACRO_MCP_REBORN_DIR)) {
    $mcpRoot = $env:MCMACRO_MCP_REBORN_DIR
} elseif (Test-Path (Join-Path $workspaceDir "MCP-Reborn-1.21\gradlew.bat")) {
    $mcpRoot = Join-Path $workspaceDir "MCP-Reborn-1.21"
} else {
    $mcpRoot = Join-Path $root "MCP-Reborn-1.21"
}
$gradlew = Join-Path $mcpRoot "gradlew.bat"
if (-not (Test-Path $gradlew)) {
    throw "Could not find MCP-Reborn gradlew.bat at $gradlew (set -McpRebornDir or MCMACRO_MCP_REBORN_DIR)"
}

$candidateRel = $Out
$verifiedRel = $VerifiedOut

Write-Host "Running exact MCP-Reborn verifier over native prefilter candidates."
Write-Host "Verified output: $VerifiedOut"
$verifyArgs = @(
    "scanMCMacroStrongholdPortalsExact",
    "-PmcmacroScanSeedList=$candidateRel",
    "-PmcmacroScanOut=$verifiedRel",
    "-PmcmacroScanProgress=1",
    "-PmcmacroSnowyRadius=$SnowyRadius",
    "-PmcmacroSnowyStep=$SnowyStep"
)
if ($SnowyY -ne $null) {
    $verifyArgs += "-PmcmacroSnowyY=$SnowyY"
}
$verifyArgs += "--console=plain"
Push-Location $mcpRoot
try {
    & $gradlew @verifyArgs
} finally {
    Pop-Location
}
