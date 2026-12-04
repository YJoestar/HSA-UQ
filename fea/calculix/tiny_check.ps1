cd "D:\HCU CQ\fea\calculix"
$py = "D:\HCU CQ\.venv\bin\python.exe"
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
Write-Host "=== Generate tiny mesh (nx=5 ny=2 nz=2) ==="
& $py gen_inp.py --mesh coarse --no-fillet --out . -nx 5 -ny 2 -nz 2 --load-mpa 100
Write-Host "=== Run ccx ==="
$t = Measure-Command { & $ccx -i plate_nofillet_2.0 2>&1 | Out-Null }
Write-Host ("ccx elapsed: {0:F2}s, exit: {1}" -f $t.TotalSeconds, $LASTEXITCODE)
if (Test-Path plate_nofillet_2.0.frd) {
    Write-Host ("frd size: " + (Get-Item plate_nofillet_2.0.frd).Length + " bytes") -ForegroundColor Green
    Get-Content plate_nofillet_2.0.frd -Head 15
} else {
    Write-Host "NO frd" -ForegroundColor Red
}
