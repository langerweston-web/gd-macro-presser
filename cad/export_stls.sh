#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="$ROOT/stl"
PREV="$ROOT/previews"
mkdir -p "$OUT" "$PREV"

run() {
  local scad="$1"
  local part="$2"
  local dest="$3"
  shift 3
  echo "Exporting $dest ..."
  xvfb-run -a openscad -o "$OUT/$dest" -D "part=\"$part\"" "$@" "$scad"
}

preview() {
  local scad="$1"
  local dest="$2"
  shift 2
  echo "Preview $dest ..."
  xvfb-run -a openscad -o "$PREV/$dest" --imgsize=1000,800 --colorscheme=Tomorrow \
    --camera=200,80,120,0,0,0,450 --autocenter --viewall "$@" "$scad" || \
  xvfb-run -a openscad -o "$PREV/$dest" --imgsize=1000,800 --autocenter --viewall "$@" "$scad"
}

run "$ROOT/peko_enclosure.scad" base enclosure_base.stl
run "$ROOT/peko_enclosure.scad" lid enclosure_lid.stl
run "$ROOT/peko_arm.scad" tower arm_tower.stl
run "$ROOT/peko_arm.scad" rail arm_rail.stl
run "$ROOT/peko_arm.scad" solenoid_clamp solenoid_clamp.stl
run "$ROOT/peko_arm.scad" servo_mount servo_mount.stl
run "$ROOT/peko_arm.scad" damping_pad damping_pad.stl
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1u.stl -D 'key_units=1'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1_25u.stl -D 'key_units=1.25'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_spacebar_6_25u.stl -D 'key_units=6.25'
run "$ROOT/peko_key_adapter.scad" tip plunger_tip.stl
run "$ROOT/peko_key_adapter.scad" quiet_tip quiet_plunger_tip.stl
run "$ROOT/peko_sensor_holder.scad" holder sensor_holder.stl
run "$ROOT/peko_sensor_holder.scad" suction_ring sensor_suction_ring.stl

# Remove obsolete single-bridge name if present
rm -f "$OUT/arm_bridge.stl"

echo "Rendering previews..."
for name in enclosure_base enclosure_lid arm_tower arm_rail solenoid_clamp servo_mount \
            damping_pad key_saddle_1u quiet_plunger_tip sensor_holder; do
  preview "$OUT/${name}.stl" "${name}.png" 2>/dev/null || true
done
# OpenSCAD can preview SCAD better for assembly
preview "$ROOT/assembly_preview.scad" assembly_preview.png
preview "$ROOT/peko_arm.scad" arm_rail.png -D 'part="rail"'
preview "$ROOT/peko_arm.scad" solenoid_clamp.png -D 'part="solenoid_clamp"'
preview "$ROOT/peko_enclosure.scad" enclosure_base.png -D 'part="base"'
preview "$ROOT/peko_enclosure.scad" enclosure_lid.png -D 'part="lid"'
preview "$ROOT/peko_key_adapter.scad" quiet_plunger_tip.png -D 'part="quiet_tip"'
preview "$ROOT/peko_sensor_holder.scad" sensor_holder.png -D 'part="holder"'
preview "$ROOT/peko_arm.scad" arm_tower.png -D 'part="tower"'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1u.png -D 'part="saddle"' -D 'key_units=1'
preview "$ROOT/peko_key_adapter.scad" plunger_tip.png -D 'part="tip"'
preview "$ROOT/peko_arm.scad" servo_mount.png -D 'part="servo_mount"'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1_25u.png -D 'part="saddle"' -D 'key_units=1.25'
preview "$ROOT/peko_key_adapter.scad" key_saddle_spacebar_6_25u.png -D 'part="saddle"' -D 'key_units=6.25'

echo "Done -> $OUT"
ls -la "$OUT"
ls -la "$PREV"
