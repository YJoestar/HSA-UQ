$base = "D:\HCU CQ\fea\experiments\twelve_run"
1..12 | ForEach-Object {
    $d = "run_{0:D2}" -f $_
    $metaPath = Join-Path -Path $base -ChildPath (Join-Path -Path $d -ChildPath "run_meta.json")
    if (Test-Path -LiteralPath $metaPath) {
        $j = Get-Content -LiteralPath $metaPath | ConvertFrom-Json
        $frdFiles = Get-ChildItem -LiteralPath (Join-Path -Path (Join-Path $base $d) -ChildPath "*.frd") -ErrorAction SilentlyContinue
        $frd = ($frdFiles -ne $null)
        "$d : mesh=$($j.mesh) fillet=$($j.fillet) method=$($j.method) distance=$($j.distance) exit=$($j.ccx_exit) frd=$frd"
    } else {
        "$d : no meta"
    }
}
