#!/usr/bin/env python3
"""Create every available class through real debug UI and enter town.

Usage: python3 helys-new-heroes.py GAME DATA_DIR NEW_OUTPUT_DIR [--jobs N]
Requires authorized base and Hellfire archives. Never upload MPQs or QA saves.
"""
import argparse
import concurrent.futures
import os
from pathlib import Path
import re
import subprocess

CLASSES = [('warrior', 0, 0), ('rogue', 0, 1), ('sorcerer', 0, 2),
           ('monk', 1, 0), ('bard', 1, 1), ('barbarian', 1, 2), ('marine', 2, 0)]
CONFIG = '''[Language]\nCode=en\n[StartUp]\nSplash=2\n[Graphics]\nWidth=854\nHeight=480\nFullscreen=0\nFit to Screen=0\n[Audio]\nSound Volume=0\nMusic Volume=0\n[Game]\nTest Bard=1\nTest Barbarian=1\n'''


def run_case(case, game, data, out, timeout):
    mode, cls = case
    name, group, row = CLASSES[cls]
    path = out / f'{mode}-{name}'
    path.mkdir()
    save, config = path / 'save', path / 'config'
    save.mkdir(); config.mkdir()
    (config / 'diablo.ini').write_text(CONFIG)
    menu = ['enter', 'wait:800'] + ['down', 'wait:150'] * group
    menu += ['enter', 'wait:800'] + ['down', 'wait:150'] * row
    menu += ['enter', 'wait:800', f'text:QA{name}', 'wait:250', 'enter', 'wait:800', 'enter']
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy',
               SDL_RENDER_DRIVER='software', SDL_JOYSTICK_HIDAPI='0',
               FP_TEST_MENU_SCRIPT=','.join(menu), FP_TEST_WARMUP='1',
               FP_TEST_STEPS=f'levelstate;starterstate;resources;frame:{path}/town.ppm;quit')
    log = path / 'run.log'
    with log.open('wb') as stream:
        try:
            result = subprocess.run([str(game), f'--{mode}', '--data-dir', str(data),
                                     '--save-dir', str(save), '--config-dir', str(config), '-n'],
                                    cwd=game.parent, env=env, stdout=stream, stderr=subprocess.STDOUT, timeout=timeout)
            rc = result.returncode
        except subprocess.TimeoutExpired:
            rc = 124
    text = log.read_text(errors='replace')
    hf = str(mode == 'hellfire').lower()
    extension = 'hsv' if mode == 'hellfire' else 'sv'
    archive = save / f'single_0.{extension}'
    checks = (rc == 0, f'autotest levelstate hf={hf} level=0 setlevel=false' in text,
              f'autotest starterstate class={cls} gold=1000 actualGold=1000 bottles=1' in text,
              bool(re.search(rf'autotest resources: class={cls} hp=[1-9]\d*/', text)),
              archive.is_file() and archive.stat().st_size > 0,
              (path / 'town.ppm').is_file() and (path / 'town.ppm').stat().st_size > 0)
    ok = all(checks)
    print(f'{mode}/{name}: {"PASS" if ok else "FAIL"} exit={rc} checks={checks}', flush=True)
    return ok


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('data', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--timeout', type=int, default=180, help='seconds per case')
    args = parser.parse_args()
    game, data, out = (p.resolve() for p in (args.game, args.data, args.output))
    if not game.is_file() or not data.is_dir() or out.exists() or out.is_relative_to(data):
        parser.error('game and data must exist; output must be new and outside data')
    files = {p.name.lower() for p in data.iterdir() if p.is_file()}
    if not {'diabdat.mpq', 'hellfire.mpq', 'hfmonk.mpq', 'hfmusic.mpq', 'hfvoice.mpq'} <= files:
        parser.error('all five authorized MPQ archives required')
    out.mkdir()
    cases = [('diablo', cls) for cls in (0, 1, 2, 6)] + [('hellfire', cls) for cls in range(7)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as executor:
        results = list(executor.map(lambda c: run_case(c, game, data, out, args.timeout), cases))
    print(f'New hero + town: {sum(results)}/{len(results)} PASS')
    return 0 if all(results) else 1


if __name__ == '__main__':
    raise SystemExit(main())
