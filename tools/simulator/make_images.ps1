# Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
# Adapted for Fireplace. Builds the simulator, runs the scripted demo and writes docs/images/*.
# Needs CMake, a C++17 compiler and ImageMagick (magick) on PATH.
$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$buildDir = Join-Path $repoRoot 'build'
$frameDir = Join-Path $PSScriptRoot 'frames'
$imageDir = Join-Path $repoRoot 'docs/images'
New-Item -ItemType Directory -Force -Path $imageDir | Out-Null

cmake -S $repoRoot -B $buildDir
if ($LASTEXITCODE) { throw 'CMake configure failed' }
cmake --build $buildDir --config Release
if ($LASTEXITCODE) { throw 'CMake build failed' }

$simExe = Join-Path $buildDir 'tools/simulator/Release/scene_sim.exe'
if (-not (Test-Path -LiteralPath $simExe)) { $simExe = Join-Path $buildDir 'tools/simulator/scene_sim.exe' }
& $simExe $frameDir
if ($LASTEXITCODE) { throw 'Simulation failed' }

# A shared palette keeps the brickwork steady as the fire changes shape.
$frames = 0..159 | ForEach-Object { Join-Path $frameDir ("frame-{0:D3}.ppm" -f $_) }
$palette = Join-Path $frameDir 'palette.png'
magick $frames[0] $frames[90] -append +dither -colors 96 -unique-colors $palette
if ($LASTEXITCODE) { throw 'Palette generation failed' }
magick -limit thread 3 -delay 5 -loop 0 @frames +dither -remap $palette -fuzz 6% -layers OptimizeTransparency (Join-Path $imageDir 'demo.gif')
if ($LASTEXITCODE) { throw 'GIF encoding failed' }

# Crop the 2x display from the simulated enclosure.
magick -limit thread 3 -delay 5 -loop 0 @frames -crop 480x270+48+48 +repage +dither -remap $palette -fuzz 6% -layers OptimizeTransparency (Join-Path $imageDir 'fireplace.gif')
if ($LASTEXITCODE) { throw 'Fireplace GIF encoding failed' }

foreach ($still in @('scene', 'action', 'themes', 'device')) {
    magick (Join-Path $frameDir "$still.ppm") (Join-Path $imageDir "$still.png")
    if ($LASTEXITCODE) { throw "PNG encoding failed: $still" }
}
Get-ChildItem -LiteralPath $imageDir | Select-Object Name, Length
