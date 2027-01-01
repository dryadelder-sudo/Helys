#!/usr/bin/env bash
# Debug native Helys only. Requires locally authorized data and an isolated QA
# fixture directory containing save/ and config/. Never point at real saves.
# Usage: helys-teleport-vision.sh hf|diablo GAME DATA_DIR QA_FIXTURE NEW_OUTPUT_DIR
set -euo pipefail
if [ "$#" != 5 ]; then echo "Usage: $0 hf|diablo GAME DATA_DIR QA_FIXTURE NEW_OUTPUT_DIR" >&2; exit 2; fi
mode="$1"
game="$(realpath "$2")"
data="$(realpath "$3")"
fixture="$(realpath "$4")"
P="$(realpath -m "$5")"
case "$mode" in hf) flag=--hellfire;; diablo) flag=--diablo;; *) exit 2;; esac
test -x "$game" && test -d "$data" && test -d "$fixture/save" && test -d "$fixture/config"
# Refuse to overwrite any existing target or place outputs inside source fixture/data.
case "$P/" in "$fixture/"*|"$data/"*) echo "Output must be separate from input" >&2; exit 2;; esac
mkdir "$P"
mkdir "$P/save" "$P/config" "$P/captures"
cp -RL "$fixture/save/." "$P/save/"
cp -RL "$fixture/config/." "$P/config/"
F="$P/captures"
cd "$(dirname "$game")"
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software FP_TEST_MENU_KEYS=3 FP_TEST_WARMUP=1
S="lua:dev=require('devilutionx.dev');levelstate;lua:dev.level.reset(1,12345);lua:dev.level.warp.dungeon(1);wait:3;levelstate;lua:dev.player.stats.setAttrToMax();lua:dev.fp.killmonsters();teleportfixture:1;wait:2;teleportstate;frame:$F/before.ppm;bench:10;teleportcast;teleportstate;wait:2;frame:$F/aim-one.ppm;bench:10;teleportcancel;teleportstate;wait:2;frame:$F/cancel.ppm;teleportcast;teleportstate;teleportcast;wait:30;teleportstate;frame:$F/after-one.ppm;"
S+="teleportfixture:2;wait:2;teleportcast;teleportstate;wait:2;frame:$F/aim-two.ppm;teleportcast;wait:30;teleportstate;frame:$F/after-two.ppm;lua:dev.fp.view(0,0);teleportcast;teleportstate;wait:2;frame:$F/invalid.ppm;teleportcancel;teleportstate;quit"
export FP_TEST_STEPS="$S"
set +e
timeout "${HELYS_SWEEP_TIMEOUT:-360}" "$game" "$flag" --data-dir "$data" --save-dir "$P/save" --config-dir "$P/config" -n > "$P/run.log" 2>&1
rc=$?
set -e
echo "$rc" > "$P/exit"
python3 - "$mode" "$P" "$rc" <<'PYQA'
import pathlib, re, sys
mode, out, rc = sys.argv[1:]
out = pathlib.Path(out)
log = (out / 'run.log').read_text(errors='replace')
states = re.findall(r'autotest teleport vision=(true|false) requested=([0-9,-]+) destination=([0-9,-]+) exact=(true|false) mana=(\d+) player=([0-9,-]+)', log)
assert rc == "0", rc
assert f"autotest levelstate hf={'true' if mode == 'hf' else 'false'} level=1" in log
assert len(states) == 9, states
assert [s[0] for s in states] == ['false','true','false','true','false','true','false','true','false'], states
assert states[1][2] == states[3][2] == states[4][5] and states[0][5] == states[2][5] != states[4][5]
assert states[5][2] == states[6][5] and states[5][5] != states[6][5]
assert states[7][2] == '-1,-1' and states[7][5] == states[8][5]
assert 'teleportfixture walls=1 ' in log and 'teleportfixture walls=2 ' in log
for n in ('before','aim-one','cancel','after-one','aim-two','after-two','invalid'):
    assert (out/'captures'/f'{n}.ppm').stat().st_size > 0
print("PASS: native one/two-wall teleport, cancel, invalid aim, framebuffer captures")
PYQA
