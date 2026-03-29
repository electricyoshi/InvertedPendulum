param(
    [Parameter(Mandatory = $true)][string]$Image,
    [string]$Device = "R7FA4M1AB3CFM"
)

if (-not (Test-Path $Image)) {
    Write-Error "Image not found: $Image"
    exit 1
}

$rfp = Get-Command RenesasFlashProgrammerCLI -ErrorAction SilentlyContinue
if (-not $rfp) {
    Write-Error "RenesasFlashProgrammerCLI not found in PATH."
    Write-Error "Install Renesas Flash Programmer CLI and re-run."
    exit 1
}

if (-not $env:RFP_PROJECT_PATH) {
    Write-Error "Set RFP_PROJECT_PATH to your Renesas Flash Programmer project/profile path."
    exit 1
}

Write-Host "Flashing over USB using Renesas Flash Programmer CLI..."
& $rfp.Source `
    -project $env:RFP_PROJECT_PATH `
    -device $Device `
    -action Program `
    -file (Resolve-Path $Image)

exit $LASTEXITCODE
