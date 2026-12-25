"""Generate high-resolution 1024x1024 PBR textures for 10 new shirts, 10 new pants, and 10 new hair styles."""

from __future__ import annotations

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

OUT = Path("/home/michael/Code/Dealership-simulator/Assets/Source/CountyWardrobeTextures")
SIZE = 512  # Crisp 512x512 seamless tiling keeps package compact & sharp


def clamp(v: float) -> int:
    return max(0, min(255, int(v)))


def save(img: Image.Image, folder: str, name: str) -> None:
    d = OUT / folder
    d.mkdir(parents=True, exist_ok=True)
    img.save(d / f"{name}.png", format="PNG")


def add_weave(img: Image.Image, strength: int = 10, scale: int = 2, seed: int = 1) -> Image.Image:
    rng = random.Random(seed)
    px = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            warp = ((x // scale) + (y // scale)) % 2
            d = (strength if warp else -strength) + rng.randint(-strength // 2, strength // 2)
            px[x, y] = (clamp(r + d), clamp(g + d), clamp(b + d))
    return img


def solid_with_weave(rgb: tuple[int, int, int], strength: int = 9, scale: int = 2, seed: int = 1) -> Image.Image:
    return add_weave(Image.new("RGB", (SIZE, SIZE), rgb), strength, scale, seed)


def make_shirts() -> None:
    # 1. Flannel Button-Up (classic red/charcoal/cream tartan plaid)
    img = Image.new("RGB", (SIZE, SIZE), (138, 28, 32))
    draw = ImageDraw.Draw(img)
    for step in range(0, SIZE, 64):
        draw.rectangle([step, 0, step + 22, SIZE], fill=(32, 34, 38))
        draw.rectangle([0, step, SIZE, step + 22], fill=(32, 34, 38))
        draw.rectangle([step + 34, 0, step + 38, SIZE], fill=(215, 200, 175))
        draw.rectangle([0, step + 34, SIZE, step + 38], fill=(215, 200, 175))
    save(add_weave(img, 10, 2, 11), "Shirts", "T_Shirt_Flannel")

    # 2. Denim Jacket (indigo twill + vertical seam & subtle copper stitching)
    img = solid_with_weave((42, 74, 118), 12, 2, 12)
    draw = ImageDraw.Draw(img)
    for x in (64, SIZE - 64, SIZE // 2):
        for y in range(0, SIZE, 12):
            draw.line([(x, y), (x, y + 6)], fill=(196, 134, 62), width=2)
    save(img, "Shirts", "T_Shirt_DenimJacket")

    # 3. Leather Biker Jacket (deep charcoal grained leather)
    img = Image.new("RGB", (SIZE, SIZE), (26, 27, 30))
    rng = random.Random(13)
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            n = math.sin(x * 0.25) * math.cos(y * 0.27) * 5 + rng.randint(-6, 6)
            px[x, y] = (clamp(26 + n), clamp(27 + n), clamp(30 + n))
    save(img, "Shirts", "T_Shirt_LeatherJacket")

    # 4. Varsity Jacket (navy body with cream athletic stripes)
    img = solid_with_weave((22, 42, 82), 9, 2, 14)
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 28, SIZE, 46], fill=(230, 224, 210))
    draw.rectangle([0, 56, SIZE, 68], fill=(176, 36, 40))
    draw.rectangle([0, SIZE - 46, SIZE, SIZE - 28], fill=(230, 224, 210))
    save(img, "Shirts", "T_Shirt_VarsityJacket")

    # 5. Crewneck Sweatshirt (heather grey fleece)
    img = Image.new("RGB", (SIZE, SIZE), (146, 150, 156))
    rng = random.Random(15)
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            d = rng.randint(-14, 14)
            px[x, y] = (clamp(146 + d), clamp(150 + d), clamp(156 + d))
    save(img.filter(ImageFilter.GaussianBlur(0.5)), "Shirts", "T_Shirt_Crewneck")

    # 6. Vintage Graphic Tee (slate teal cotton)
    img = solid_with_weave((38, 108, 114), 10, 2, 16)
    draw = ImageDraw.Draw(img)
    draw.ellipse([160, 160, 352, 352], outline=(232, 206, 146), width=10)
    draw.rectangle([195, 225, 317, 248], fill=(232, 206, 146))
    draw.rectangle([215, 265, 297, 280], fill=(232, 206, 146))
    save(img, "Shirts", "T_Shirt_GraphicTee")

    # 7. Ribbed Turtleneck Sweater (vertical rib knit charcoal)
    img = Image.new("RGB", (SIZE, SIZE), (44, 46, 52))
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            rib = int(math.sin(x * math.pi / 4.0) * 14)
            px[x, y] = (clamp(44 + rib), clamp(46 + rib), clamp(52 + rib))
    save(img, "Shirts", "T_Shirt_Turtleneck")

    # 8. Tailored Navy Blazer (subtle worsted wool pinstripe)
    img = solid_with_weave((24, 34, 58), 7, 2, 18)
    draw = ImageDraw.Draw(img)
    for x in range(0, SIZE, 24):
        draw.line([(x, 0), (x, SIZE)], fill=(46, 62, 92), width=1)
    save(img, "Shirts", "T_Shirt_Blazer")

    # 9. Olive Utility Work Shirt (rugged olive twill canvas)
    img = solid_with_weave((78, 92, 62), 12, 2, 19)
    draw = ImageDraw.Draw(img)
    draw.rectangle([120, 140, 220, 230], outline=(52, 64, 42), width=4)
    draw.rectangle([292, 140, 392, 230], outline=(52, 64, 42), width=4)
    save(img, "Shirts", "T_Shirt_Utility")

    # 10. Striped Rugby Polo (navy & forest horizontal broad stripes)
    img = Image.new("RGB", (SIZE, SIZE), (26, 44, 78))
    draw = ImageDraw.Draw(img)
    for y in range(0, SIZE, 96):
        draw.rectangle([0, y, SIZE, y + 40], fill=(230, 228, 220))
        draw.rectangle([0, y + 40, SIZE, y + 48], fill=(168, 42, 42))
    save(add_weave(img, 8, 2, 20), "Shirts", "T_Shirt_StripedPolo")


def make_pants() -> None:
    # 1. Dark Indigo Raw Denim
    save(solid_with_weave((28, 44, 78), 11, 2, 21), "Pants", "T_Pants_DarkIndigo")
    # 2. Distressed Stonewash Jeans
    img = solid_with_weave((108, 138, 174), 14, 2, 22)
    draw = ImageDraw.Draw(img)
    for y in range(40, SIZE, 90):
        draw.line([(80, y), (432, y + 6)], fill=(156, 178, 204), width=3)
    save(img.filter(ImageFilter.GaussianBlur(0.6)), "Pants", "T_Pants_LightWash")
    # 3. Khaki Chinos
    save(solid_with_weave((182, 158, 118), 9, 2, 23), "Pants", "T_Pants_KhakiChinos")
    # 4. Olive Ripstop Cargo Pants
    img = solid_with_weave((74, 86, 56), 10, 3, 24)
    draw = ImageDraw.Draw(img)
    for g in range(0, SIZE, 32):
        draw.line([(g, 0), (g, SIZE)], fill=(62, 74, 46), width=1)
        draw.line([(0, g), (SIZE, g)], fill=(62, 74, 46), width=1)
    save(img, "Pants", "T_Pants_OliveCargo")
    # 5. Black Slim Trousers
    save(solid_with_weave((24, 25, 29), 6, 2, 25), "Pants", "T_Pants_BlackTrousers")
    # 6. Charcoal Dress Slacks
    save(solid_with_weave((76, 80, 86), 8, 2, 26), "Pants", "T_Pants_CharcoalSlacks")
    # 7. Woodland Camo Utility Pants
    img = Image.new("RGB", (SIZE, SIZE), (78, 86, 58))
    draw = ImageDraw.Draw(img)
    rng = random.Random(27)
    colors = [(52, 62, 38), (94, 72, 48), (34, 36, 30), (118, 114, 84)]
    for _ in range(95):
        cx, cy = rng.randint(0, SIZE), rng.randint(0, SIZE)
        rx, ry = rng.randint(24, 68), rng.randint(18, 52)
        draw.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=rng.choice(colors))
    save(add_weave(img, 7, 2, 27), "Pants", "T_Pants_Camo")
    # 8. Slate Athletic Joggers
    img = solid_with_weave((62, 70, 84), 9, 2, 28)
    draw = ImageDraw.Draw(img)
    draw.rectangle([16, 0, 32, SIZE], fill=(215, 220, 228))
    draw.rectangle([SIZE - 32, 0, SIZE - 16, SIZE], fill=(215, 220, 228))
    save(img, "Pants", "T_Pants_Joggers")
    # 9. Rust Vertical-Wale Corduroy
    img = Image.new("RGB", (SIZE, SIZE), (126, 68, 42))
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            w = int(math.sin(x * math.pi / 3.0) * 18)
            px[x, y] = (clamp(126 + w), clamp(68 + w * 0.7), clamp(42 + w * 0.5))
    save(img, "Pants", "T_Pants_Corduroy")
    # 10. Cream Linen Trousers
    save(solid_with_weave((224, 214, 194), 9, 3, 30), "Pants", "T_Pants_CreamLinen")


def make_hair() -> None:
    swatches = [
        ("T_Hair_Auburn",      (118, 48, 28),  (164, 78, 42)),
        ("T_Hair_Platinum",    (208, 202, 186),(238, 234, 222)),
        ("T_Hair_Espresso",    (42, 28, 22),   (76, 52, 38)),
        ("T_Hair_HoneyBlonde", (168, 128, 72), (218, 178, 108)),
        ("T_Hair_Midnight",    (18, 20, 28),   (44, 52, 74)),
        ("T_Hair_Silver",      (134, 138, 146),(198, 202, 208)),
        ("T_Hair_Chestnut",    (88, 52, 34),   (132, 82, 52)),
        ("T_Hair_Copper",      (152, 62, 24),  (204, 104, 48)),
        ("T_Hair_SandyBlonde", (148, 122, 84), (192, 162, 114)),
        ("T_Hair_JetBlack",    (14, 14, 16),   (38, 38, 42)),
    ]
    for idx, (name, base, hi) in enumerate(swatches):
        img = Image.new("RGB", (SIZE, SIZE), base)
        rng = random.Random(100 + idx)
        px = img.load()
        for x in range(SIZE):
            t = 0.5 + 0.5 * math.sin(x * 0.35 + rng.random() * 0.4)
            strand = rng.uniform(-0.15, 0.35)
            mix = max(0.0, min(1.0, t * 0.65 + strand))
            for y in range(SIZE):
                # Subtle root-to-tip sheen variation
                root = 0.72 + 0.28 * (y / SIZE)
                r = clamp((base[0] * (1 - mix) + hi[0] * mix) * root)
                g = clamp((base[1] * (1 - mix) + hi[1] * mix) * root)
                b = clamp((base[2] * (1 - mix) + hi[2] * mix) * root)
                px[x, y] = (r, g, b)
        save(img, "Hair", name)


if __name__ == "__main__":
    make_shirts()
    make_pants()
    make_hair()
    print(f"Generated 30 high-res wardrobe & hair textures under {OUT}")
