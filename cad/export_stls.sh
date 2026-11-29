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
  xvfb-run -a openscad -o "$PREV/$dest" --imgsize=1100,850 --colorscheme=Tomorrow \
    --autocenter --viewall "$@" "$scad" || \
  xvfb-run -a openscad -o "$PREV/$dest" --imgsize=1100,850 --autocenter --viewall "$@" "$scad"
}

# --- Primary unified kit ---
run "$ROOT/peko_unified_body.scad" body unified_body.stl
run "$ROOT/peko_unified_body.scad" lid enclosure_lid.stl
run "$ROOT/peko_unified_body.scad" shim height_shim_2mm.stl -D 'shim_t=2'
run "$ROOT/peko_unified_body.scad" shim height_shim_4mm.stl -D 'shim_t=4'

# Keep small accessories
run "$ROOT/peko_arm.scad" damping_pad damping_pad.stl
run "$ROOT/peko_arm.scad" servo_mount servo_mount.stl
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1u.stl -D 'key_units=1'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1_25u.stl -D 'key_units=1.25'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_spacebar_6_25u.stl -D 'key_units=6.25'
run "$ROOT/peko_key_adapter.scad" tip plunger_tip.stl
run "$ROOT/peko_key_adapter.scad" quiet_tip quiet_plunger_tip.stl
run "$ROOT/peko_sensor_holder.scad" holder sensor_holder.stl
run "$ROOT/peko_sensor_holder.scad" suction_ring sensor_suction_ring.stl

# Remove obsolete separate clamp / rail / tower / old base STLs
rm -f "$OUT/arm_bridge.stl" \
      "$OUT/arm_tower.stl" \
      "$OUT/arm_rail.stl" \
      "$OUT/solenoid_clamp.stl" \
      "$OUT/enclosure_base.stl"

# Remove obsolete previews for merged parts
rm -f "$PREV/arm_tower.png" "$PREV/arm_rail.png" "$PREV/solenoid_clamp.png" \
      "$PREV/enclosure_base.png"

echo "Rendering previews..."
preview "$ROOT/peko_unified_body.scad" unified_body.png -D 'part="body"'
preview "$ROOT/peko_unified_body.scad" enclosure_lid.png -D 'part="lid"'
preview "$ROOT/peko_unified_body.scad" height_shim_2mm.png -D 'part="shim"' -D 'shim_t=2'
preview "$ROOT/assembly_preview.scad" assembly_preview.png
preview "$ROOT/peko_key_adapter.scad" quiet_plunger_tip.png -D 'part="quiet_tip"'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1u.png -D 'part="saddle"' -D 'key_units=1'
preview "$ROOT/peko_sensor_holder.scad" sensor_holder.png -D 'part="holder"'
preview "$ROOT/peko_arm.scad" damping_pad.png -D 'part="damping_pad"'
preview "$ROOT/peko_arm.scad" servo_mount.png -D 'part="servo_mount"'
# Alias for docs that still mention enclosure_preview
cp -f "$PREV/unified_body.png" "$PREV/enclosure_preview.png" 2>/dev/null || true

echo "Done -> $OUT"
ls -la "$OUT"
ls -la "$PREV"
