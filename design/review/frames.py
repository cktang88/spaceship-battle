#!/usr/bin/env python3
"""Check service diagram corners against each unposed outer convex envelope.

From the project root run python3 -B design/review/frames.py.
Python 3.10+, NumPy and SciPy. GLBs ship with the project.
--atlas also checks the reduced meshes in a rebuilt workshop cache.
--suggest estimates a single affine contraction per axis of each hull.
These are necessary envelope checks, never proof of a physical fit.
"""
import argparse
import csv
from itertools import product
import json
from pathlib import Path
import struct
import sys
import numpy as np
from scipy.spatial import ConvexHull
from scipy.spatial.transform import Rotation

BASE = Path(__file__).resolve().parents[2]


def read(name):
    with (BASE/"design"/"plans"/(name+".csv")).open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def glb(key):
    data = (BASE/"design"/"models"/(key+".glb")).read_bytes()
    magic, version, size, length, kind = struct.unpack_from("<4sIII4s", data)
    if magic != b"glTF" or version != 2 or size != len(data) or kind != b"JSON":
        raise ValueError(key)
    j = json.loads(data[20:20+length])
    clouds = []
    for node in j["nodes"]:
        if "mesh" not in node:
            continue
        pos = np.array(node.get("translation", [0.,0.,0.]))
        rot = Rotation.from_quat(node.get("rotation", [0.,0.,0.,1.])).as_matrix()
        for p in j["meshes"][node["mesh"]]["primitives"]:
            a = j["accessors"][p["attributes"]["POSITION"]]
            b = j["bufferViews"][a["bufferView"]]
            if a["componentType"]!=5126 or a["type"]!="VEC3" or b.get("byteStride",12)!=12:
                raise ValueError("Expected packed FLOAT VEC3")
            origin = 28+length+b.get("byteOffset",0)+a.get("byteOffset",0)
            xyz = np.frombuffer(data,offset=origin,count=a["count"]*3,dtype="<f4").reshape(-1,3)
            clouds.append(xyz@rot.T+pos)
    return np.concatenate(clouds)


def geometry(key, atlas):
    clouds = [glb(key)]
    if atlas and key not in ("needle","picket","pod","razor"):
        sys.path.insert(0,str(BASE/"studio"))
        from models import parts
        clouds.append(np.concatenate([p[4] for p in parts(key,1)]))
    return np.unique(np.concatenate([ConvexHull(c).equations for c in clouds]).round(10),axis=0)


def points(r):
    center = np.array([float(r[k+"_m"]) for k in "xyz"])
    half = np.array([float(r["d"+k+"_m"])/2 for k in "xyz"])
    pts = np.array([[0,0,0],*product((-1,1),repeat=3)])*half
    return Rotation.from_euler("x",float(r["roll"]),degrees=True).apply(pts)+center


def distance(points, facets):
    normal, z = facets[:,:3], facets[:,3]
    return (points@normal.T+z).max(axis=-1)


def suggest(key, pts, facets, clearance):
    """Find scale factors maximizing the preserved volume, allowing a safety margin."""
    from scipy.optimize import minimize
    # Locate only constraints active for some scale between 0 and 1.
    a = pts[:,1:].reshape(-1,3)[:,None,:] * facets[None,:,:3]
    upper = -facets[None,:,3]-clearance
    keep = np.maximum(0,a).sum(axis=-1)>upper
    if not np.any(keep):
        return [1.,1.,1.]
    b = np.broadcast_to(upper, keep.shape)[keep]
    a = a[keep]
    if key=="gate":
        a = np.column_stack((a[:,0],a[:,1]+a[:,2]))
    a = a/b[:,None]
    result = minimize(lambda x:-np.log(x).sum(), np.full(a.shape[1], .7), method="SLSQP",
        jac=lambda x:-1/x,bounds=[(.18,1)]*a.shape[1],
        constraints=[{"type":"ineq","fun":lambda x:1.-a@x,"jac":lambda x:-a}],
        options={"maxiter":160, "ftol":1.e-8})
    if not result.success:
        raise ValueError(result.message)
    rounded = np.floor(result.x*1000+.00001)*.001
    xyz = rounded[[0,1,1]] if key=="gate" else rounded
    return xyz.round(3).tolist()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--atlas",action="store_true")
    ap.add_argument("--suggest",action="store_true")
    args=ap.parse_args()
    rows = read("bays")
    fails = 0
    print("Hull | centers outside | boxes outside | greatest signed face distance, m | optional XYZ")
    for ship in read("fleet"):
        key = ship["key"]
        subset = [r for r in rows if r["hull"]==key]
        pts = np.stack([points(r) for r in subset])
        eq = geometry(key,args.atlas)
        d = distance(pts,eq)
        centers = [r["id"] for r,g in zip(subset,d) if g[0]>.001]
        outside = int((d.max(axis=1)>.001).sum())
        fails += outside
        info=""
        if args.suggest and outside:
            clearance = min(float(ship[j]) for j in ("length","height","beam"))*.002
            factors = suggest(key,pts,eq,clearance)
            peak = np.max(distance(pts*np.array(factors),eq))
            info = f"{factors}  adjusted {peak:+.3f} m"
        print(f"{key:8} {','.join(centers) or '–':15} {outside:3d} {d.max():+10.3f}   {info}",flush=True)
    print("Outside", fails,"of",len(rows))


if __name__=="__main__":
    main()
