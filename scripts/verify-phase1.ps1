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
    @{ Name = "Install & package";      Command = 'ctest --preset windows-msvc-debug -L "install|package" -LE gpu' },
    @{ Name = "Build Release";          Command = "cmake --build --preset windows-msvc-release" },
    @{ Name = "Release CPU";            Command = 'ctest --preset windows-msvc-release -L "unit|contract|architecture" -LE "gpu|integration"' }
)

if (-not $SkipGpu) {
    $phases += @(
        @{ Name = "GPU 300 frames";     Command = "ctest --preset windows-msvc-debug -R application.sandbox-300-frames" },
        @{ Name = "Missing asset";      Command = "ctest --preset windows-msvc-debug -R install.missing-asset" },
        @{ Name = "Resize smoke";       Command = "ctest --preset windows-msvc-debug -R application.resize-smoke" }
    )
} else {
    Write-Host "GPU phases skipped by -SkipGpu"
}

$phases += @(
    @{ Name = "Strict validate";        Command = "openspec validate --all --strict --no-interactive" }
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

# --- Deployable package acceptance (Release, GPU) ---
# Installs + packages Release, extracts to a clean temp dir outside the source
# and build trees, and runs the fixed-frame smoke to prove the artifact is
# relocatable and independent of source/build absolute paths.
if ($DryRun) {
    Write-Host "=== Deployable package (Release) ==="
    Write-Host "  (dry-run) build Release + cpack + extract to temp + SandBox --frames 300"
} elseif (-not $SkipGpu) {
    $deployRoot = Join-Path $env:TEMP ("sparrow-deploy-" + [guid]::NewGuid().ToString("N"))
    try {
        Write-Host "=== Deployable package (Release) ==="
        Invoke-Expression "cpack --preset windows-msvc-release"
        if ($LASTEXITCODE -ne 0) { throw "cpack failed (exit $LASTEXITCODE)" }

        $zip = Join-Path (Get-Location) "build/windows-msvc/SparrowEngine-0.1.0-Windows-x64.zip"
        if (-not (Test-Path $zip)) { throw "package missing: $zip" }

        New-Item -ItemType Directory -Path $deployRoot | Out-Null
        Expand-Archive -Path $zip -DestinationPath $deployRoot

        $sandbox = Get-ChildItem -Path $deployRoot -Recurse -Filter "SandBox.exe" | Select-Object -First 1
        if (-not $sandbox) { throw "SandBox.exe not found in extracted package" }

        Push-Location $deployRoot
        & $sandbox.FullName --frames 300
        $code = $LASTEXITCODE
        Pop-Location
        if ($code -ne 0) { throw "deployed SandBox smoke failed (exit $code)" }

        Write-Host "Deployable package smoke passed."
    } finally {
        if (Test-Path $deployRoot) { Remove-Item -Recurse -Force $deployRoot }
    }
} else {
    Write-Host "Deployable package phase skipped by -SkipGpu"
}

Write-Host "Phase 1 verification complete."
