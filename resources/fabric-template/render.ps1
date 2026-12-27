<#
.SYNOPSIS
    Render the XCL work Fabric 1.20.1 template into a ready-to-build mod project.
.DESCRIPTION
    Copies .\template to -Destination and replaces every __PLACEHOLDER__ token.
    Also moves the Java package directory and the assets/<modid> directory into place.
    Use PowerShell 7 (pwsh) or Windows PowerShell 5.1. The script is ASCII-only.
.EXAMPLE
    pwsh -File render.ps1 -Destination D:\my-mod -ModName "My Mod" -ModId mymod `
        -ModVersion 1.0.0 -MavenGroup com.example -PackageName com.example.mymod `
        -MainClass MyMod -Description "My first Fabric mod."
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Destination,
    [Parameter(Mandatory = $true)][string]$ModName,
    [Parameter(Mandatory = $true)][string]$ModId,
    [string]$ModVersion = '1.0.0',
    [Parameter(Mandatory = $true)][string]$MavenGroup,
    [Parameter(Mandatory = $true)][string]$PackageName,
    [Parameter(Mandatory = $true)][string]$MainClass,
    [string]$Description = 'A Fabric mod for Minecraft 1.20.1.'
)

$ErrorActionPreference = 'Stop'

function Assert-Match([string]$Value, [string]$Pattern, [string]$Label) {
    if ($Value -notmatch $Pattern) {
        throw "$Label is invalid: '$Value'. Expected pattern: $Pattern"
    }
}

Assert-Match $ModId '^[a-z][a-z0-9_-]{1,63}$' 'ModId (lowercase, 2-64 chars: a-z 0-9 _ -)'
Assert-Match $ModVersion '^[0-9][0-9A-Za-z._+-]*$' 'ModVersion (e.g. 1.0.0)'
Assert-Match $MavenGroup '^[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_][A-Za-z0-9_]*)*$' 'MavenGroup (e.g. com.example)'
Assert-Match $PackageName '^[a-z_][a-z0-9_]*(\.[a-z_][a-z0-9_]*)+$' 'PackageName (lowercase, e.g. com.example.mymod)'
Assert-Match $MainClass '^[A-Z][A-Za-z0-9_]*$' 'MainClass (PascalCase, e.g. MyMod)'
if ([string]::IsNullOrWhiteSpace($ModName)) { throw 'ModName must not be empty.' }
if ($ModName -match '[\r\n\t]') { throw 'ModName must be a single line.' }

$templateDir = Join-Path $PSScriptRoot 'template'
if (-not (Test-Path -LiteralPath $templateDir)) {
    throw "Template directory not found: $templateDir"
}

$destFull = [IO.Path]::GetFullPath($Destination)
if (Test-Path -LiteralPath $destFull) {
    $existing = @(Get-ChildItem -LiteralPath $destFull -Force -ErrorAction SilentlyContinue)
    if ($existing.Count -gt 0) {
        throw "Destination already exists and is not empty: $destFull"
    }
} else {
    New-Item -ItemType Directory -Path $destFull -Force | Out-Null
}

Copy-Item -Path (Join-Path $templateDir '*') -Destination $destFull -Recurse -Force

# --- move Java package directory: src/main/java/__PACKAGE_PATH__ -> src/main/java/<package path> ---
$javaRoot = Join-Path $destFull 'src\main\java'
$oldPkgDir = Join-Path $javaRoot '__PACKAGE_PATH__'
$newPkgDir = Join-Path $javaRoot ($PackageName.Replace('.', '\'))
$newPkgParent = Split-Path -Parent $newPkgDir
if (-not (Test-Path -LiteralPath $newPkgParent)) {
    New-Item -ItemType Directory -Path $newPkgParent -Force | Out-Null
}
Move-Item -LiteralPath $oldPkgDir -Destination $newPkgDir
Rename-Item -LiteralPath (Join-Path $newPkgDir '__MAIN_CLASS__.java') -NewName "$MainClass.java"

# --- move assets directory: assets/__MOD_ID__ -> assets/<modid> ---
$assetsRoot = Join-Path $destFull 'src\main\resources\assets'
Move-Item -LiteralPath (Join-Path $assetsRoot '__MOD_ID__') -Destination (Join-Path $assetsRoot $ModId)

function ConvertTo-JsonText([string]$Value) {
    return $Value.Replace('\', '\\').Replace('"', '\"').Replace("`r", '\r').Replace("`n", '\n').Replace("`t", '\t')
}

$tokens = [ordered]@{
    '__MAIN_CLASS_FQN__' = "$PackageName.$MainClass"
    '__PACKAGE_PATH__'   = $PackageName.Replace('.', '/')
    '__PACKAGE__'        = $PackageName
    '__MAIN_CLASS__'     = $MainClass
    '__MOD_DESCRIPTION__'= $Description
    '__MOD_NAME__'       = $ModName
    '__MOD_ID__'         = $ModId
    '__MOD_VERSION__'    = $ModVersion
    '__MAVEN_GROUP__'    = $MavenGroup
}

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$textFiles = @(Get-ChildItem -LiteralPath $destFull -Recurse -File | Where-Object {
    $_.Extension -notin @('.jar', '.png', '.ico', '.zip')
})
foreach ($file in $textFiles) {
    $text = [IO.File]::ReadAllText($file.FullName, [Text.Encoding]::UTF8)
    $isJson = ($file.Extension -eq '.json')
    foreach ($token in $tokens.Keys) {
        $value = $tokens[$token]
        if ($isJson -and $token -in @('__MOD_NAME__', '__MOD_DESCRIPTION__')) {
            $value = ConvertTo-JsonText $value
        }
        $text = $text.Replace($token, $value)
    }
    [IO.File]::WriteAllText($file.FullName, $text, $utf8NoBom)
}

# --- validation: no tokens left, JSON files parse ---
$leftover = @()
foreach ($file in $textFiles) {
    $m = Select-String -LiteralPath $file.FullName -Pattern '__[A-Z][A-Z0-9_]*__' -AllMatches
    if ($m) { $leftover += "$($file.FullName): $($m.Matches[0].Value)" }
}
if ($leftover.Count -gt 0) {
    throw ("Unresolved placeholders remain:`n" + ($leftover -join "`n"))
}
foreach ($jsonFile in @(Get-ChildItem -LiteralPath $destFull -Recurse -Filter '*.json' -File)) {
    try {
        Get-Content -LiteralPath $jsonFile.FullName -Raw -Encoding UTF8 | ConvertFrom-Json | Out-Null
    } catch {
        throw "Invalid JSON after rendering: $($jsonFile.FullName): $($_.Exception.Message)"
    }
}

Write-Host "Rendered Fabric 1.20.1 project: $destFull"
Write-Host "  mod id      : $ModId"
Write-Host "  main class  : $PackageName.$MainClass"
Write-Host "  version     : $ModVersion"
Write-Host "  next steps  : cd `"$destFull`"; .\gradlew.bat build --no-daemon"
Write-Host "  output jar  : build\libs\$ModId-$ModVersion.jar"
