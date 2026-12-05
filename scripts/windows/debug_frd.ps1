$path = "D:\HCU CQ\fea\experiments\twelve_run\run_01\plate_fillet_2.0.frd"
$content = Get-Content -LiteralPath $path -Raw
$idx = $content.IndexOf("-4  STRESS")
if ($idx -lt 0) { $idx = $content.IndexOf("-4 STRESS") }
"STRESS found at: $idx"
if ($idx -ge 0) {
    $section = $content.Substring($idx, [Math]::Min(2000, $content.Length - $idx))
    $lines = $section -split "`n"
    $lines | Select-Object -First 20 | ForEach-Object { "LINE: '$_'" }
}
