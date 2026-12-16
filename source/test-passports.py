import json,sys,pathlib
root=pathlib.Path(sys.argv[1])
report=(root/'fixtures/FM1-Inventory.jsonl').read_text()
assert 'TEST-ID!' not in report
r=list(map(json.loads,report.splitlines()))
assert len(r)==10 and len(set(i['user_label'] for i in r))==4
assert r[2]['observed_identity']=='FM-1_918' and r[2]['user_label']=='#2 White'
assert r[3]['jedec']=='0x856014' and r[3]['capacity_bytes']==1048576
assert r[3]['flash_fingerprint']==r[8]['flash_fingerprint']
assert 'flash_fingerprint' not in r[9] and 'observed_identity' not in r[9]
p=json.loads(next(root.glob('fixtures/packages/*.json')).read_text())
assert p['origin']=='import' and p['catalog_reference'] is None
s=json.loads(next(root.glob('vault/*/session.json')).read_text())
assert s['observed_firmware'] is None and s['catalog_reference']['id']=='felucca'
assert s['double_read_verified'] and len(s['sha256'])==64
print('PASS parsed reports, privacy, package and capture provenance')
