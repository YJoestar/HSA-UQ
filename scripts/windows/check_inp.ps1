$base = "D:\HCU CQ\fea\experiments\twelve_run"
3..12 | ForEach-Object {
    $d = "run_{0:D2}" -f $_
    $path = Join-Path -Path $base -ChildPath $d
    $inp = Get-ChildItem -LiteralPath $path -Filter "*.inp" -Name 2>$null
    if ($inp) { Write-Output "$d : $inp" } else { Write-Output "$d : no inp" }
}
