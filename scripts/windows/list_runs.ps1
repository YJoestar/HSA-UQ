$base = "D:\HCU CQ\fea\experiments\twelve_run"
1..12 | ForEach-Object {
    $d = "run_{0:D2}" -f $_
    $path = Join-Path -Path $base -ChildPath $d
    $items = Get-ChildItem -LiteralPath $path -Name 2>$null
    Write-Output "$d : $($items -join ', ')"
}
