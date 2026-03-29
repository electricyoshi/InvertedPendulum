param(
    [Parameter(Mandatory = $true)][string]$Image,
    [string]$Target = "r7fa4m1ab"
)

if (-not (Test-Path $Image)) {
    Write-Error "Image not found: $Image"
    exit 1
}

$pyocd = Get-Command pyocd -ErrorAction SilentlyContinue
if ($pyocd) {
    Write-Host "Flashing over SWD using pyOCD..."
    & $pyocd.Source flash $Image --target $Target
    exit $LASTEXITCODE
}

$openocd = Get-Command openocd -ErrorAction SilentlyContinue
if ($openocd -and $env:OPENOCD_CFG) {
    Write-Host "Flashing over SWD using OpenOCD..."
    & $openocd.Source -f $env:OPENOCD_CFG -c "program $Image verify reset exit"
    exit $LASTEXITCODE
}

Write-Error "No supported SWD flash tool found. Install pyocd or openocd."
if (-not $env:OPENOCD_CFG) {
    Write-Error "If using openocd, set OPENOCD_CFG to your board config path."
}
exit 1
