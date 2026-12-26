"""Point-source equivalents of the Weir lighting cues, before occlusion.

Each source has E(d) = E0 * R**2 / (R**2 + d**2), with a range fade
beyond 8R. Extrapolate its unfaded inverse-square coefficient as an
isotropic intensity E0 * R**2. This is a sensitivity test for the lamp
budget. It does not count direct light from the rendered plasma.
"""
from math import exp, pi

LUX = 35682 / 1.316893
ORANGE = .2126 + .7152 * .258 + .0722 * .063
FLASH = .2126 + .7152 * .827 + .0722 * .612


def step(x):
    x = max(0, min(1, x))
    return x * x * (3 - 2 * x)


def pulse(t):
    envelope = step((t + .12) / .148) * step((.39 - t) / .35)
    energy = 19 * envelope + (9.4 * exp(-1.79 * t) if t >= 0 else 0)
    return energy, ORANGE + (FLASH - ORANGE) * envelope


def equivalent(radius, exposure):
    return 4 * pi * radius**2 * exposure


def run(hz=10000):
    banks = [(93, .52), (268, .76), (139, .52), (131, .52)]
    # A smoothstep has half the area of its bounding rectangle.
    seconds = (4.236 + .566 / 2) - (.314 + 3.544 / 2)
    preheat = equivalent(546, seconds * LUX * ORANGE * 3.37)
    vents = 0
    for size, gain in banks:
        dose = 0
        for i in range(round(-.12 * hz), round(4.7 * hz)):
            energy, y = pulse((i + .5) / hz)
            if gain * energy > .003:
                dose += gain * energy * y * LUX / hz
        vents += equivalent(1.27 * size, dose)
    total = preheat + vents
    print(f'Preheat {preheat:.5g} lm s, four vents {vents:.5g} lm s')
    for efficacy in (683, 100):
        print(f'{efficacy} lm/W gives {total / efficacy / 1e9:.5f} GJ')


if __name__ == '__main__':
    run()
