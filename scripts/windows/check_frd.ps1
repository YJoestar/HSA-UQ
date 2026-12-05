$path = "D:\HCU CQ\fea\experiments\twelve_run\run_01\plate_fillet_2.0.frd"
$content = Get-Content -LiteralPath $path
$found = $false
$idx = 0
$count = 0
foreach ($line in $content) {
    if ($line -match "STRESS") { $found = $true }
    if ($found) {
        "$count: $line"
        $count++
        if ($count -ge 40) { break }
    }
}
