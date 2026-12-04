cd "D:\HCU CQ"
$python = "D:\HCU CQ\.venv\bin\python.exe"
$ccx = "D:\msys\ucrt64\bin\ccx_i8.exe"
$out = "fea/experiments/twelve_run"

# Run medium mesh runs individually
$configs = @(
    @{run=3; mesh="medium"; fillet=$true; method="linear"; distance="nominal"},
    @{run=4; mesh="medium"; fillet=$false; method="linear"; distance="nominal"},
    @{run=7; mesh="medium"; fillet=$true; method="quadratic"; distance="nominal"},
    @{run=8; mesh="medium"; fillet=$false; method="quadratic"; distance="nominal"},
    @{run=9; mesh="medium"; fillet=$true; method="linear"; distance="lower"},
    @{run=10; mesh="medium"; fillet=$true; method="linear"; distance="upper"},
    @{run=11; mesh="medium"; fillet=$true; method="quadratic"; distance="lower"},
    @{run=12; mesh="medium"; fillet=$true; method="quadratic"; distance="upper"},
)

foreach ($c in $configs) {
    $runDir = Join-Path $out ("run_{0:D2}" -f $c.run)
    if (-not (Test-Path -LiteralPath $runDir)) { New-Item -ItemType Directory -Force -Path $runDir | Out-Null }
    
    # Check if already completed
    $meta = Join-Path $runDir "run_meta.json"
    if (Test-Path -LiteralPath $meta) {
        Write-Host "run_$($c.run): already completed, skipping"
        continue
    }
    
    Write-Host "=== Run $($c.run): mesh=$($c.mesh) fillet=$($c.fillet) method=$($c.method) distance=$($c.distance) ===" -ForegroundColor Cyan
    
    $h = 1.0
    $nx = [int]::Round(200.0 / $h)
    $ny = [int]::Round(50.0 / $h)
    $nz = [int]::Round(10.0 / $h)
    
    $genArgs = @(
        "$PSScriptRoot\..\scripts\python\gen_inp.py",
        "--mesh", $c.mesh,
        "--load-mpa", "100",
        "--out", $runDir,
        "-nx", $nx, "-ny", $ny, "-nz", $nz
    )
    if (-not $c.fillet) { $genArgs += "--no-fillet" }
    
    Write-Host "  Generating .inp (nx=$nx, ny=$ny, nz=$nz)..."
    & $python $genArgs | Out-Null
    if ($LASTEXITCODE -ne 0) { Write-Host "  ERROR generating .inp" -ForegroundColor Red; continue }
    
    $tag = if ($c.fillet) { "fillet" } else { "nofillet" }
    $inpBase = "plate_${tag}_${h}"
    
    Write-Host "  Running ccx_i8..."
    $t = Measure-Command { & $ccx -i $inpBase } 2>&1 | Out-Null
    Write-Host ("  ccx_i8 exit: {0}, elapsed: {1:F1}s" -f $LASTEXITCODE, $t.TotalSeconds)
    
    $frd = Join-Path $runDir "$($inpBase).frd"
    if (Test-Path -LiteralPath $frd) {
        $sz = (Get-Item -LiteralPath $frd).Length
        Write-Host "  frd: $sz bytes" -ForegroundColor Green
    } else {
        Write-Host "  NO frd produced" -ForegroundColor Red
    }
}
