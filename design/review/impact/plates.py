"""Display-code tests for local preview PPM files archived during production."""
from pathlib import Path
import numpy as np
from PIL import Image


def compare(path):
    shot, frame = map(int, path.stem.split('-'))
    with Image.open(path) as im:
        picture = np.asarray(im)
    h, w = picture.shape[:2]
    near = np.min(picture, axis=2) >= 245
    print(f'{path.parent.name:10} {shot:02}/{frame:03} {w}x{h}   {near.sum():5} white', end='')
    if shot == 11 and frame == 72:
        roi = near[round(.20*h):round(.70*h), round(.34*w):round(.62*w)]
        print(f'   wound {roi.sum()}/{roi.size} ({roi.mean():.3%})', end='')
    if shot == 26:
        roi = picture[round(174*h/302):round(216*h/302), round(570*w/720):round(619*w/720)]
        print(f'   bow luma {np.mean(roi @ [.2126, .7152, .0722]):6.2f}', end='')
    print()


if __name__ == '__main__':
    cases = {11: (60, 72, 78), 14: (27, 39, 51, 63, 65, 74, 75, 83, 87, 92, 99, 101), 23: (59, 73),
             25: (84,), 26: (94, 100, 106, 112, 118, 124)}
    for folder in ['survey36', 'vents40', 'vents41', 'vents42']:
        for shot, frames in cases.items():
            for frame in frames:
                p = Path('workshop', folder, f'{shot:02}-{frame:04}.ppm')
                if p.exists():
                    compare(p)
