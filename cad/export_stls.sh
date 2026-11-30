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
    --autocenter --viewall --camera=0,0,0,55,0,25,400 "$@" "$scad" 2>/dev/null || \
  xvfb-run -a openscad -o "$PREV/$dest" --imgsize=1100,850 --autocenter --viewall "$@" "$scad"
}

# --- v2.7.1 square finger-lever kit (bell-crank + pull yoke) ---
SQ="$ROOT/peko_square_fingers.scad"
run "$SQ" body square_body.stl
run "$SQ" lid enclosure_lid.stl                 # exported upside down (print orientation)
run "$SQ" finger finger_lever.stl               # print 3, flat
run "$SQ" insert solenoid_insert_412.stl        # print 3
run "$SQ" yoke solenoid_yoke.stl                # print 3
run "$SQ" spacer insert_spacer_1mm.stl          # print ~12 (3 per channel nominal + extras)
run "$SQ" soft_tip soft_tip_tpu.stl             # print 3 in TPU
run "$SQ" foam_mat foam_base_mat.stl
run "$SQ" shim height_shim_2mm.stl -D 'shim_t=2'
run "$SQ" shim height_shim_4mm.stl -D 'shim_t=4'

# Accessories
run "$ROOT/peko_arm.scad" damping_pad damping_pad.stl
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1u.stl -D 'key_units=1'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1_25u.stl -D 'key_units=1.25'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_spacebar_6_25u.stl -D 'key_units=6.25'
run "$ROOT/peko_key_adapter.scad" tip plunger_tip.stl
run "$ROOT/peko_key_adapter.scad" quiet_tip quiet_plunger_tip.stl
# Switch stem adapters (replace keycaps) — exported upside down (deck on the bed)
AD="$ROOT/peko_switch_stem_adapter.scad"
run "$AD" adapter switch_stem_adapter_mx_std.stl   -D 'stem="mx"' -D 'fit="std"'   -D 'top_style="socket"'
run "$AD" adapter switch_stem_adapter_mx_tight.stl -D 'stem="mx"' -D 'fit="tight"' -D 'top_style="socket"'
run "$AD" adapter switch_stem_adapter_mx_loose.stl -D 'stem="mx"' -D 'fit="loose"' -D 'top_style="socket"'
run "$AD" adapter switch_stem_adapter_mx_dish_std.stl -D 'stem="mx"' -D 'fit="std"' -D 'top_style="dish"'
run "$AD" adapter switch_stem_adapter_choc_std.stl -D 'stem="choc"' -D 'fit="std"' -D 'top_style="socket"'
run "$ROOT/peko_sensor_holder.scad" holder sensor_holder.stl
run "$ROOT/peko_sensor_holder.scad" suction_ring sensor_suction_ring.stl

# Remove obsolete parts / previews
rm -f "$OUT/unified_body.stl" "$OUT/arm_bridge.stl" "$OUT/arm_tower.stl" "$OUT/arm_rail.stl" \
      "$OUT/solenoid_clamp.stl" "$OUT/enclosure_base.stl" "$OUT/servo_mount.stl"
rm -f "$PREV/unified_body.png" "$PREV/arm_tower.png" "$PREV/arm_rail.png" \
      "$PREV/solenoid_clamp.png" "$PREV/enclosure_base.png" "$PREV/servo_mount.png" \
      "$PREV/fit_exploded.png" "$PREV/fit_finger_mx.png" "$PREV/fit_lid_off.png" "$PREV/fit_section.png"

echo "Rendering previews..."
preview "$SQ" square_body.png -D 'part="body"'
preview "$SQ" enclosure_lid.png -D 'part="lid"'
preview "$SQ" finger_lever.png -D 'part="finger"'
preview "$SQ" solenoid_insert_412.png -D 'part="insert"'
preview "$SQ" solenoid_yoke.png -D 'part="yoke"'
preview "$SQ" soft_tip_tpu.png -D 'part="soft_tip"'
preview "$SQ" foam_base_mat.png -D 'part="foam_mat"'
preview "$SQ" cutaway.png -D 'part="cutaway"'
preview "$SQ" print_orient.png -D 'part="print_orient"'
preview "$ROOT/assembly_preview.scad" assembly_preview.png -D 'pose=0'
preview "$ROOT/assembly_preview.scad" assembly_stroke.png -D 'pose=1'
preview "$SQ" height_shim_2mm.png -D 'part="shim"' -D 'shim_t=2'
preview "$ROOT/peko_key_adapter.scad" quiet_plunger_tip.png -D 'part="quiet_tip"'
preview "$ROOT/peko_key_adapter.scad" plunger_tip.png -D 'part="tip"'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1u.png -D 'part="saddle"' -D 'key_units=1'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1_25u.png -D 'part="saddle"' -D 'key_units=1.25'
preview "$ROOT/peko_key_adapter.scad" key_saddle_spacebar_6_25u.png -D 'part="saddle"' -D 'key_units=6.25'
preview "$AD" switch_stem_adapter.png -D 'part="preview"' -D 'stem="mx"' -D 'fit="std"' -D 'top_style="socket"'
preview "$AD" switch_stem_adapter_bottom.png -D 'part="preview_bottom"'
preview "$AD" switch_stem_adapter_section.png -D 'part="preview_section"'
preview "$AD" switch_stem_adapter_on_switch.png -D 'part="preview_on_switch"'
preview "$AD" switch_stem_adapter_on_keyboard.png -D 'part="preview_on_keyboard"'
preview "$AD" switch_stem_adapter_under_finger.png -D 'part="preview_under_finger"'
preview "$AD" switch_stem_adapter_choc.png -D 'part="preview"' -D 'stem="choc"'
preview "$ROOT/peko_sensor_holder.scad" sensor_holder.png -D 'part="holder"'
preview "$ROOT/peko_arm.scad" damping_pad.png -D 'part="damping_pad"'
# fit-check renders (all real parts placed)
FC="$ROOT/fit_check.scad"
preview "$FC" fit_assembly_rest.png -D 'part="all"' -D 'pose=0'
preview "$FC" fit_assembly_stroke.png -D 'part="all"' -D 'pose=1'
preview "$FC" fit_section_rest.png -D 'part="section"' -D 'pose=0' --camera=0,0,0,80,0,270,330
preview "$FC" fit_section_stroke.png -D 'part="section"' -D 'pose=1' --camera=0,0,0,80,0,270,330
preview "$FC" fit_ports.png -D 'part="all"' --camera=0,0,0,70,0,70,400
preview "$FC" fit_oled.png -D 'part="all"' --camera=0,0,0,65,0,180,400
cp -f "$PREV/square_body.png" "$PREV/enclosure_preview.png" 2>/dev/null || true

# Force binary STL (OpenSCAD may emit ASCII)
python3 - "$OUT" <<'PY'
import struct, pathlib, re, sys
root = pathlib.Path(sys.argv[1])

def to_bin(path: pathlib.Path):
    data = path.read_bytes()
    if not data.lstrip()[:5].lower().startswith(b'solid'):
        # already binary (or empty)
        if len(data) >= 84 and data[80:84] != b'solid':
            print('keep binary', path.name, path.stat().st_size)
            return
    text = data.decode('utf-8', errors='ignore')
    verts, norms = [], []
    for m in re.finditer(
        r'facet\s+normal\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+'
        r'outer\s+loop\s+'
        r'vertex\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+'
        r'vertex\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+'
        r'vertex\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+([eE0-9+.\-]+)\s+'
        r'endloop\s+endfacet', text, re.I | re.S):
        nums = [float(x) for x in m.groups()]
        norms.append(nums[0:3]); verts.append(nums[3:12])
    if not verts:
        print('skip', path.name); return
    out = bytearray(b'Peko binary STL'.ljust(80, b'\0'))
    out += struct.pack('<I', len(verts))
    for n, v in zip(norms, verts):
        out += struct.pack('<12fH', *n, *v, 0)
    path.write_bytes(out)
    print(f'binary {path.name}: {len(verts)} tris, {path.stat().st_size} B')

for p in sorted(root.glob('*.stl')):
    to_bin(p)
PY

echo "Done -> $OUT"
ls -la "$OUT"
ls -la "$PREV"
