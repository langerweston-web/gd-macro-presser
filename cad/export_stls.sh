#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="$ROOT/stl"
mkdir -p "$OUT"

run() {
  local scad="$1"
  local part="$2"
  local dest="$3"
  shift 3
  echo "Exporting $dest ..."
  xvfb-run -a openscad -o "$OUT/$dest" -D "part=\"$part\"" "$@" "$scad"
}

run "$ROOT/peko_enclosure.scad" base enclosure_base.stl
run "$ROOT/peko_enclosure.scad" lid enclosure_lid.stl
run "$ROOT/peko_arm.scad" tower arm_tower.stl
run "$ROOT/peko_arm.scad" bridge arm_bridge.stl
run "$ROOT/peko_arm.scad" solenoid_clamp solenoid_clamp.stl
run "$ROOT/peko_arm.scad" servo_mount servo_mount.stl
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1u.stl -D 'key_units=1'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1_25u.stl -D 'key_units=1.25'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_spacebar_6_25u.stl -D 'key_units=6.25'
run "$ROOT/peko_key_adapter.scad" tip plunger_tip.stl

echo "Done -> $OUT"
ls -la "$OUT"
