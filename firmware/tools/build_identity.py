#!/usr/bin/env python3
"""Generate a content fingerprint, excluding only its own generated header."""
import hashlib,json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
files=sorted(p for p in (root/'RetroClock').glob('*') if p.suffix in {'.ino','.h','.cpp'} and p.name!='BuildIdentity.h')+[root/'platformio.ini']
manifest={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
fingerprint=hashlib.sha256(json.dumps(manifest,sort_keys=True,separators=(',',':')).encode()).hexdigest()
(root/'RetroClock/BuildIdentity.h').write_text('#pragma once\n#define CLOCK_BUILD "'+fingerprint+'"\n')
(root/'build_identity.json').write_text(json.dumps({'source_sha256':fingerprint,'files':manifest},indent=2)+'\n')
print(fingerprint)
