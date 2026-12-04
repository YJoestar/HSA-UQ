cd "D:\HCU CQ\fea\calculix"
& "D:\HCU CQ\.venv\bin\python.exe" gen_inp.py --mesh coarse --no-fillet --out . -nx 5 -ny 2 -nz 2 --load-mpa 100
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
& $ccx -i plate_nofillet_2.0 2>&1 | Select-Object -Last 30
Write-Host "=== exit: $LASTEXITCODE ==="
