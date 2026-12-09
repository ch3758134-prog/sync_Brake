# Build, validate, program PFlash, verify and reset the isolated LE05 EVB.
# The local OpenOCD root is configured outside version control.
param([string]$OpenOcdRoot = $env:YTMICRO_OPENOCD_ROOT)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$local = Join-Path $repo '.vscode/openocd.local.txt'
$hex = 'build/gcc-debug/output/BrakeSync_Base.hex'
$bin = 'build/gcc-debug/output/BrakeSync_Base.bin'

try {
    if ([string]::IsNullOrWhiteSpace($OpenOcdRoot) -and (Test-Path -LiteralPath $local)) {
        $OpenOcdRoot = (Get-Content -LiteralPath $local -Raw).Trim()
    }
    if ([string]::IsNullOrWhiteSpace($OpenOcdRoot)) {
        $app = Get-Command openocd.exe -CommandType Application -ErrorAction SilentlyContinue
        if ($app) {
            $OpenOcdRoot = Split-Path -Parent $app.Source
        }
    }
    if ([string]::IsNullOrWhiteSpace($OpenOcdRoot)) {
        throw 'Set .vscode/openocd.local.txt to the YTMicro OpenOCD directory.'
    }

    $OpenOcdRoot = (Resolve-Path -LiteralPath $OpenOcdRoot).Path
    foreach ($name in @('openocd.exe', 'interface/stlink.cfg', 'target/ytmicro.cfg', 'YTMicro')) {
        if (-not (Test-Path -LiteralPath (Join-Path $OpenOcdRoot $name))) {
            throw "Missing YTMicro OpenOCD input: $name"
        }
    }
    $exe = Join-Path $OpenOcdRoot 'openocd.exe'

    Push-Location -LiteralPath $repo
    try {
        Write-Host '[1/3] Configure GCC Debug'
        & cmake --preset gcc-debug
        if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed; flash skipped.' }

        # Force the existing export + image verifier to rerun even if objects are current.
        # Only remove generated image files, never project sources or Keil settings.
        foreach ($image in @($hex, $bin)) {
            if (Test-Path -LiteralPath $image) {
                Remove-Item -LiteralPath $image -ErrorAction Stop
            }
        }

        Write-Host '[2/3] Build and validate image'
        & cmake --build --preset gcc-debug
        if ($LASTEXITCODE -ne 0) { throw 'Build/image validation failed; flash skipped.' }
        if (-not (Test-Path -LiteralPath $hex -PathType Leaf) -or
            -not (Test-Path -LiteralPath $bin -PathType Leaf)) {
            throw 'Validated image output missing; flash skipped.'
        }

        Write-Host '[3/3] Program, verify and reset via ST-LINK'
        & $exe -s $OpenOcdRoot -f interface/stlink.cfg `
            -c 'set DEVICE YTM32B1LE05' -c 'set ADAPTER_SPEED 1000' `
            -f target/ytmicro.cfg -c "program $hex verify reset exit"
        if ($LASTEXITCODE -ne 0) { throw "OpenOCD failed with exit code $LASTEXITCODE." }
        Write-Host 'BUILD AND FLASH PASS (OpenOCD exit 0); check target operation.'
    }
    finally {
        Pop-Location
    }
}
catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
