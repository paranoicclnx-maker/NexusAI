$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Python = Join-Path $Root ".venv\Scripts\python.exe"

if (-not (Test-Path $Python)) {
    py -3 -m venv (Join-Path $Root ".venv")
}

& $Python -m pip install --upgrade pip
& $Python -m pip install -r (Join-Path $PSScriptRoot "requirements.txt")

Write-Host ""
Write-Host "Python dependencies installed."
Write-Host "Download vosk-model-small-ru-0.22 from https://alphacephei.com/vosk/models"
Write-Host "Extract its contents into: $(Join-Path $PSScriptRoot 'model')"
