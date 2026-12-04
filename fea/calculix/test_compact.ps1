cd "D:\HCU CQ\fea\calculix"
$py = "D:\HCU CQ\.venv\bin\python.exe"
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
# Read gen_inp 1-element inp, strip spaces after commas, write compact version
$data = Get-Content plate_nofillet_2.0.inp -Raw
$compact = $data -replace ', ', ','
$compact | Set-Content compact.inp
$t = Measure-Command { & $ccx -i compact 2>&1 | Out-String }
Write-Host $t
Write-Host ("exit: " + $LASTEXITCODE)
if (Test-Path compact.frd) {
    Write-Host ("frd: " + (Get-Item compact.frd).Length + " bytes") -ForegroundColor Green
} else { Write-Host "NO frd" -ForegroundColor Red }
