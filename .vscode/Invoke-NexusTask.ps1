param(
    [Parameter(Mandatory = $true)][ValidateSet('Build', 'Debug')][string]$Action,
    [Parameter(Mandatory = $true)][string]$ProjectFile,
    [ValidateSet('Debug', 'Develop', 'Release')][string]$Configuration = 'Release',
    [ValidateSet('Editor', 'Runtime')][string]$Kind = 'Editor',
    [ValidateRange(1, 65535)][int]$DebugPort = 55555
)

$ErrorActionPreference = 'Stop'
$ProjectFile = (Resolve-Path -LiteralPath $ProjectFile).ProviderPath
$project = Get-Content -LiteralPath $ProjectFile -Raw -Encoding UTF8 | ConvertFrom-Json
$engine = $project.engine
$localProps = Join-Path (Split-Path -Parent $ProjectFile) 'Nexus.Engine.local.props'
$manifest = $env:NEXUS_ENGINE_MANIFEST

if (-not $manifest -and (Test-Path -LiteralPath $localProps -PathType Leaf)) {
    # The SDK writes an escaped MSBuild property to this file.
    [xml]$props = Get-Content -LiteralPath $localProps -Raw -Encoding UTF8
    $property = $props.SelectSingleNode("//*[local-name()='NexusEngineManifest']")
    if ($property) {
        $localManifest = [uri]::UnescapeDataString($property.InnerText)
        if ($localManifest -and (Test-Path -LiteralPath $localManifest -PathType Leaf)) {
            $localEngine = Get-Content -LiteralPath $localManifest -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($localEngine.id -ceq $engine.id -and $localEngine.association -ceq $engine.association -and
                (-not $engine.version -or $localEngine.version -ceq $engine.version) -and
                $localEngine.configuration -ceq $Configuration) {
                $manifest = $localManifest
            }
        }
    }
}

if (-not $manifest) {
    $registryPath = Join-Path $env:LOCALAPPDATA 'NexusEngine/Engines/Registry.json'
    if (Test-Path -LiteralPath $registryPath -PathType Leaf) {
        $registry = Get-Content -LiteralPath $registryPath -Raw -Encoding UTF8 | ConvertFrom-Json
        $matches = @($registry.engines | Where-Object {
            $_.id -ceq $engine.id -and $_.association -ceq $engine.association -and
            (-not $engine.version -or $_.version -ceq $engine.version) -and
            $_.configuration -ceq $Configuration -and $_.manifest -and
            (Test-Path -LiteralPath $_.manifest -PathType Leaf)
        })
        $preferred = $matches | Where-Object { $_.manifest -eq $registry.default } | Select-Object -First 1
        if ($preferred) {
            $manifest = $preferred.manifest
        } elseif ($matches.Count -eq 1) {
            $manifest = $matches[0].manifest
        }
    }
}

if (-not $manifest) {
    throw "Could not select a registered Nexus engine for $($engine.id) $($engine.version) ($($engine.association), $Configuration). Install/register it or set NEXUS_ENGINE_MANIFEST to a matching .nxengine file."
}

$manifest = (Resolve-Path -LiteralPath $manifest).ProviderPath
$selected = Get-Content -LiteralPath $manifest -Raw -Encoding UTF8 | ConvertFrom-Json
if ($selected.id -cne $engine.id -or $selected.association -cne $engine.association -or
    ($engine.version -and $selected.version -cne $engine.version) -or $selected.configuration -cne $Configuration) {
    throw "Engine manifest '$manifest' does not match the project association and $Configuration configuration."
}

$sdk = Join-Path (Split-Path -Parent $manifest) $selected.paths.sdk
$parameters = @{
    ProjectFile = $ProjectFile
    EngineManifest = $manifest
    Configuration = $Configuration
    Kind = $Kind
}
if ($Action -eq 'Build') {
    $tool = Join-Path $sdk 'Tools/Project/Build-Game.ps1'
} else {
    $tool = Join-Path $sdk 'Tools/Project/Start-CSharpDebug.ps1'
    $parameters.DebugPort = $DebugPort
}
if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) {
    throw "Nexus SDK tool was not found: $tool"
}

$LASTEXITCODE = 0
& $tool @parameters
exit $LASTEXITCODE
