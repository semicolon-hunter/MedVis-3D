# =========================================
# compile_shaders.ps1
# Automatic Vulkan shader compilation
# =========================================

# Path to glslc via the VULKAN_SDK environment variable
$glslc = "$env:VULKAN_SDK\Bin\glslc.exe"

if (-not (Test-Path $glslc)) {
    Write-Host "Error: glslc not found! Make sure VULKAN_SDK is set." -ForegroundColor Red
    exit 1
}

# Folder containing shader source files (relative to the script)
$shaderDir = "$PSScriptRoot\Shaders"

if (-not (Test-Path $shaderDir)) {
    Write-Host "Error: Shaders folder not found: $shaderDir" -ForegroundColor Red
    exit 1
}

# Folder for compiled shaders
$outputDir = "$PSScriptRoot\compiled_shaders"
if (-not (Test-Path $outputDir)) {
    New-Item -ItemType Directory -Path $outputDir | Out-Null
}

Write-Host "Compiling shaders from $shaderDir → $outputDir" -ForegroundColor Cyan

# Searching for all shaders
Get-ChildItem $shaderDir -Include *.vert, *.frag, *.comp -Recurse | ForEach-Object {

    $inputFile = $_.FullName
    $outputFile = Join-Path $outputDir ($_.BaseName + ".spv")

    Write-Host "Compiling $($_.Name) → $($outputFile)" -ForegroundColor Yellow

    & $glslc "$inputFile" -o "$outputFile"

    if ($LASTEXITCODE -ne 0) {
        Write-Host "❌ Failed to compile $($_.Name)" -ForegroundColor Red
    } else {
        Write-Host "✅ Success" -ForegroundColor Green
    }
}

Write-Host "All shaders processed." -ForegroundColor Cyan