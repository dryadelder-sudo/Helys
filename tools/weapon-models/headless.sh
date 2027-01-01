#!/usr/bin/env bash
# Real Linux CPU Helys DEBUG QA, with PRIVATE user-authorized data.
# Usage: headless.sh BUILD_DIR DATA_DIR FIXTURE_DIR NEW_OUTPUT_DIR [full]
# FIXTURE_DIR contains save/ and config/; originals are NEVER edited.
set -euo pipefail
if [ "$#" -lt 4 ]; then echo "Usage: $0 BUILD_DIR DATA_DIR FIXTURE_DIR NEW_OUTPUT_DIR [full]" >&2; exit 2; fi
build=$(realpath "$1"); data=$(realpath "$2"); fixture=$(realpath "$3")
mkdir "$4"; out=$(realpath "$4")
mkdir "$out/isolated"; cp -a "$fixture/save" "$fixture/config" "$out/isolated/"
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
export FP_TEST_MENU_KEYS=3 FP_TEST_WARMUP=1
S="lua:dev=require('devilutionx.dev');lua:dev.level.reset(1,12345);lua:dev.level.warp.dungeon(1);wait:3;lua:dev.fp.on(true);wait:3;lua:dev.fp.killmonsters();lua:dev.player.stats.setAttrToMax();"
for n in "Photon Fang" "Lightbreaker" "Solar Fury" "Coreburn" "Starpiercer" "Meltdown" "Echo Fang" "Silence" "Cataclysm" "Event Horizon" "Nullpoint" "Singularity"; do
  key=${n// /-}
  S+="energyclear;lua:dev.items.equipUnique('$n');lua:dev.player.stats.rejuvenate();wait:2;energytrace;frame:$out/$key.ppm;"
  if [ "$n" = "Photon Fang" ]; then
    for mana in 0 25 50 100; do S+="energymana:$mana:$out/revolver-exact-$mana.ppm;"; done
    S+="lua:dev.items.equipUnique('Helys Event Horizon');wait:2;frame:$out/revolver-horizon.ppm;blockframe:$out/revolver-block.ppm;wait:3;energyclear;lua:dev.items.equipUnique('Photon Fang');lua:dev.items.equipUnique('Photon Fang');wait:2;frame:$out/revolver-dual.ppm;"
  fi
  if [ "${5:-pose}" = full ]; then
    case "$n" in
      "Lightbreaker") S+="energyfire:right;wait:5;frame:$out/sniper-zoom.ppm;energyfire:rightup;" ;;
      "Solar Fury") S+="energymotor:0;wait:20;energytrace;frame:$out/gatling-spinning.ppm;energymotor:0;wait:25;energytrace;frame:$out/gatling-decay.ppm;" ;;
    esac
    case "$n" in
      "Photon Fang"|"Lightbreaker"|"Solar Fury") S+="energyfire:left;wait:18;energytrace;frame:$out/$key-fire.ppm;energyfire:leftup;wait:8;" ;;
    esac
  fi
done
export FP_TEST_STEPS="${S}quit"
cd "$build"
timeout 360 ./devilutionx --diablo --data-dir "$data" --save-dir "$out/isolated/save" --config-dir "$out/isolated/config" -n >"$out/run.log" 2>&1
