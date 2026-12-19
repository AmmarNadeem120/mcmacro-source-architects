param(
    [UInt64]$StartStructureSeed = 0,
    [UInt64]$Count = [UInt64]::MaxValue,
    [UInt64]$Progress = 4096,
    [UInt32]$Batch = 4096,
    [UInt32]$Strongholds = 1,
    [ValidateSet("auto", "opencl", "cpu")]
    [string]$Gpu = "auto",
    [string]$CandidatesOut = "stronghold_12_eye_site_prefilter.jsonl",
    [string]$CandidatesState = "",
    [string]$VerifiedOut = "stronghold_12_eye_verified.jsonl",
    [UInt32]$SnowyRadius = 64,
    [UInt32]$SnowyStep = 16,
    [Nullable[Int32]]$SnowyY = $null,
    [Alias("RealtimeSeconds", "RuntimeSeconds")]
    [double]$MaxSeconds = 0,
    [Alias("CandidateLimit", "StopAfterCandidates")]
    [UInt64]$StopCandidates = 0,
    [switch]$Reset,
    [switch]$NoBuild,
    [switch]$SkipVerify
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $root
$exe = Join-Path $root "portal_scan_site.exe"

if (-not $NoBuild -or -not (Test-Path $exe)) {
    Push-Location $root
    try {
        & "$root\build.bat"
    } finally {
        Pop-Location
    }
}

if (-not (Test-Path $exe)) {
    throw "portal_scan_site.exe was not built."
}

if ([string]::IsNullOrWhiteSpace($CandidatesState)) {
    $CandidatesState = "$CandidatesOut.state"
}

$scanArgs = @(
    "--start-structure-seed", "$StartStructureSeed",
    "--count", "$Count",
    "--progress", "$Progress",
    "--batch", "$Batch",
    "--strongholds", "$Strongholds",
    "--gpu", "$Gpu",
    "--out", "$CandidatesOut",
    "--state", "$CandidatesState"
)
if ($MaxSeconds -gt 0) {
    $scanArgs += @("--max-seconds", "$MaxSeconds")
}
if ($StopCandidates -gt 0) {
    $scanArgs += @("--stop-candidates", "$StopCandidates")
}
if ($Reset) {
    $scanArgs += "--reset"
}

$candidateLinesBefore = 0
if (-not $Reset -and (Test-Path $CandidatesOut)) {
    $candidateLinesBefore = @((Get-Content $CandidatesOut)).Count
}

Write-Host "Launching site-style first-stronghold 12-eye scanner."
Write-Host "Candidate output: $CandidatesOut"
Write-Host "Candidate state:  $CandidatesState"
Write-Host "This is the fast public-site-style prefilter. MCP-Reborn verification remains the final truth."
Write-Host "This scans structure seeds and all 2^16 high world-seed bits for candidate portal-room chunks."
Write-Host "Strongholds checked per structure seed: $Strongholds"
Write-Host "GPU mode: $Gpu"
if ($MaxSeconds -gt 0) {
    Write-Host "Realtime stop: ${MaxSeconds}s"
}
if ($StopCandidates -gt 0) {
    Write-Host "Candidate stop: $StopCandidates raw candidates"
}
& $exe @scanArgs

if ($SkipVerify) {
    Write-Host "Skipping exact verifier. Candidate rows are not final proof."
    exit 0
}

$candidateLinesAfter = 0
if (Test-Path $CandidatesOut) {
    $candidateLinesAfter = @((Get-Content $CandidatesOut)).Count
}

$deltaRows = @()
if ($candidateLinesAfter -gt $candidateLinesBefore) {
    $deltaRows = Get-Content $CandidatesOut |
        Select-Object -Skip $candidateLinesBefore |
        Where-Object { $_ -like '*"kind":"mcmacro_12_eye_prefilter_seed"*' }
}

if ($deltaRows.Count -eq 0) {
    Write-Host "No new raw candidates to verify from this run."
    exit 0
}

$deltaName = ".mcmacro_verify_delta_$PID.jsonl"
$deltaPath = Join-Path $root $deltaName
$deltaRows | Set-Content -Path $deltaPath -Encoding utf8

$mcpRoot = Join-Path $repoRoot "MCP-Reborn-1.21"
$gradlew = Join-Path $mcpRoot "gradlew.bat"
if (-not (Test-Path $gradlew)) {
    throw "Could not find MCP-Reborn gradlew.bat at $gradlew"
}

$candidateRel = "../MCMacro/$deltaName"
$verifiedRel = "../MCMacro/$VerifiedOut"

Write-Host "Running exact MCP-Reborn verifier over $($deltaRows.Count) new candidate rows."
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
    if (Test-Path $deltaPath) {
        Remove-Item $deltaPath
    }
}
