#!/usr/bin/env bash
# Debug native Helys only. Requires locally authorized data and an isolated QA
# fixture directory containing save/ and config/. Never point at real saves.
# Usage: helys-sweep.sh hf|diablo GAME DATA_DIR QA_FIXTURE NEW_OUTPUT_DIR
set -euo pipefail
if [ "$#" != 5 ]; then echo "Usage: $0 hf|diablo GAME DATA_DIR QA_FIXTURE NEW_OUTPUT_DIR" >&2; exit 2; fi
mode="$1"
game="$(realpath "$2")"
data="$(realpath "$3")"
fixture="$(realpath "$4")"
P="$(realpath -m "$5")"
case "$mode" in hf) flag=--hellfire; max=24;; diablo) flag=--diablo; max=16;; *) exit 2;; esac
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
S="lua:dev=require('devilutionx.dev');levelstate;resources;lua:dev.quests.all();inventory;godlikecheck;key:esc;key:enter;key:down;key:down;key:down;key:enter;key:down;key:enter;frame:$F/picker.ppm;key:enter;wait:1;inventory;key:i;wait:1;frame:$F/inventory.ppm;key:i;wait:1;key:q;wait:1;frame:$F/questlog.ppm;key:q;wait:1;"
# Move off town promptly and then inspect actual loaded level after each transition.
S+="lua:dev.level.reset(1,12345);lua:dev.level.warp.dungeon(1);wait:2;levelstate;lua:dev.player.stats.setAttrToMax();lua:dev.player.stats.rejuvenate();sacrificebook;sacrificeselect;sacrificeexact:100:0:$F/sacrifice;lua:dev.player.stats.rejuvenate();frame:$F/level-01.ppm;"
for ((i=2;i<=max;i++)); do
  n="$(printf '%02d' "$i")"
  S+="lua:dev.level.reset($i,12345);lua:dev.level.warp.dungeon($i);wait:2;levelstate;frame:$F/level-$n.ppm;"
done
S+="lua:dev.quests.all();"
# Exercise actual quest set maps from their proper parent levels. Debug
# activation/warp/kill is a smoke test, not a full campaign playthrough.
for record in 3:12:1 6:14:2 2:13:4 15:15:5; do
  parent="${record%%:*}"; rest="${record#*:}"; q="${rest%:*}"; l="${rest#*:}"
  S+="lua:dev.level.warp.dungeon($parent);wait:2;levelstate;lua:dev.quests.activate($q);lua:dev.quests.info($q);lua:dev.level.warp.quest($l);wait:2;levelstate;frame:$F/quest-$l.ppm;lua:dev.fp.killmonsters();wait:2;lua:dev.quests.info($q);"
done
S+="lua:dev.quests.all();inventory;levelstate;lua:dev.fp.where();quit"
export FP_TEST_STEPS="$S"
set +e
timeout "${HELYS_SWEEP_TIMEOUT:-720}" "$game" "$flag" --data-dir "$data" --save-dir "$P/save" --config-dir "$P/config" -n > "$P/run.log" 2>&1
rc=$?
set -e
echo "$rc" > "$P/exit"
python3 - "$mode" "$P" "$rc" <<'PYQA'
import pathlib, re, sys
mode, out, rc = sys.argv[1:]
out = pathlib.Path(out)
log = (out / 'run.log').read_text(errors='replace')
wanted = set(range(25 if mode == 'hf' else 17))
expected_hf = 'true' if mode == 'hf' else 'false'
records = re.findall(r'autotest levelstate hf=(true|false) level=(\d+) setlevel=(true|false) setlvlnum=(\d+)', log)
levels = {int(lvl) for hf,lvl,is_set,n in records if hf == expected_hf and is_set == 'false'}
set_maps = {int(n) for hf,lvl,is_set,n in records if hf == expected_hf and is_set == 'true'}
godlike = 'godlikecheck summary=20/20 full_inventory=true tamed_rejected=true' in log
menu = bool(re.search(r'autotest inventory item=Photon Fang uid=\d+ identified=true', log))
sacrifice = bool(re.search(r'autotest sacrificeexact .*allowed=true expected=true', log))
print(f'levels {len(levels & wanted)}/{len(wanted)}, missing={sorted(wanted-levels)}; quest maps {sorted(set_maps)}; godlike={godlike}, menu={menu}, sacrifice={sacrifice}, exit={rc}')
# Quest map generation and debug kills are not a complete quest playthrough.
ok = wanted <= levels and {1,2,4,5} <= set_maps and godlike and menu and sacrifice and rc == '0'
sys.exit(0 if ok else 1)
PYQA
