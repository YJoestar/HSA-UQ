cd "D:\HCU CQ"
$py = "D:\HCU CQ\.venv\bin\python.exe"
& $py -c "
data = open('release/hsa-uq-1.0.0/reports/demo-001/report.html','r',encoding='utf-8').read()
print('LEN:', len(data))
print('HEAD:')
print(data[:1500])
print('...')
print('TAIL:')
print(data[-800:])
print()
print('Has plotly.min.js ref:', 'plotly.min.js' in data)
print('Has cdn.plot.ly:', 'cdn.plot.ly' in data)
print('Has plotly.com:', 'plotly.com' in data)
"
