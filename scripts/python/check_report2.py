data = open('release/hsa-uq-1.0.0/reports/demo-001/report.html', 'r', encoding='utf-8').read()
import re
scripts = re.findall(r'<script[^>]*>.*?</script>', data, re.DOTALL)
print('total script blocks:', len(scripts))
for s in scripts[:6]:
    src = re.search(r'src=[\"\']([^\"\']+)[\"\']', s)
    if src:
        print('SCRIPT SRC:', src.group(1))
    else:
        print('inline script (len', len(s), ')')
idx = data.find('plotly.min.js')
print('plotly.min.js context:', repr(data[idx-200:idx+200] if idx >= 0 else 'NOT FOUND'))
# Check for any external cdn script
cdn = re.findall(r'<script[^>]*src=[\"\'][^\"\']*(?:cdn|plotly)[^\"\']*[\"\'][^>]*>', data)
print('cdn script tags:', cdn)
