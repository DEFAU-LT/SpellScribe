<#
.SYNOPSIS
    Packs the release archive with its FOMOD installer: build\SpellScribe-<version>.zip
    Build first (build.cmd). Layout of the archive:
        fomod\               info.xml, ModuleConfig.xml, images (the installer)
        Core\                always installed: dist\ (plugin file, textures) and the SKSE plugin
        Codex Classic\       one of these two, the player's pick: SKSE\Plugins\SpellScribe_Codex.ini
        Codex Fibonacci\
#>
param([ValidateSet("release", "debug")] [string]$Preset = "release")
$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $RepoRoot

# Copies every file under $From into $To, keeping the folders (merges into folders already there).
function Copy-Tree([string]$From, [string]$To) {
    $root = (Resolve-Path $From).Path.TrimEnd('\')
    Get-ChildItem $root -Recurse -File | ForEach-Object {
        $target = Join-Path $To $_.FullName.Substring($root.Length + 1)
        New-Item -ItemType Directory -Force (Split-Path -Parent $target) | Out-Null
        Copy-Item -LiteralPath $_.FullName -Destination $target -Force
    }
}

$version = (Select-String -Path CMakeLists.txt -Pattern 'project\(SpellScribe VERSION ([0-9.]+)').Matches[0].Groups[1].Value
$dll = "build\$Preset\SpellScribe.dll"
if (-not (Test-Path $dll)) { throw "$dll not found - run build.cmd first." }

$stage = "build\package"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path "$stage\Core\SKSE\Plugins", "$stage\fomod" | Out-Null
Copy-Tree "dist" "$stage\Core"
Copy-Item $dll "$stage\Core\SKSE\Plugins"
Copy-Item "fomod\info.xml", "fomod\ModuleConfig.xml" "$stage\fomod"
Copy-Tree "fomod\images" "$stage\fomod\images"
Copy-Tree "fomod\options" $stage

# the fomod's version from CMakeLists.txt
$info = "$stage\fomod\info.xml"
(Get-Content $info -Raw) -replace '<Version>[^<]*</Version>', "<Version>$version</Version>" | Set-Content $info -Encoding UTF8

$zip = "build\SpellScribe-$version.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Write-Host "Packed $((Resolve-Path $zip).Path)" -ForegroundColor Green
