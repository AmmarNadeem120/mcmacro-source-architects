param(
    [string]$Url = "https://minecraft-seed-finder.vercel.app/",
    [string]$Out = "seed_finder_12_eye_candidates.jsonl",
    [double]$MinConfidence = 0.0,
    [string]$MinJavaVersion = "1.21",
    [switch]$AllJavaVersions,
    [switch]$IncludeUnknownJavaVersion,
    [switch]$Reset,
    [switch]$KeepBundle
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$outPath = if ([System.IO.Path]::IsPathRooted($Out)) { $Out } else { Join-Path $root $Out }
$tmpHtml = Join-Path $root "seed_finder_page.tmp.html"
$tmpChunk = Join-Path $root "seed_finder_page_chunk.tmp.js"

if ($Reset -and (Test-Path $outPath)) {
    Remove-Item -LiteralPath $outPath
}

function Convert-MinecraftVersionParts {
    param([string]$VersionText)
    if ([string]::IsNullOrWhiteSpace($VersionText)) {
        return $null
    }
    $match = [regex]::Match($VersionText, '(\d+)(?:\.(\d+))?(?:\.(\d+))?')
    if (-not $match.Success) {
        return $null
    }
    return @(
        [int]$match.Groups[1].Value,
        $(if ($match.Groups[2].Success) { [int]$match.Groups[2].Value } else { 0 }),
        $(if ($match.Groups[3].Success) { [int]$match.Groups[3].Value } else { 0 })
    )
}

function Test-MinecraftVersionAtLeast {
    param(
        [string]$VersionText,
        [string]$MinimumText
    )
    $version = Convert-MinecraftVersionParts $VersionText
    $minimum = Convert-MinecraftVersionParts $MinimumText
    if ($null -eq $version -or $null -eq $minimum) {
        return $false
    }
    for ($i = 0; $i -lt 3; $i++) {
        if ($version[$i] -gt $minimum[$i]) {
            return $true
        }
        if ($version[$i] -lt $minimum[$i]) {
            return $false
        }
    }
    return $true
}

Write-Host "Downloading Minecraft Seed Finder catalog page..."
$html = (Invoke-WebRequest -UseBasicParsing -Uri $Url).Content
Set-Content -LiteralPath $tmpHtml -Value $html -NoNewline

$chunkMatch = [regex]::Match($html, "_next/static/chunks/app/page-[^`"']+\.js")
if (-not $chunkMatch.Success) {
    throw "Could not find the Next.js page chunk in $Url"
}

$base = [Uri]$Url
$chunkUri = [Uri]::new($base, "/" + $chunkMatch.Value)
Write-Host "Downloading embedded seed catalog chunk..."
$js = (Invoke-WebRequest -UseBasicParsing -Uri $chunkUri.AbsoluteUri).Content
Set-Content -LiteralPath $tmpChunk -Value $js -NoNewline

$catalogMatch = [regex]::Match($js, "JSON\.parse\('(?<json>(?:\\.|[^'])*)'\)")
if (-not $catalogMatch.Success) {
    throw "Could not find the embedded seed JSON catalog in $($chunkUri.AbsoluteUri)"
}

$catalog = $catalogMatch.Groups["json"].Value
$objectRegex = [regex]::new('\{.*?\}(?=,\{\"id\":|\]$)', [System.Text.RegularExpressions.RegexOptions]::Singleline)
$objects = $objectRegex.Matches($catalog)

New-Item -ItemType Directory -Force -Path (Split-Path -Parent $outPath) | Out-Null
$writer = [System.IO.StreamWriter]::new($outPath, $false, [System.Text.UTF8Encoding]::new($false))
$count = 0
$versionSkipped = 0
$unknownVersionSkipped = 0
try {
    foreach ($match in $objects) {
        $obj = $match.Value
        $seedMatch = [regex]::Match($obj, '"seed":"(?<v>-?\d+)"')
        if (-not $seedMatch.Success) {
            continue
        }
        $titleMatch = [regex]::Match($obj, '"title":"(?<v>(?:\\.|[^"])*)"')
        $categoryMatch = [regex]::Match($obj, '"category":"(?<v>[^"]*)"')
        $confidenceMatch = [regex]::Match($obj, '"confidence":(?<v>-?\d+(?:\.\d+)?)')
        $javaMatch = [regex]::Match($obj, '"version":\{.*?"java":"(?<v>(?:\\.|[^"])*)"', [System.Text.RegularExpressions.RegexOptions]::Singleline)
        $sourceMatch = [regex]::Match($obj, '"sourceUrl":"(?<v>(?:\\.|[^"])*)"')

        $category = if ($categoryMatch.Success) { $categoryMatch.Groups["v"].Value } else { "" }
        $title = if ($titleMatch.Success) { $titleMatch.Groups["v"].Value } else { "" }
        if ($category -ne "end_portal_12eye" -and $title -notlike "*12-Eye*") {
            continue
        }

        $confidence = if ($confidenceMatch.Success) { [double]::Parse($confidenceMatch.Groups["v"].Value, [Globalization.CultureInfo]::InvariantCulture) } else { 0.0 }
        if ($confidence -lt $MinConfidence) {
            continue
        }

        $seed = $seedMatch.Groups["v"].Value
        $java = if ($javaMatch.Success) { $javaMatch.Groups["v"].Value } else { "" }
        if (-not $AllJavaVersions) {
            if ([string]::IsNullOrWhiteSpace($java)) {
                if (-not $IncludeUnknownJavaVersion) {
                    $unknownVersionSkipped++
                    continue
                }
            } elseif (-not (Test-MinecraftVersionAtLeast $java $MinJavaVersion)) {
                $versionSkipped++
                continue
            }
        }
        $source = if ($sourceMatch.Success) { $sourceMatch.Groups["v"].Value } else { $Url }
        $titleEsc = $title.Replace('\', '\\').Replace('"', '\"')
        $javaEsc = $java.Replace('\', '\\').Replace('"', '\"')
        $sourceEsc = $source.Replace('\', '\\').Replace('"', '\"')

        $writer.WriteLine("{""kind"":""mcmacro_seed_finder_12_eye_seed"",""seed"":$seed,""title"":""$titleEsc"",""category"":""$category"",""java_version"":""$javaEsc"",""confidence"":$($confidence.ToString([Globalization.CultureInfo]::InvariantCulture)),""source"":""minecraft-seed-finder"",""source_url"":""$sourceEsc""}")
        $count++
    }
} finally {
    $writer.Dispose()
}

if (-not $KeepBundle) {
    Remove-Item -LiteralPath $tmpHtml, $tmpChunk -ErrorAction SilentlyContinue
}

if ($AllJavaVersions) {
    Write-Host "Wrote $count Minecraft Seed Finder 12-eye candidates to $outPath (all Java versions included)"
} else {
    Write-Host "Wrote $count Minecraft Seed Finder 12-eye candidates to $outPath (Java $MinJavaVersion+ only)"
    Write-Host "Skipped $versionSkipped older-version candidates and $unknownVersionSkipped unknown-version candidates."
}
