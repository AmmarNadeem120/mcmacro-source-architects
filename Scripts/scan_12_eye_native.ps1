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
    [switch]$Reset,
    [switch]$NoBuild,
    [switch]$SkipVerify
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $root
$exe = Join-Path $root "portal_scan.exe"

if (-not $NoBuild -or -not (Test-Path $exe)) {
    Push-Location $root
    try {
        & "$root\build.bat"
    } finally {
        Pop-Location
    }
}

if (-not (Test-Path $exe)) {
    throw "portal_scan.exe was not built."
}

if ([string]::IsNullOrWhiteSpace($State)) {
    $State = "$Out.state"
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

$mcpRoot = Join-Path $repoRoot "MCP-Reborn-1.21"
$gradlew = Join-Path $mcpRoot "gradlew.bat"
if (-not (Test-Path $gradlew)) {
    throw "Could not find MCP-Reborn gradlew.bat at $gradlew"
}

$candidateRel = "../MCMacro/$Out"
$verifiedRel = "../MCMacro/$VerifiedOut"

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
