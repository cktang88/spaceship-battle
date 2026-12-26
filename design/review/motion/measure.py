"""Read the neutral 1920 × 804 excerpts with FFmpeg. No renderer needed."""

from pathlib import Path
import subprocess

import numpy as np


CLIPS = Path("workshop/neutral")
W, H = 1920, 804


def frames(key, count):
    size = W * H * 3 // 2
    args = [
        "ffmpeg", "-nostdin", "-v", "error", "-threads", "1",
        "-filter_threads", "1", "-i", str(CLIPS / f"{key}.mp4"),
        "-an", "-pix_fmt", "yuv420p", "-threads", "1", "-f", "rawvideo", "-",
    ]
    with subprocess.Popen(args, stdout=subprocess.PIPE) as proc:
        for frame in range(count):
            raw = proc.stdout.read(size)
            if len(raw) != size:
                raise ValueError(f"{key} truncated at frame {frame}")
            y = np.frombuffer(raw, np.uint8, W * H)
            cb = np.frombuffer(raw, np.uint8, W * H // 4, W * H)
            yield y.reshape(H, W), cb.reshape(H // 2, W // 2)
        if proc.stdout.read(1):
            raise ValueError(f"{key} contains extra frames")
        if proc.wait():
            raise RuntimeError(f"Could not decode {key}")


def steps(label, values, offset=0):
    a = np.asarray(values, float)
    p = np.percentile(a, [0, 50, 100])
    changes = np.abs(np.diff(a))
    q = np.percentile(changes, [50, 95, 100])
    where = changes.argmax() + 1 + offset
    print(f"{label} min/median/max {p.round(3)}")
    print(f"  successive changes p50/95/max {q.round(3)}")
    if p[1]:
        print(f"  as % of median {(100 * q / p[1]).round(3)}, largest into f{where}")


def launch():
    glint, belly, row, width, border = [], [], [], [], []
    x, y = 1377, 245
    for start, count in ((0, 48), (48, 72)):
        for j, (image, _) in enumerate(frames(f"16-{start:04d}", count)):
            i = start + j
            if 44 <= i <= 80:
                glint.append(image[146:401, 430:690].max(axis=0).mean())
            if i >= 83:
                belly.append(np.mean(image[289:358, 564:733] <= 20))
            if 48 <= i <= 92:
                # Follow one isolated craft to the last full window before
                # the bottom edge. It moves about one body length in six frames.
                for _ in range(2):
                    yy, xx = np.nonzero(image[y-40:y+40, x-62:x+62] > 36)
                    x += int((xx.min() + xx.max()) * 0.5 - 62)
                    y += int((yy.min() + yy.max()) * 0.5 - 40)
                box = image[y-40:y+40, x-62:x+62].astype(np.int16)
                border.append(max(box[[0, -1], :].max(), box[:, [0, -1]].max()))
                row.append(np.maximum(box - 16, 0).sum())
                columns = np.flatnonzero(box.max(axis=0) > 36)
                width.append(columns[-1] - columns[0] + 1)
    steps("16 · glint, mean column maximum", glint, 44)
    print(f"  peak f{np.argmax(glint) + 44}, at joint {glint[3]:.2f} / {glint[4]:.2f}")
    print(f"16 · min fraction of belly at or below 20 {min(belly):.5f}")
    steps("16 · distant hull, integral over black", row, 48)
    print(f"  width over 36 from {min(width)} to {max(width)} px, border max {max(border)}")
    print(f"  last centre {x}, {y}, dimming steps {np.sum(np.diff(row) < 0)}")


def wide():
    values = []
    for image, _ in frames("17-0000", 72):
        target = image[604:646, 1029:1121].astype(np.int16)
        values.append(np.maximum(target - 155, 0).sum())
    steps("17 · three engines, integral over 155", values)


def pursuit_camera(frame):
    # The eye and aim in shot 18 live in the same rolling body frame.
    # Work directly in those coordinates, in metres, at exposure centre.
    # The subpixel vibration is omitted in these broad strip samples.
    u = (frame + 0.5) / 144
    eye = np.array([-39.4 - 1.4*u, 16.4 - 1.2*u, 25.2 + 2.2*u])
    forward = np.array([-6., -3.3, -1.]) - eye
    forward /= np.linalg.norm(forward)
    right = np.cross(forward, [0., 1., 0.])
    right /= np.linalg.norm(right)
    up = np.cross(right, forward)
    roll = np.deg2rad(5.61 - 12.3*u)
    right, up = (
        right*np.cos(roll) - up*np.sin(roll),
        right*np.sin(roll) + up*np.cos(roll),
    )
    # The short kick at t=2.51 s moves the sampling strips several pixels.
    dt = (frame + 0.5) / 24 - 2.51
    if dt >= 0:
        k = np.deg2rad(0.247 * np.exp(-4.65*dt))
        forward += k * (right*np.sin(51*dt) + 0.46*up*np.sin(39*dt))
        forward /= np.linalg.norm(forward)
        up = np.cross(right, forward)
        up /= np.linalg.norm(up)
        right = np.cross(forward, up)
    basis = np.stack([right, -up, forward])
    focal = 960 / np.tan(np.deg2rad((58.6 - 1.19*u) / 2))

    def project(points):
        d = (np.asarray(points) - eye) @ basis.T
        return d[..., :2] / d[..., 2:] * focal + [959.5, 401.5]

    # Upper edge of the r1 rim at x = -18.916, y = 1.267 - .36.
    # The line of sight to a strip point at x = -16.66 must clear this edge.
    alpha = (18.916 - 16.66) / (-eye[0] - 16.66)
    ymax = (0.907 - alpha*eye[1]) / (1 - alpha)
    fraction = np.clip((ymax + 0.935) / (0.126 + 0.935), 0, 1)
    return project, fraction


def strip(image, project, x, y, z0, z1, offsets):
    (x0, y0), (x1, y1) = project([(x, y, z0), (x, y, z1)])
    xx = np.arange(np.ceil(x0), np.ceil(x1), dtype=int)
    yy = np.rint(y0 + (y1 - y0)*(xx - x0)/(x1 - x0)).astype(int)
    return image[yy[None, :] + np.asarray(offsets)[:, None], xx[None, :]]


def fin_pitch(project, side):
    # Project successive lower fin tips perpendicular to their long edges.
    pitch = 6.25 / 72
    z = 0.5 + (np.arange(72) + 0.5) * pitch
    tips = project([(-18.24, -1.534, side*(k + 0.071)) for k in z])
    belts = project([(-17.067, -1.352, side*(k + 0.012)) for k in z])
    axis = (tips - belts)[:-1]
    normal = np.stack([-axis[:, 1], axis[:, 0]], axis=1)
    spacing = np.abs(np.sum(np.diff(tips, axis=0) * normal, axis=1))
    return spacing / np.linalg.norm(normal, axis=1)


def wake_offset(y, cb):
    # The little escort crosses left under K7. Take the leftmost cluster
    # of white points to separate it from the orange burst to its right.
    yy, xx = np.nonzero(y[600:740, 738:900] > 180)
    if not xx.size:
        return None
    mask = xx <= xx.min() + 22
    white = np.array([xx[mask].mean() + 738, yy[mask].mean() + 600])
    # Sample blue near the maxima of the three plumes, in luma coordinates.
    patch = cb[300:370, 330:462]
    yy, xx = np.nonzero(patch > max(132, int(patch.max()) - 6))
    if not xx.size:
        return None
    blue = np.array([2*xx.mean() + 660, 2*yy.mean() + 600])
    return blue - white


def pursuit():
    rails, guides, fins, bounds, pitch = [], [], [], [], []
    wake = []
    for start in (0, 72):
        for j, (image, cb) in enumerate(frames(f"18-{start:04d}", 72)):
            if start + j >= 119:
                wake.append(wake_offset(image, cb))
            project, fraction = pursuit_camera(start + j)
            bounds.append(fraction)
            r, g, f, p = [], [], [], []
            for side, rz, fz in [
                (-1, (-5.75, -3.), (-4.25, -1.5)),
                (1, (0.86, 4.4), (2.35, 5.6)),
            ]:
                rail = strip(image, project, -16.66, -1.194, *rz, range(-2, 3))
                guide = strip(image, project, -16.66, -0.89, *rz, range(-2, 3))
                grille = strip(image, project, -18.24, -1.534, *fz, range(-4, 0))
                r.append(rail.mean(axis=1).max())
                g.append(guide.mean())
                f.append(grille.mean())
                p.append(np.median(fin_pitch(project, side)))
            rails.append(r)
            guides.append(g)
            fins.append(f)
            pitch.append(p)
    print(f"18 · maximum visible guide fraction {bounds[0]:.4f} to {bounds[-1]:.4f}")
    for i, side in enumerate(("left", "right")):
        print(f"18 · {side} slot")
        values = np.asarray(pitch)[:, i]
        print(f"  range of median fin pitch {values.min():.3f} to {values.max():.3f} px")
        for name, source in (("lower rail", rails), ("guide", guides), ("fins", fins)):
            values = np.asarray(source)[:, i]
            groups = [values[:72], values[79:114], values[120:]]
            print(f"  {name} median before/during/after", np.round([np.median(g) for g in groups], 3))
            steps(f"  {name}", values)
    print("18 · blue wake centre relative to white nozzles [dx, dy] px")
    for frame in (119, 128, 131, 135, 138, 143):
        d = wake[frame - 119]
        print(f"  f{frame}", d.round(1) if d is not None else "no isolated signal")
    if all(d is not None for d in wake):
        distances = np.linalg.norm(wake, axis=1)
        print(f"  maximum {distances.max():.2f} px at f{119 + distances.argmax()}")


if __name__ == "__main__":
    launch()
    wide()
    pursuit()
