cd "D:\HCU CQ\fea\calculix"
$ccx = "D:\msys\ucrt64\bin\ccx.exe"
& $ccx -i plate_nofillet_2.0 > ccx_out.txt 2>&1
Write-Host ("exit: " + $LASTEXITCODE)
Get-Content ccx_out.txt
