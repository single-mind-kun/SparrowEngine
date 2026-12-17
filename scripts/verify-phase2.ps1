[CmdletBinding()]
param(
    [ValidateSet("Compile", "Resources", "Bindings", "Frames", "Phase")]
    [string]$Stage = "Compile",
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"

function Invoke-Verification {
    param([string]$Program, [string[]]$Arguments)

    Write-Host "> $Program $($Arguments -join ' ')"
    if ($DryRun) {
        return
    }

    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed (exit $LASTEXITCODE)"
    }
}

Push-Location (Join-Path $PSScriptRoot "..")
try {
    Invoke-Verification cmake @("--preset", "windows-msvc")
    Invoke-Verification cmake @("--build", "--preset", "windows-msvc-debug")

    if ($Stage -eq "Compile") {
        return
    }

    $cpuFilter = @("-LE", "gpu|integration", "-E", "^(install|package)\.")
    $debugTests = @("--preset", "windows-msvc-debug")

    if ($Stage -eq "Phase") {
        $requiredTests = @("rhi.conformance-fake", "rhi.conformance-vulkan")
        Write-Host "> Check required CTest entries: $($requiredTests -join ', ')"
        if (-not $DryRun) {
            $manifest = & ctest @debugTests --show-only=json-v1
            if ($LASTEXITCODE -ne 0) {
                throw "Could not list CTest entries (exit $LASTEXITCODE)"
            }
            $registered = (ConvertFrom-Json -InputObject ($manifest -join "`n")).tests.name
            foreach ($name in $requiredTests) {
                if ($registered -cnotcontains $name) {
                    throw "Required Phase 2 test is missing: $name"
                }
            }
        }
        Invoke-Verification ctest ($debugTests + @("-E", "^(install|package)\."))
        Invoke-Verification cmake @("--build", "--preset", "windows-msvc-release")
        Invoke-Verification ctest @("--preset", "windows-msvc-release")
        Invoke-Verification openspec.cmd @("validate", "--all", "--strict", "--no-interactive")
        Write-Host "> Run SandBox for 300 frames from a fresh extraction of the Release CTest ZIP"
        if ($DryRun) {
            return
        }

        $archives = @(Get-ChildItem -LiteralPath "build/windows-msvc/_package/Release" -Filter "*.zip" -File)
        if ($archives.Count -ne 1) {
            throw "Expected one Release ZIP produced by package.zip, found $($archives.Count)"
        }

        $tempDir = (Resolve-Path -LiteralPath ([System.IO.Path]::GetTempPath())).ProviderPath
        $folderName = "sparrow-phase2-" + [guid]::NewGuid().ToString("N")
        $deployDir = Join-Path $tempDir $folderName
        New-Item -ItemType Directory -Path $deployDir | Out-Null
        try {
            Expand-Archive -LiteralPath $archives[0].FullName -DestinationPath $deployDir
            $sandboxes = @(Get-ChildItem -LiteralPath $deployDir -Recurse -Filter "SandBox.exe" -File)
            if ($sandboxes.Count -ne 1) {
                throw "Expected one packaged SandBox executable, found $($sandboxes.Count)"
            }
            Push-Location $deployDir
            try {
                Invoke-Verification $sandboxes[0].FullName @("--frames", "300")
            } finally {
                Pop-Location
            }
        } finally {
            $resolvedDeployDir = (Resolve-Path -LiteralPath $deployDir).ProviderPath
            if ($resolvedDeployDir -eq $deployDir -and (Split-Path -Parent $resolvedDeployDir) -eq $tempDir) {
                Remove-Item -LiteralPath $resolvedDeployDir -Recurse -Force
            }
        }
        return
    }

    Invoke-Verification ctest ($debugTests + $cpuFilter)

    $gpuTests = switch ($Stage) {
        "Resources" { "vulkan.offscreen-render-smoke"; "application.mvp-triangle-smoke" }
        "Bindings" { "vulkan.descriptor-draw-smoke"; "vulkan.offscreen-render-smoke" }
        "Frames" { "vulkan.upload-barrier-smoke"; "application.sandbox-300-frames"; "application.resize-smoke" }
    }
    foreach ($testName in $gpuTests) {
        # Exact matching and the preset's no-tests error catch a missing smoke.
        $testPattern = "^" + [regex]::Escape($testName) + "$"
        Invoke-Verification ctest ($debugTests + @("-R", $testPattern))
    }
} finally {
    Pop-Location
}
