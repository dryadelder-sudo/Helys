#!/usr/bin/env python3
from pathlib import Path
import argparse
import hashlib
import json
import zipfile

MARKERS = {
    'libsmackerdec-src/src/SmackerDecoder.cpp':'helys_relink_smacker',
    'sdl_audiolib-src/src/aulib.cpp':'helys_relink_audio',
}
p=argparse.ArgumentParser()
p.add_argument('action', choices=['modify','verify'])
p.add_argument('path', type=Path)
a=p.parse_args()
if a.action == 'modify':
    root=a.path
    report=json.loads((root/'notices/DEPENDENCIES.json').read_text())
    with (root/'Helys-source.tar.gz').open('rb') as f:
        assert hashlib.file_digest(f,'sha256').hexdigest()==report['source_sha256']
    for rel, symbol in MARKERS.items():
        path=root/'fetchcontent'/rel
        assert path.is_file(),path
        with path.open('a') as f:
            f.write('\nextern "C" { __attribute__((used,retain,visibility("default"))) extern const char '+symbol+'[] = "'+symbol+'_verification"; }\n')
else:
    with zipfile.ZipFile(a.path) as z:
        assert z.testzip() is None
        lib=z.read('lib/arm64-v8a/libdevilutionx.so')
        for marker in MARKERS.values():
            assert (marker+'_verification').encode() in lib, marker
    print('LGPL recipient kit independently rebuilt and relinked; both modified library markers verified.')
