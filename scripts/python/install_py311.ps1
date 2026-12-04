cd "D:\HCU CQ"
$v = "D:\HCU CQ\.venv-py311"
if (-not (Test-Path -LiteralPath "$v\Scripts\python.exe")) {
    & "C:\Users\hedib\AppData\Local\Programs\Python\Python311\python.exe" -m venv $v
}
& "$v\Scripts\python.exe" --version
& "$v\Scripts\python.exe" -m pip install --upgrade pip 2>&1 | Select-Object -First 3
& "$v\Scripts\python.exe" -m pip install py_fatigue 2>&1 | Select-Object -First 20
