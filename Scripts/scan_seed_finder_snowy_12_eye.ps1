param(
    [string]$Candidates = "seed_finder_12_eye_candidates.jsonl",
    [string]$Out = "seed_finder_12_eye_snowy_verified.jsonl",
    [int]$Radius = 64,
    [int]$Step = 16,
    [Nullable[int]]$Y = $null,
    [int]$Threads = 1,
    [Int64]$Progress = 1,
    [string]$MinJavaVersion = "1.21",
    [string]$McpRebornDir = "",
    [switch]$AllJavaVersions,
    [switch]$IncludeUnknownJavaVersion,
    [switch]$SkipImport,
    [switch]$Reset,
    [switch]$KeepBundle
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$parentDir = Split-Path -Parent $scriptDir
$root = if (Test-Path (Join-Path $parentDir "Native")) { $parentDir } else { $scriptDir }
$workspaceDir = Split-Path -Parent $root
if (-not [string]::IsNullOrWhiteSpace($McpRebornDir)) {
    $mcp = $McpRebornDir
} elseif (-not [string]::IsNullOrWhiteSpace($env:MCMACRO_MCP_REBORN_DIR)) {
    $mcp = $env:MCMACRO_MCP_REBORN_DIR
} elseif (Test-Path (Join-Path $workspaceDir "MCP-Reborn-1.21\gradlew.bat")) {
    $mcp = Join-Path $workspaceDir "MCP-Reborn-1.21"
} else {
    $mcp = Join-Path $root "MCP-Reborn-1.21"
}
$candidatePath = if ([System.IO.Path]::IsPathRooted($Candidates)) { $Candidates } else { Join-Path $root $Candidates }
$outPath = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path $root $Out }

if (-not $SkipImport) {
    $importArgs = @(
        "-ExecutionPolicy", "Bypass",
        "-File", (Join-Path $scriptDir "import_seed_finder_12_eye.ps1"),
        "-Out", $candidatePath,
        "-MinJavaVersion", $MinJavaVersion
    )
    if ($AllJavaVersions) {
        $importArgs += "-AllJavaVersions"
    }
    if ($IncludeUnknownJavaVersion) {
        $importArgs += "-IncludeUnknownJavaVersion"
    }
    if ($Reset) {
        $importArgs += "-Reset"
    }
    if ($KeepBundle) {
        $importArgs += "-KeepBundle"
    }
    & "C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe" @importArgs
}

if (-not (Test-Path $candidatePath)) {
    throw "Candidate file not found: $candidatePath"
}

Push-Location $mcp
try {
    $gradleArgs = @(
        "scanMCMacroStrongholdPortalsExact",
        "-PmcmacroScanSeedList=$candidatePath",
        "-PmcmacroScanOut=$outPath",
        "-PmcmacroRequireSnowyPortalBiome=true",
        "-PmcmacroSnowyRadius=$Radius",
        "-PmcmacroSnowyStep=$Step",
        "-PmcmacroScanThreads=$Threads",
        "-PmcmacroScanProgress=$Progress",
        "--console=plain"
    )
    if ($null -ne $Y) {
        $gradleArgs += "-PmcmacroSnowyY=$Y"
    }
    if ($Reset) {
        $gradleArgs += "-PmcmacroScanReset=true"
    }
    Write-Host "Verifying imported 12-eye candidates and filtering for snowy portal biomes..."
    Write-Host "Candidates: $candidatePath"
    Write-Host "Output:     $outPath"
    if ($AllJavaVersions) {
        Write-Host "Import version filter: all Java versions"
    } elseif ($IncludeUnknownJavaVersion) {
        Write-Host "Import version filter: Java $MinJavaVersion+ plus unknown Java versions"
    } else {
        Write-Host "Import version filter: Java $MinJavaVersion+ only"
    }
    if ($null -ne $Y) {
        Write-Host "Snowy filter: radius=$Radius blocks, step=$Step blocks, fixed y=$Y"
    } else {
        Write-Host "Snowy filter: radius=$Radius blocks, step=$Step blocks, vanilla surface height"
    }
    & ".\gradlew.bat" @gradleArgs
} finally {
    Pop-Location
}
