cd "D:\HCU CQ\fea\calculix"
$py = "D:\HCU CQ\.venv\bin\python.exe"
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
$configs = @(
    @{nx=5; ny=2; nz=2; name="tiny"},
    @{nx=20; ny=5; nz=2; name="small"},
    @{nx=40; ny=10; nz=2; name="medium"},
    @{nx=60; ny=15; nz=3; name="medlarge"},
    @{nx=100; ny=25; nz=5; name="coarse"}
)
$base = "plate_nofillet_2.0"
foreach ($c in $configs) {
    Write-Host "=== $($c.name) : nx=$($c.nx) ny=$($c.ny) nz=$($c.nz) ===" -ForegroundColor Cyan
    & $py gen_inp.py --mesh coarse --no-fillet --out . `
        -nx $c.nx -ny $c.ny -nz $c.nz --load-mpa 100 | Out-Null
    $t = Measure-Command { & $ccx -i $base 2>&1 | Out-Null }
    Write-Host ("ccx elapsed: {0:F2}s, exit: {1}" -f $t.TotalSeconds, $LASTEXITCODE)
    if (Test-Path "$base.frd") {
        $sz = (Get-Item "$base.frd").Length
        Write-Host "  frd written: $sz bytes" -ForegroundColor Green
        Rename-Item "$base.frd" "$($c.name).frd" -Force
    } else {
        Write-Host "  NO frd produced" -ForegroundColor Red
    }
}
