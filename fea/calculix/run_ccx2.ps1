cd "D:\HCU CQ\fea\calculix"
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
$t = Measure-Command { & $ccx -i plate_nofillet_2.0 2>&1 | Out-String }
Write-Host $t
Write-Host ("exit: " + $LASTEXITCODE)
if (Test-Path plate_nofillet_2.0.frd) {
    Write-Host ("frd: " + (Get-Item plate_nofillet_2.0.frd).Length + " bytes") -ForegroundColor Green
} else { Write-Host "NO frd" -ForegroundColor Red }
