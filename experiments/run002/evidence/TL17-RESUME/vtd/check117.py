#!/usr/bin/env python3
"""Check the two archived host series from GitHub Actions Live #117."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
import re,sys
def require(ok, message):
    if not ok: raise SystemExit(message)
if len(sys.argv)!=2: raise SystemExit('usage: check117.py DIAGNOSTICS-117.zip')
data=Path(sys.argv[1]).read_bytes()
require(sha256(data).hexdigest()=='13e579bf766391013ecff91956d1733759c64f8b7b00053e66d1ecd924c6c378','unexpected diagnostics ZIP')
with ZipFile(BytesIO(data)) as z:
    require(z.testzip() is None, 'CRC mismatch')
    require(b'FULL_PROJECT_HOST=PASS' in z.read('FULL-PROJECT-HOST-STATUS.txt').splitlines(),'full host status')
    for prefix in ('BCS0','FULL-PROJECT'):
        body=z.read(prefix+'-host-tests.log').decode('utf-8',errors='replace').replace('\\n','\n')
        rows=[s for s in body.splitlines() if 'prior fixture 9 ' in s]
        require(len(rows)==1 and 'PASS prior fixture 9 ' in rows[0],prefix+' fixture count/status')
        fields=dict(re.findall(r'(\w+)=(\S+)',rows[0]))
        expected={'first_failure':'TABLE_ROUTE_LOST','failure_stage':'prior_table_read','result':'CLEANUP_PENDING',
                  'retained':'1','failure_ok':'1','publication_ok':'1','resources_ok':'1'}
        require(all(fields.get(k)==v for k,v in expected.items()),prefix+' wrong diagnosis')
        if prefix=='BCS0': require('CP37D_BCS0_HOST_QUALIFICATION=PASS' in body.splitlines(),'BCS0 status')
        print('PASS',prefix,'fixture 9 TABLE_ROUTE_LOST prior_table_read CLEANUP_PENDING')
