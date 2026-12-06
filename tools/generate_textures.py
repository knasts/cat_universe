import os
import numpy as np
from PIL import Image

WIDTH = 1024
HEIGHT = 512
OUTPUT_DIRECTORY = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "textures")


def sphere_directions():
    u = (np.arange(WIDTH) + 0.5) / WIDTH
    v = (np.arange(HEIGHT) + 0.5) / HEIGHT
    longitude, latitude = np.meshgrid(u * 2.0 * np.pi, np.pi / 2.0 - v * np.pi)
    x = np.cos(latitude) * np.cos(longitude)
    y = np.sin(latitude)
    z = np.cos(latitude) * np.sin(longitude)
    return np.stack([x, y, z], axis=-1).astype(np.float32)


def hash_lattice(ix, iy, iz, seed):
    mask = 0xFFFFFFFF
    a = (ix.astype(np.int64) & mask).astype(np.uint32)
    b = (iy.astype(np.int64) & mask).astype(np.uint32)
    c = (iz.astype(np.int64) & mask).astype(np.uint32)
    with np.errstate(over="ignore"):
        h = (a * np.uint32(73856093)) ^ (b * np.uint32(19349663)) ^ (c * np.uint32(83492791)) ^ np.uint32((seed * 2654435761) & mask)
        h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
        h = h ^ (h >> np.uint32(16))
    return (h & np.uint32(0xFFFFFF)).astype(np.float32) / np.float32(0xFFFFFF)


def value_noise(points, frequency, seed):
    p = points * frequency
    base = np.floor(p)
    f = p - base
    f = f * f * (3.0 - 2.0 * f)
    ix, iy, iz = base[..., 0], base[..., 1], base[..., 2]
    result = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                corner = hash_lattice(ix + dx, iy + dy, iz + dz, seed)
                wx = f[..., 0] if dx else 1.0 - f[..., 0]
                wy = f[..., 1] if dy else 1.0 - f[..., 1]
                wz = f[..., 2] if dz else 1.0 - f[..., 2]
                result = result + corner * wx * wy * wz
    return result


def fbm(points, frequency, octaves, seed):
    total = 0.0
    amplitude = 0.5
    norm = 0.0
    for octave in range(octaves):
        total = total + amplitude * value_noise(points, frequency * (2 ** octave), seed + octave * 17)
        norm += amplitude
        amplitude *= 0.5
    return total / norm


def smoothstep(edge0, edge1, x):
    t = np.clip((x - edge0) / (edge1 - edge0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def blend(color_a, color_b, t):
    t = t[..., None]
    return np.array(color_a, dtype=np.float32) * (1.0 - t) + np.array(color_b, dtype=np.float32) * t


def paint_rods(image, directions, rng, count, palette, length, width, region_mask):
    for _ in range(count):
        center = rng.normal(size=3).astype(np.float32)
        center /= np.linalg.norm(center)
        angle_to_center = directions @ center
        near = np.nonzero(angle_to_center > np.cos(length * 2.0))
        if len(near[0]) == 0:
            continue
        if region_mask is not None and region_mask[near].mean() < 0.9:
            continue
        helper = rng.normal(size=3).astype(np.float32)
        tangent = np.cross(center, helper)
        tangent /= np.linalg.norm(tangent)
        bitangent = np.cross(center, tangent)
        theta = rng.uniform(0.0, 2.0 * np.pi)
        axis = np.cos(theta) * tangent + np.sin(theta) * bitangent
        cross_axis = np.cross(center, axis)
        offset = directions[near] - center
        along = offset @ axis
        across = offset @ cross_axis
        inside = (np.abs(along) < length) & (np.abs(across) < width)
        color = np.array(palette[rng.integers(len(palette))], dtype=np.float32)
        rows = near[0][inside]
        cols = near[1][inside]
        image[rows, cols] = color


def make_yarn(directions):
    rng = np.random.default_rng(1)
    axes = []
    for _ in range(3):
        axis = rng.normal(size=3).astype(np.float32)
        axes.append(axis / np.linalg.norm(axis))
    raw = np.stack([fbm(directions, 1.6, 2, 10 + i * 31) for i in range(3)], axis=-1)
    weights = np.exp(raw * 7.0)
    weights /= weights.sum(axis=-1, keepdims=True)
    thread = np.zeros(directions.shape[:2], dtype=np.float32)
    for i, axis in enumerate(axes):
        wobble = fbm(directions, 5.0, 3, 20 + i * 13)
        strand = 0.5 + 0.5 * np.sin(directions @ axis * 42.0 + wobble * 9.0)
        thread += weights[..., i] * strand
    shade = 0.35 + 0.65 * np.power(np.clip(thread, 0.0, 1.0), 0.8)
    fuzz = fbm(directions, 110.0, 2, 33)
    color = blend((0.62, 0.12, 0.30), (0.98, 0.38, 0.55), shade)
    return color * (0.88 + 0.24 * fuzz)[..., None]


def make_donut(directions):
    rng = np.random.default_rng(2)
    y = directions[..., 1]
    edge = fbm(directions, 2.2, 3, 40)
    icing = smoothstep(-0.02, 0.02, y - (-0.05 + (edge - 0.5) * 0.6))
    dough_noise = fbm(directions, 18.0, 3, 41)
    dough = blend((0.70, 0.42, 0.18), (0.92, 0.70, 0.40), dough_noise)
    icing_noise = fbm(directions, 9.0, 3, 42)
    frosting = blend((0.96, 0.46, 0.66), (1.0, 0.68, 0.80), icing_noise)
    image = dough * (1.0 - icing[..., None]) + frosting * icing[..., None]
    palette = [(1.0, 1.0, 1.0), (1.0, 0.9, 0.25), (0.3, 0.7, 1.0), (0.4, 0.9, 0.5), (0.9, 0.2, 0.3), (0.7, 0.4, 0.95)]
    paint_rods(image, directions, rng, 420, palette, 0.055, 0.017, icing)
    hole = smoothstep(0.90, 0.94, np.abs(y))
    return image * (1.0 - hole[..., None]) + np.array((0.16, 0.09, 0.06), dtype=np.float32) * hole[..., None]


def make_cookie(directions):
    rng = np.random.default_rng(3)
    large = fbm(directions, 4.0, 4, 50)
    bumps = fbm(directions, 22.0, 3, 51)
    image = blend((0.60, 0.38, 0.16), (0.88, 0.66, 0.36), large)
    image = image * (0.82 + 0.34 * bumps)[..., None]
    edge_noise = fbm(directions, 14.0, 2, 52)
    for _ in range(150):
        center = rng.normal(size=3).astype(np.float32)
        center /= np.linalg.norm(center)
        radius = rng.uniform(0.05, 0.11)
        dots = directions @ center
        near = np.nonzero(dots > np.cos(radius * 1.8))
        if len(near[0]) == 0:
            continue
        angle = np.arccos(np.clip(dots[near], -1.0, 1.0))
        inside = angle < radius * (0.6 + 0.8 * edge_noise[near])
        shade = 0.7 + 0.6 * bumps[near][inside]
        image[near[0][inside], near[1][inside]] = np.array((0.20, 0.10, 0.06), dtype=np.float32) * shade[:, None]
    speckle = smoothstep(0.78, 0.9, fbm(directions, 90.0, 1, 53))
    return image + speckle[..., None] * 0.12


def make_tennis_ball(directions):
    fuzz = fbm(directions, 120.0, 2, 60)
    mottling = fbm(directions, 7.0, 3, 61)
    image = blend((0.70, 0.86, 0.10), (0.88, 0.96, 0.22), mottling)
    image = image * (0.85 + 0.3 * fuzz)[..., None]
    latitude = np.arcsin(np.clip(directions[..., 1], -1.0, 1.0))
    longitude = np.arctan2(directions[..., 2], directions[..., 0])
    amplitude = 0.95
    distance = np.abs(latitude - amplitude * np.sin(2.0 * longitude))
    slope = 2.0 * amplitude * np.cos(2.0 * longitude) / np.maximum(np.cos(latitude), 0.2)
    perpendicular = distance / np.sqrt(1.0 + slope * slope)
    seam = 1.0 - smoothstep(0.03, 0.055, perpendicular)
    seam_color = np.array((0.96, 0.96, 0.90), dtype=np.float32) * (0.9 + 0.1 * fuzz)[..., None]
    return image * (1.0 - seam[..., None]) + seam_color * seam[..., None]


def make_marshmallow(directions):
    large = fbm(directions, 2.0, 2, 70)
    dimples = fbm(directions, 13.0, 3, 71)
    image = blend((0.99, 0.94, 0.90), (0.99, 0.80, 0.84), large)
    return image * (0.88 + 0.16 * dimples)[..., None]


def make_chocolate(directions):
    rng = np.random.default_rng(4)
    mottling = fbm(directions, 8.0, 4, 80)
    image = blend((0.24, 0.12, 0.06), (0.40, 0.22, 0.12), mottling)
    palette = [(1.0, 1.0, 1.0), (1.0, 0.85, 0.3), (0.95, 0.4, 0.6), (0.4, 0.8, 1.0), (0.5, 0.9, 0.5)]
    paint_rods(image, directions, rng, 330, palette, 0.05, 0.016, None)
    return image


GENERATORS = {
    "yarn.png": make_yarn,
    "donut.png": make_donut,
    "cookie.png": make_cookie,
    "tennis_ball.png": make_tennis_ball,
    "marshmallow.png": make_marshmallow,
    "chocolate.png": make_chocolate,
}


def main():
    os.makedirs(OUTPUT_DIRECTORY, exist_ok=True)
    directions = sphere_directions()
    for name, generator in GENERATORS.items():
        image = np.clip(generator(directions), 0.0, 1.0)
        Image.fromarray((image * 255.0 + 0.5).astype(np.uint8), "RGB").save(os.path.join(OUTPUT_DIRECTORY, name))
        print("saved", name)


if __name__ == "__main__":
    main()
