"""Check the fitted vent origins against intact detail-2 triangles.

Read the production binary models from TARE_MESH_DIR. The origin is in the
body frame before separation, before the small outward optical offset.
"""
import math
import os
from pathlib import Path
import struct
import numpy as np

# Site in km, clock where articulated fittings freeze or take the first hit.
SITES = {
    "picket": [(89.51, (-.0781978, .0625973, .0119285)),
               (89.51, (.195764, -.038643, .0896465))],
    "thorn": [(165.291, (-.139075, .158607, -.0971499)),
              (165.291, (.190596, .134299, -.026196))],
    "writ": [(171.338, (-.799791, .19088, .160447))],
    "tender": [(183.70, (-.473, .17106, .36306)),
               (185.12, (-.256, .079, .493898)),
               (185.12, (.842, .02, .314822)),
               (185.12, (-.82, -.244385, -.05))],
}


def arrays(path):
    with path.open('rb') as stream:
        def count():
            return struct.unpack('<I', stream.read(4))[0]

        stream.seek(24)  # sketch scale and offset
        for _ in range(count()):
            mode, x, y, z, *motion = struct.unpack('<I7f', stream.read(32))
            points = np.fromfile(stream, '<f4', count() * 3).reshape(-1, 3)
            faces = np.fromfile(stream, '<u4', count() * 3).reshape(-1, 3)
            stream.seek(count() * 4, 1)  # paint and tint
            cross = np.array(((0, -z, y), (z, 0, -x), (-y, x, 0)))
            yield mode, cross, np.array(motion[:3]), motion[-1], points, faces


def distance(point, clock, parts):
    """Find the closest point on each face within a 1 mm search margin."""
    best = math.inf
    for mode, cross, pivot, speed, vertices, faces in parts:
        # Rotate the query into the rest pose to avoid moving the mesh.
        query = point
        if mode:
            a = clock * speed
            if mode == 3:
                a = .85 * math.sin(a + .6 * pivot[0])
            rotation = np.eye(3) - math.sin(a) * cross + (1 - math.cos(a)) * (cross @ cross)
            query = pivot + rotation @ (point - pivot)
        # Reject any triangle entirely to one side of the local box.
        keep = np.ones(len(faces), dtype=bool)
        for axis in range(3):
            delta = vertices[:, axis].astype(float) - query[axis]
            keep &= ~((delta > 1e-6)[faces].all(axis=1) | (delta < -1e-6)[faces].all(axis=1))
        for a, b, c in vertices[faces[keep]].astype(float) - query:
            n = np.cross(b - a, c - a)
            if np.dot(n, n) <= 1e-25:
                continue
            inside = True
            for start, end in ((a, b), (b, c), (c, a)):
                edge = end - start
                inside &= np.dot(n, np.cross(start, edge)) >= 0
                u = np.clip(-np.dot(start, edge) / np.dot(edge, edge), 0, 1)
                best = min(best, np.linalg.norm(start + u * edge))
            if inside:
                best = min(best, abs(np.dot(a, n)) / np.linalg.norm(n))
    return best * 1e6


def main():
    root = Path(os.environ['TARE_MESH_DIR'])
    worst = 0
    for hull, entries in SITES.items():
        parts = list(arrays(root / f'{hull}2.dat'))
        for t, point in entries:
            mm = distance(np.array(point), t, parts)
            print(f'{hull:6} {t:7.3f} {point}   {mm:.4f} mm')
            worst = max(worst, mm)
    if worst > 1:
        raise SystemExit('Vent outside 1 mm tolerance. Check the model build and fitted coordinates.')


if __name__ == '__main__':
    main()
