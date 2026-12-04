cd "D:\HCU CQ\fea\calculix"
& "D:\HCU CQ\.venv\bin\python.exe" minimal_test.py
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
& $ccx -i minimal 2>&1 | Select-Object -Last 12
Write-Host "=== exit: $LASTEXITCODE ==="
Get-ChildItem -Filter "*.frd" -ErrorAction SilentlyContinue | Select-Object Name, Length
Get-ChildItem -Filter "*.dat" -ErrorAction SilentlyContinue | Select-Object Name, Length
