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

# --- v2.6 square finger-lever kit ---
run "$ROOT/peko_square_fingers.scad" body square_body.stl
run "$ROOT/peko_square_fingers.scad" lid enclosure_lid.stl
run "$ROOT/peko_square_fingers.scad" finger finger_lever.stl
run "$ROOT/peko_square_fingers.scad" insert solenoid_insert_412.stl
run "$ROOT/peko_square_fingers.scad" soft_tip soft_tip_tpu.stl
run "$ROOT/peko_square_fingers.scad" foam_mat foam_base_mat.stl
run "$ROOT/peko_square_fingers.scad" shim height_shim_2mm.stl -D 'shim_t=2'
run "$ROOT/peko_square_fingers.scad" shim height_shim_4mm.stl -D 'shim_t=4'

# Accessories
run "$ROOT/peko_arm.scad" damping_pad damping_pad.stl
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1u.stl -D 'key_units=1'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_1_25u.stl -D 'key_units=1.25'
run "$ROOT/peko_key_adapter.scad" saddle key_saddle_spacebar_6_25u.stl -D 'key_units=6.25'
run "$ROOT/peko_key_adapter.scad" tip plunger_tip.stl
run "$ROOT/peko_key_adapter.scad" quiet_tip quiet_plunger_tip.stl
# MX stem adapters (replace keycaps) — tolerance variants
run "$ROOT/peko_switch_stem_adapter.scad" adapter switch_stem_adapter_mx_std.stl \
  -D 'stem="mx"' -D 'fit="std"' -D 'top_style="socket"'
run "$ROOT/peko_switch_stem_adapter.scad" adapter switch_stem_adapter_mx_tight.stl \
  -D 'stem="mx"' -D 'fit="tight"' -D 'top_style="socket"'
run "$ROOT/peko_switch_stem_adapter.scad" adapter switch_stem_adapter_mx_loose.stl \
  -D 'stem="mx"' -D 'fit="loose"' -D 'top_style="socket"'
run "$ROOT/peko_switch_stem_adapter.scad" adapter switch_stem_adapter_mx_dish_std.stl \
  -D 'stem="mx"' -D 'fit="std"' -D 'top_style="dish"'
run "$ROOT/peko_switch_stem_adapter.scad" adapter switch_stem_adapter_choc_std.stl \
  -D 'stem="choc"' -D 'fit="std"' -D 'top_style="socket"'
run "$ROOT/peko_sensor_holder.scad" holder sensor_holder.stl
run "$ROOT/peko_sensor_holder.scad" suction_ring sensor_suction_ring.stl

# Remove obsolete L-bridge / arm / servo parts
rm -f "$OUT/unified_body.stl" \
      "$OUT/arm_bridge.stl" \
      "$OUT/arm_tower.stl" \
      "$OUT/arm_rail.stl" \
      "$OUT/solenoid_clamp.stl" \
      "$OUT/enclosure_base.stl" \
      "$OUT/servo_mount.stl"

rm -f "$PREV/unified_body.png" "$PREV/arm_tower.png" "$PREV/arm_rail.png" \
      "$PREV/solenoid_clamp.png" "$PREV/enclosure_base.png" "$PREV/servo_mount.png"

echo "Rendering previews..."
preview "$ROOT/peko_square_fingers.scad" square_body.png -D 'part="body"'
preview "$ROOT/peko_square_fingers.scad" enclosure_lid.png -D 'part="lid"'
preview "$ROOT/peko_square_fingers.scad" finger_lever.png -D 'part="finger"'
preview "$ROOT/peko_square_fingers.scad" solenoid_insert_412.png -D 'part="insert"'
preview "$ROOT/peko_square_fingers.scad" soft_tip_tpu.png -D 'part="soft_tip"'
preview "$ROOT/peko_square_fingers.scad" foam_base_mat.png -D 'part="foam_mat"'
preview "$ROOT/peko_square_fingers.scad" cutaway.png -D 'part="cutaway"'
preview "$ROOT/assembly_preview.scad" assembly_preview.png
preview "$ROOT/peko_square_fingers.scad" height_shim_2mm.png -D 'part="shim"' -D 'shim_t=2'
preview "$ROOT/peko_key_adapter.scad" quiet_plunger_tip.png -D 'part="quiet_tip"'
preview "$ROOT/peko_key_adapter.scad" key_saddle_1u.png -D 'part="saddle"' -D 'key_units=1'
preview "$ROOT/peko_switch_stem_adapter.scad" switch_stem_adapter.png \
  -D 'part="preview"' -D 'stem="mx"' -D 'fit="std"' -D 'top_style="socket"'
preview "$ROOT/peko_switch_stem_adapter.scad" switch_stem_adapter_under_finger.png \
  -D 'part="preview_under_finger"' -D 'stem="mx"' -D 'fit="std"' -D 'top_style="socket"'
preview "$ROOT/peko_sensor_holder.scad" sensor_holder.png -D 'part="holder"'
preview "$ROOT/peko_arm.scad" damping_pad.png -D 'part="damping_pad"'
cp -f "$PREV/square_body.png" "$PREV/enclosure_preview.png" 2>/dev/null || true

# Force binary STL (OpenSCAD may emit ASCII)
python3 - <<'PY'
import struct, pathlib, re
root = pathlib.Path("'''$OUT'''")
# fix path
root = pathlib.Path('''$OUT''')
PY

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
