"""Derive package lookup data from a cached Hub snapshot. No network calls."""
import sys,json,re
for x in json.load(open(sys.argv[1]))['firmwares']:
    if 'm-vave-fm-1' not in x['devices']: continue
    asset=(x.get('asset') or '-').split()[0]
    if not (asset.isdigit() and re.fullmatch(r'[\w.-]+/[\w.-]+',x['repo'])): asset='-'
    print(x['id'],x['sha256'],x['product'],asset,sep='\t')
