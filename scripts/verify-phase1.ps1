param(
    [switch]$SkipGpu,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"

$phases = @(
    @{ Name = "Configure (Debug)";      Command = "cmake --preset windows-msvc" },
    @{ Name = "Build Debug";            Command = "cmake --build --preset windows-msvc-debug" },
    @{ Name = "CPU tests";              Command = 'ctest --preset windows-msvc-debug -L "unit|contract|architecture" -LE "gpu|integration"' },
    @{ Name = "Architecture";           Command = "ctest --preset windows-msvc-debug -L architecture" },
    @{ Name = "Build Release";          Command = "cmake --build --preset windows-msvc-release" },
    @{ Name = "Release CPU";            Command = 'ctest --preset windows-msvc-release -L "unit|contract|architecture" -LE "gpu|integration"' }
)

if (-not $SkipGpu) {
    $phases += @(
        @{ Name = "GPU 300 frames";     Command = "ctest --preset windows-msvc-debug -R application.sandbox-300-frames" },
        @{ Name = "Resize smoke";       Command = "ctest --preset windows-msvc-debug -R application.resize-smoke" }
    )
} else {
    Write-Host "GPU phases skipped by -SkipGpu"
}

$phases += @(
    @{ Name = "Strict validate";        Command = "openspec validate --strict --no-interactive" }
)

foreach ($phase in $phases) {
    Write-Host "=== $($phase.Name) ==="
    if ($DryRun) {
        Write-Host "  (dry-run) $($phase.Command)"
        continue
    }
    Invoke-Expression $phase.Command
    if ($LASTEXITCODE -ne 0) {
        throw "Phase failed: $($phase.Name) (exit $LASTEXITCODE)"
    }
}

Write-Host "Phase 1 verification complete."
