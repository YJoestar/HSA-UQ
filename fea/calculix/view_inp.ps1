cd "D:\HCU CQ\fea\calculix"
& "D:\HCU CQ\.venv\bin\python.exe" gen_inp.py --mesh coarse --no-fillet --out . -nx 5 -ny 2 -nz 2 --load-mpa 100
Get-Content -LiteralPath "plate_nofillet_2.0.inp" -Head 70
