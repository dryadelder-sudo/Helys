#!/usr/bin/env python3
"""Bundle exact Git source and actual native dependencies for independent relinking."""
import argparse
import hashlib
import json
import shutil
import subprocess
import tarfile
from pathlib import Path

def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def ignore_metadata(info):
    return None if '.git' in Path(info.name).parts else info

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--deps', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--ndk', type=Path, required=True)
    a = p.parse_args()
    root, deps, out = a.root.resolve(), a.deps.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    src = out / 'Helys-source.tar.gz'
    subprocess.run(['git', '-C', str(root), 'archive', '--format=tar.gz', '--prefix=Helys/', '-o', str(src), 'HEAD'], check=True)
    report = root / 'android-project/app/build/reports/android-redistribution'
    if not (report / 'resolved.json').is_file():
        raise SystemExit('Missing Android dependency report')
    notices = root / 'android-project/app/src/main/helys-notices/redistribution'
    if notices.exists():
        shutil.rmtree(notices)
    notices.mkdir(parents=True)
    for name in ['LICENSE.md', 'MODIFICATION-NOTICE.txt']:
        shutil.copyfile(root / name, notices / name)
    shutil.copytree(root / 'licenses/sevbox-btsx', notices / 'sevbox-btsx')
    shutil.copyfile(root / 'assets/fp/CREDITS.md', notices / 'asset-credits.md')
    for f in (root / 'Packaging/resources').glob('LICENSE*'):
        shutil.copyfile(f, notices / f.name)
    roots = {v.name: v for v in deps.glob('*-src') if v.is_dir()}
    for required in ['libsmackerdec-src', 'sdl_audiolib-src']:
        if required not in roots:
            raise SystemExit('Missing actual fetched LGPL source: '+required)
    counts = {}
    for name, folder in sorted(roots.items()):
        count = 0
        for f in folder.rglob('*'):
            if not f.is_file() or f.is_symlink() or '.git' in f.relative_to(folder).parts:
                continue
            if f.name.lower().startswith(('license','licence','copying','copyright','notice','authors','attribution')):
                target = notices / 'native' / name / f.relative_to(folder)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(f, target)
                count += 1
        counts[name] = count
    for name in ['libsmackerdec-src', 'sdl_audiolib-src']:
        if not counts[name]:
            raise SystemExit('Missing LGPL notices '+name)
    ndk_notices = list(a.ndk.glob('NOTICE*'))
    if not ndk_notices:
        raise SystemExit('Missing NDK notices')
    for f in ndk_notices:
        if f.is_file():
            (notices / 'ndk').mkdir(exist_ok=True)
            shutil.copyfile(f, notices / 'ndk' / f.name)
    shutil.copytree(report, notices / 'android')
    manifest = {'source_sha256':sha(src), 'source_commit':subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip(), 'dependency_notices':counts}
    (notices/'DEPENDENCIES.json').write_text(json.dumps(manifest, indent=2)+'\n')
    kit = out/'Helys-redistribution-kit.tar.gz'
    with tarfile.open(kit,'w:gz') as tar:
        tar.add(src, arcname='Helys-source.tar.gz')
        tar.add(notices, arcname='notices')
        for name, folder in sorted(roots.items()):
            tar.add(folder, arcname='fetchcontent/'+name, filter=ignore_metadata)
    (out/'SHA256SUMS.txt').write_text(''.join(f'{sha(f)}  {f.name}\n' for f in [src,kit]))
    print('Matching source and recipient kit created.')

if __name__ == '__main__':
    main()
