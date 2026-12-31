<#
.SYNOPSIS
    Idempotently patches FL Studio's Arturia MiniLab 3 script (MiniLab3Plugin.py)
    so focusing "Grid Pulse" automatically maps all 8 knobs and 4 faders.
#>

$ErrorActionPreference = "Stop"

$docs = [Environment]::GetFolderPath("MyDocuments")
$candidates = @(
    (Join-Path $docs "Image-Line\FL Studio\Settings\Hardware\Arturia\MiniLab3\MiniLab3Plugin.py"),
    (Join-Path $docs "Image-Line\FL Studio\Settings\Hardware\Arturia MiniLab 3\MiniLab3Plugin.py"),
    "C:\Program Files\Image-Line\FL Studio 2025\System\Hardware specific\Arturia MiniLab 3\MiniLab3Plugin.py",
    "C:\Program Files\Image-Line\FL Studio 2024\System\Hardware specific\Arturia MiniLab 3\MiniLab3Plugin.py",
    "C:\Program Files\Image-Line\FL Studio 21\System\Hardware specific\Arturia MiniLab 3\MiniLab3Plugin.py"
)

$targetFile = $null
foreach ($path in $candidates) {
    if (Test-Path $path) {
        $targetFile = $path
        break
    }
}

if (-not $targetFile) {
    # Fallback search inside Documents\Image-Line\FL Studio\Settings\Hardware
    $hwDir = Join-Path $docs "Image-Line\FL Studio\Settings\Hardware"
    if (Test-Path $hwDir) {
        $found = Get-ChildItem -Path $hwDir -Filter "MiniLab3Plugin.py" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { $targetFile = $found.FullName }
    }
}

if (-not $targetFile) {
    Write-Host "[INFO] Could not locate MiniLab3Plugin.py automatically." -ForegroundColor Yellow
    Write-Host "You can still use Grid Pulse with MiniLab 3 directly in Arturia/User Mode or via MIDI Learn," -ForegroundColor Cyan
    Write-Host "or paste flstudio\MiniLab3Plugin_GridPulse.py manually into your MiniLab3Plugin.py file." -ForegroundColor Cyan
    exit 0
}

Write-Host "[OK] Found FL Studio script: $targetFile" -ForegroundColor Green

$content = Get-Content -Path $targetFile -Raw -Encoding UTF8

if ($content -match "plugin_name == 'Grid Pulse'") {
    Write-Host "[OK] 'Grid Pulse' mapping is already installed in MiniLab3Plugin.py." -ForegroundColor Green
    exit 0
}

$backup = "$targetFile.bak"
Copy-Item -Path $targetFile -Destination $backup -Force
Write-Host "[OK] Created backup: $backup" -ForegroundColor Cyan

$snippet = @"
    elif plugin_name == 'Grid Pulse':
        recognized_plugin = True

        PARAM_MAP = {
            '86': 0,   # Knob 1: Cutoff
            '87': 1,   # Knob 2: Resonance
            '89': 2,   # Knob 3: Filter Env
            '90': 3,   # Knob 4: Decay
            '110': 4,  # Knob 5: Shape
            '111': 5,  # Knob 6: Detune
            '116': 6,  # Knob 7: Warmth
            '117': 7,  # Knob 8: Club Pump
            '14': 8,   # Fader 1: Sub Level
            '15': 9,   # Fader 2: Reverb
            '30': 10,  # Fader 3: Delay
            '31': 11,  # Fader 4: Output
            '1': -1
        }

"@

# Match the indentation of the first existing `elif plugin_name ==` line
$m = [regex]::Match($content, "(?m)^([ \t]*)elif\s+plugin_name\s*==")
if (-not $m.Success) {
    Write-Host "[WARN] Could not find an 'elif plugin_name ==' anchor in $targetFile." -ForegroundColor Yellow
    Write-Host "Please paste flstudio\MiniLab3Plugin_GridPulse.py manually." -ForegroundColor Yellow
    exit 1
}

$indent = $m.Groups[1].Value
$indentedLines = ($snippet -split "`r?`n") | ForEach-Object {
    if ($_.Trim().Length -eq 0) { "" }
    else { $indent + $_.Substring(4) }
}
$block = ($indentedLines -join "`r`n")

$updated = $content.Substring(0, $m.Index) + $block + $content.Substring($m.Index)
Set-Content -Path $targetFile -Value $updated -Encoding UTF8 -NoNewline

Write-Host "[SUCCESS] Patched MiniLab3Plugin.py with Grid Pulse auto-mapping!" -ForegroundColor Green
Write-Host "Restart FL Studio (or reload the script in MIDI Settings) to activate." -ForegroundColor Cyan
