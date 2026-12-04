cd "D:\HCU CQ\fea\calculix"
& "D:\HCU CQ\.venv\bin\python.exe" gen_inp.py --mesh coarse --no-fillet --out . --nx=1 --ny=1 --nz=1 --load-mpa=100
Write-Host "=== gen_inp 1-element inp ==="
Get-Content plate_nofillet_2.0.inp
Write-Host "=== minimal.inp ==="
Get-Content minimal.inp
