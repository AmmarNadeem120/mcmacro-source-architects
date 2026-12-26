param(
    [int]$Shards = [Environment]::ProcessorCount,
    [long]$CountPerShard = 100000,
    [long]$BaseSeed = 0,
    [string]$OutDir = "portal_seed_shards",
    [long]$Progress = 1000,
    [string]$McpRebornDir = "",
    [switch]$Reset
)

$ErrorActionPreference = "Stop"

if ($Shards -lt 1 -or $Shards -gt 1000) {
    throw "Shards must be between 1 and 1000."
}
if ($CountPerShard -lt 1) {
    throw "CountPerShard must be at least 1."
}
if ($Progress -lt 0) {
    throw "Progress must be non-negative."
}

$parentDir = Split-Path -Parent $PSScriptRoot
$mcmacroDir = if (Test-Path (Join-Path $parentDir "Native")) { $parentDir } else { $PSScriptRoot }
$workspaceDir = Split-Path -Parent $mcmacroDir
if (-not [string]::IsNullOrWhiteSpace($McpRebornDir)) {
    $projectDir = $McpRebornDir
} elseif (-not [string]::IsNullOrWhiteSpace($env:MCMACRO_MCP_REBORN_DIR)) {
    $projectDir = $env:MCMACRO_MCP_REBORN_DIR
} elseif (Test-Path (Join-Path $workspaceDir "MCP-Reborn-1.21\gradlew.bat")) {
    $projectDir = Join-Path $workspaceDir "MCP-Reborn-1.21"
} else {
    $projectDir = Join-Path $mcmacroDir "MCP-Reborn-1.21"
}
$wrapperGradle = Join-Path $projectDir "gradlew.bat"
$cachedGradle = Get-ChildItem -Path (Join-Path $env:USERPROFILE ".gradle\wrapper\dists\gradle-8.10-bin") -Filter "gradle.bat" -Recurse -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -like "*\gradle-8.10\bin\gradle.bat" } |
    Select-Object -First 1
$prepareGradle = if ($cachedGradle) { $cachedGradle.FullName } else { $wrapperGradle }
$outDirPath = Join-Path $mcmacroDir $OutDir
$logDir = Join-Path $outDirPath "logs"
$combinedPath = Join-Path $outDirPath "combined_verified.jsonl"
$classpathPath = Join-Path $outDirPath "scanner_classpath.txt"
$safeOutDirName = $OutDir -replace '[^A-Za-z0-9_.-]', '_'
$tmpRunRoot = $env:TEMP
$cmdExe = Join-Path $env:SystemRoot "System32\cmd.exe"
$javaExe = if ($env:JAVA_HOME) { Join-Path $env:JAVA_HOME "bin\java.exe" } else { "java.exe" }
$newline = [Environment]::NewLine

if (!(Test-Path $prepareGradle)) {
    throw "Could not find cached Gradle or Gradle wrapper at $prepareGradle"
}
if (!(Test-Path $cmdExe)) {
    throw "Could not find cmd.exe at $cmdExe"
}
if ($env:JAVA_HOME -and !(Test-Path $javaExe)) {
    throw "Could not find java.exe at $javaExe"
}

New-Item -ItemType Directory -Force -Path $outDirPath | Out-Null
New-Item -ItemType Directory -Force -Path $logDir | Out-Null

if ($Reset) {
    Get-ChildItem -Path $outDirPath -Filter "shard_*.jsonl*" -File -ErrorAction SilentlyContinue | Remove-Item -Force
    Get-ChildItem -Path $logDir -File -ErrorAction SilentlyContinue | Remove-Item -Force
    if (Test-Path $combinedPath) {
        Remove-Item -Force $combinedPath
    }
}

Write-Host "Launching $Shards exact vanilla scanner shards."
Write-Host "Each shard checks $CountPerShard seeds, stride $Shards, base seed $BaseSeed."
Write-Host "Output folder: $outDirPath"

function Quote-CmdArg([string]$Value) {
    return [string]::Concat('"', $Value.Replace('"', '\"'), '"')
}

function Quote-JavaArg([string]$Value) {
    if ($Value -match '[\s"]') {
        return [string]::Concat('"', $Value.Replace('"', '\"'), '"')
    }
    return $Value
}

$classpathGradleOut = $classpathPath
$gradleHome = Join-Path $env:USERPROFILE ".gradle"
$prepareCommand = "cd /d " + (Quote-CmdArg $projectDir) `
    + " && call " + (Quote-CmdArg $prepareGradle) `
    + " -g " + (Quote-CmdArg $gradleHome) `
    + " --offline classes writeMCMacroScannerClasspath " `
    + (Quote-CmdArg "-PmcmacroClasspathOut=$classpathGradleOut") `
    + " --console=plain"

Write-Host "Preparing scanner classpath..."
& $cmdExe /d /c $prepareCommand
if ($LASTEXITCODE -ne 0) {
    if (Test-Path $classpathPath) {
        Write-Host "Classpath prepare failed; reusing existing $classpathPath"
    } else {
        throw "Failed to compile scanner and write classpath."
    }
}
if (!(Test-Path $classpathPath)) {
    throw "Classpath file was not written: $classpathPath"
}
$scannerClasspath = Get-Content -Raw -Path $classpathPath
$scannerClasspath = $scannerClasspath.Trim()
if ([string]::IsNullOrWhiteSpace($scannerClasspath)) {
    throw "Classpath file is empty: $classpathPath"
}

$processes = @()
for ($i = 0; $i -lt $Shards; ++$i) {
    $shardName = "shard_{0:D3}" -f $i
    $outRelative = Join-Path $outDirPath "$shardName.jsonl"
    $stateRelative = Join-Path $outDirPath "$shardName.jsonl.state"
    $runDirPath = Join-Path $tmpRunRoot "mcmacro_portal_${safeOutDirName}_$shardName"
    $runDir = $runDirPath
    $statePath = Join-Path $outDirPath "$shardName.jsonl.state"
    $startSeed = $BaseSeed + $i
    New-Item -ItemType Directory -Force -Path (Join-Path $runDirPath "bootstrap") | Out-Null

    $arguments = @(
        "-cp",
        $scannerClasspath,
        "mcmacro.MCMacroStrongholdPortalDirectScanner",
        "--count",
        "$CountPerShard",
        "--out",
        $outRelative,
        "--state",
        $stateRelative,
        "--run-dir",
        $runDir,
        "--progress",
        "$Progress",
        "--stride",
        "$Shards",
        "--threads",
        "1"
    )
    if ($Reset -or !(Test-Path $statePath)) {
        $arguments += @("--start-seed", "$startSeed")
    }
    if ($Reset) {
        $arguments += "--reset-state"
    }

    $stdout = Join-Path $logDir "$shardName.out.log"
    $stderr = Join-Path $logDir "$shardName.err.log"
    $argFile = Join-Path $outDirPath "$shardName.javaargs"
    $cmdFile = Join-Path $outDirPath "$shardName.cmd"
    $exitFile = Join-Path $outDirPath "$shardName.exit"
    Set-Content -Path $argFile -Value (($arguments | ForEach-Object { Quote-JavaArg $_ }) -join $newline)
    $cmdLines = @(
        "@echo off",
        ("cd /d " + (Quote-CmdArg $projectDir)),
        ("call " + (Quote-CmdArg $javaExe) + " @" + (Quote-CmdArg $argFile)),
        ("if errorlevel 1 (echo 1> " + (Quote-CmdArg $exitFile) + ") else (echo 0> " + (Quote-CmdArg $exitFile) + ")"),
        "if errorlevel 1 exit /b 1",
        "exit /b 0"
    )
    Set-Content -Path $cmdFile -Value ($cmdLines -join $newline)
    $process = Start-Process `
        -FilePath $cmdExe `
        -ArgumentList @("/d", "/c", (Quote-CmdArg $cmdFile)) `
        -WindowStyle Hidden `
        -RedirectStandardOutput $stdout `
        -RedirectStandardError $stderr `
        -PassThru

    $processes += [pscustomobject]@{
        Shard = $i
        Name = $shardName
        Process = $process
        Out = Join-Path $outDirPath "$shardName.jsonl"
        State = $statePath
        Stdout = $stdout
        Stderr = $stderr
        ExitFile = $exitFile
    }
}

$failed = 0
foreach ($entry in $processes) {
    $entry.Process.WaitForExit()
    $entry.Process.Refresh()
    $exitCode = $entry.Process.ExitCode
    if (Test-Path $entry.ExitFile) {
        $rawExit = (Get-Content -Raw -Path $entry.ExitFile).Trim()
        if ($rawExit -match '^-?\d+$') {
            $exitCode = [int]$rawExit
        }
    }
    if ($exitCode -ne 0) {
        ++$failed
        Write-Host "Shard $($entry.Name) failed with exit code $exitCode. See $($entry.Stderr)"
    } else {
        Write-Host "Shard $($entry.Name) complete."
    }
}

Set-Content -Path $combinedPath -Value "" -NoNewline
$candidateCount = 0L
Get-ChildItem -Path $outDirPath -Filter "shard_*.jsonl" -File | Sort-Object Name | ForEach-Object {
    Select-String -Path $_.FullName -SimpleMatch '"kind":"mcmacro_12_eye_seed"' | ForEach-Object {
        Add-Content -Path $combinedPath -Value $_.Line
        ++$candidateCount
    }
}

$totalRequested = [int64]$Shards * [int64]$CountPerShard
Write-Host "Requested seed checks this run: $totalRequested"
Write-Host "Candidate rows in combined file: $candidateCount"
Write-Host "Combined candidate list: $combinedPath"

if ($failed -gt 0) {
    throw "$failed shard(s) failed."
}
