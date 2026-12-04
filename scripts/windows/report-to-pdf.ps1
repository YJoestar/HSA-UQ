cd "D:\HCU CQ"
$htmlFull = "D:\HCU CQ\release\hsa-uq-1.0.0\reports\demo-final\report.html"
$pdfFull = "D:\HCU CQ\release\hsa-uq-1.0.0\reports\demo-final\report.pdf"
$fileUrl = "file:///" + ($htmlFull -replace '\\', '/')
$chrome = "C:\Program Files\Google\Chrome\Application\chrome.exe"
& $chrome --headless --no-sandbox --no-zygote --disable-gpu --print-to-pdf="$pdfFull" "$fileUrl" 2>&1 | Select-Object -Last 3
Write-Host ("exit: " + $LASTEXITCODE)
if (Test-Path -LiteralPath $pdfFull) { Write-Host ("PDF: " + (Get-Item $pdfFull).Length + " bytes") -ForegroundColor Green } else { Write-Host "NO PDF" -ForegroundColor Red }
