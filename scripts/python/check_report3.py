data = open('release/hsa-uq-1.0.0/reports/demo-001/report.html', 'r', encoding='utf-8').read()
import re
scripts = re.findall(r'<script[^>]*>.*?</script>', data, re.DOTALL)
for i, s in enumerate(scripts):
    src = re.search(r'src=["\']([^"\']+)["\']', s)
    print(i, 'SRC:', src.group(1) if src else 'inline(len=%d)' % len(s))
ext = re.findall(r'<script[^>]*src=["\']([^"\']+)["\'][^>]*>', data)
print('ALL external script srcs:', ext)
