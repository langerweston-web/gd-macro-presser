#!/usr/bin/env python3
"""Peko 3D verifier (v2.7.1).

1. Mesh checks on every STL in cad/stl (watertight, bodies, volume, bbox,
   flat bed face, >50° overhang area).
2. Exports every real part from cad/fit_check.scad at rest (pose 0) and full
   stroke (pose 1) and intersects every pair (manifold3d). Any overlap > 0.5 mm³
   that is not an intended mate is a collision.

Needs: openscad, python3 with trimesh + manifold3d + numpy.
Usage: python3 tools/verify_3d.py [--out /tmp/peko_verify]
"""
import argparse, glob, itertools, json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np, trimesh, manifold3d as mf

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAD = os.path.join(ROOT, "cad")

STATIC = ["body", "lid", "ins0", "ins1", "ins2", "spc0", "spc1", "spc2", "axle", "pcb",
          "pcbscrews", "devkit", "usbplug", "barrel", "barrelplug", "terminals", "sd",
          "oled", "buttons"]
MOVING = ["lev0", "lev1", "lev2", "yoke0", "yoke1", "yoke2", "sol0", "sol1", "sol2",
          "pin0", "pin1", "pin2", "tips", "keys"]
# intended mates / one part inside another by design
ALLOWED = {
    frozenset(["tips", "keys"]),          # the tip presses the key (checked separately)
}

def export(name, pose, out):
    dst = os.path.join(out, f"{name}_p{pose}.stl")
    if not os.path.exists(dst):
        subprocess.run(["openscad", "-q", "-o", dst, "-D", f'part="{name}"', "-D", f"pose={pose}",
                        os.path.join(CAD, "fit_check.scad")], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return dst

def load_manifold(path):
    m = trimesh.load(path, force="mesh"); m.merge_vertices()
    M = mf.Manifold(mf.Mesh(vert_properties=np.asarray(m.vertices, dtype=np.float32),
                            tri_verts=np.asarray(m.faces, dtype=np.uint32)))
    return M, m

def mesh_report(path):
    m = trimesh.load(path, force="mesh"); m.merge_vertices()
    n, c = m.face_normals, m.triangles_center
    zmin = m.bounds[0][2]
    bed = (n[:, 2] < -0.999) & (np.abs(c[:, 2] - zmin) < 0.01)
    ov = (n[:, 2] < -np.cos(np.radians(40))) & ~(np.abs(c[:, 2] - zmin) < 0.01)
    return dict(watertight=bool(m.is_watertight), bodies=len(m.split(only_watertight=False)),
                volume=round(float(m.volume), 1), bbox=[round(float(x), 2) for x in m.extents],
                zmin=round(float(zmin), 2), bed_area=round(float(m.area_faces[bed].sum()), 1),
                overhang_gt50_area=round(float(m.area_faces[ov].sum()), 1),
                degenerate=int((m.area_faces < 1e-9).sum()))

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--out", default="/tmp/peko_verify")
    a = ap.parse_args(); os.makedirs(a.out, exist_ok=True)
    res = {"stl": {}, "collisions": {}, "notes": []}
    for p in sorted(glob.glob(os.path.join(CAD, "stl", "*.stl"))):
        res["stl"][os.path.basename(p)] = mesh_report(p)
    jobs = [(n, 0) for n in STATIC + MOVING] + [(n, 1) for n in MOVING]
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as ex:
        paths = dict(zip(jobs, ex.map(lambda j: export(j[0], j[1], a.out), jobs)))
    M = {k: load_manifold(v)[0] for k, v in paths.items()}
    bad = [k for k, v in M.items() if v.status() != mf.Error.NoError]
    if bad: res["notes"].append(f"non-manifold exports: {bad}")
    for pose in (0, 1):
        names = STATIC + MOVING
        hits = []
        for x, y in itertools.combinations(names, 2):
            if frozenset([x, y]) in ALLOWED: continue
            kx = (x, pose if x in MOVING else 0); ky = (y, pose if y in MOVING else 0)
            r = M[kx] ^ M[ky]; v = r.volume()
            if v > 0.5:
                bb = [round(t, 1) for t in r.bounding_box()]
                hits.append(dict(a=x, b=y, mm3=round(v, 2), bbox=bb))
        res["collisions"][f"pose{pose}"] = hits
    # tip vs key: rest gap and stroke
    t0 = trimesh.load(paths[("tips", 0)]); t1 = trimesh.load(paths[("tips", 1)])
    res["tip_drop_mm"] = round(float(t0.bounds[0][2] - t1.bounds[0][2]), 2)
    k0 = trimesh.load(paths[("keys", 0)])
    res["tip_rest_gap_mm"] = round(float(t0.bounds[0][2] - k0.bounds[1][2]), 2)
    json.dump(res, open(os.path.join(a.out, "verify.json"), "w"), indent=1)
    for pose in (0, 1):
        print(f"pose {pose}: {len(res['collisions'][f'pose{pose}'])} collisions")
        for h in res["collisions"][f"pose{pose}"]: print("   ", h)
    print("tip drop", res["tip_drop_mm"], "rest gap", res["tip_rest_gap_mm"])
    for n in res["notes"]: print("NOTE", n)
    return 0

if __name__ == "__main__":
    sys.exit(main())
