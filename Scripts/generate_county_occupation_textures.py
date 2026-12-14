#!/usr/bin/env python3
"""Generate original PBR albedo maps for the County role wardrobe."""

from __future__ import annotations

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageFilter


ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Content/County/Characters/MakeHuman/ImportSources/CountyWardrobe/Textures"
SIZE = 1024
FONT_REG = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
FONT_CONDENSED = "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf"


def font(path: str, px: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(path, px)


def centered(draw: ImageDraw.ImageDraw, y: int, text: str, typeface: ImageFont.FreeTypeFont, fill, stroke=0) -> None:
    box = draw.textbbox((0, 0), text, font=typeface, stroke_width=stroke)
    x = (SIZE - (box[2] - box[0])) // 2
    draw.text((x, y), text, font=typeface, fill=fill, stroke_width=stroke, stroke_fill=(10, 18, 24, 255))


def fabric_image(base: tuple[int, int, int], seed: int, rough: int = 6) -> Image.Image:
    random.seed(seed)
    image = Image.new("RGB", (SIZE, SIZE), base)
    pixels = image.load()
    for y in range(SIZE):
        row_noise = random.randint(-rough, rough)
        for x in range(SIZE):
            fiber = random.choice((-3, -2, -1, 0, 0, 1, 2, 3))
            n = row_noise + fiber
            pixels[x, y] = tuple(max(0, min(255, c + n)) for c in base)
    draw = ImageDraw.Draw(image, "RGB")
    # Fine cross-grain thread marks: enough to read up close, quiet at game distance.
    for y in range(7, SIZE, 16):
        draw.line((0, y, SIZE, y), fill=tuple(max(0, c - 3) for c in base), width=1)
    for x in range(5, SIZE, 18):
        draw.line((x, 0, x, SIZE), fill=tuple(min(255, c + 2) for c in base), width=1)
    return image


def stitch_border(draw: ImageDraw.ImageDraw, box, radius: int, color=(214, 197, 147), width=7) -> None:
    x0, y0, x1, y1 = box
    draw.rounded_rectangle(box, radius=radius, outline=color, width=width)
    inset = width + 10
    draw.rounded_rectangle((x0 + inset, y0 + inset, x1 - inset, y1 - inset), radius=max(2, radius - 6), outline=(238, 224, 183), width=2)


def star_points(cx: float, cy: float, outer: float, inner: float, count: int = 8, rotation: float = -math.pi / 2):
    return [
        (
            cx + (outer if index % 2 == 0 else inner) * math.cos(rotation + index * math.pi / count),
            cy + (outer if index % 2 == 0 else inner) * math.sin(rotation + index * math.pi / count),
        )
        for index in range(count * 2)
    ]


def police_badge() -> Image.Image:
    image = Image.new("RGB", (SIZE, SIZE), (137, 99, 39))
    d = ImageDraw.Draw(image)
    # Brushed brass, a small bright bevel, and an inset navy shield for legibility.
    shield = [(150, 72), (874, 72), (926, 265), (854, 680), (512, 948), (170, 680), (98, 265)]
    d.polygon(shield, fill=(217, 178, 91))
    d.line(shield + [shield[0]], fill=(246, 224, 158), width=20, joint="curve")
    inner = [(184, 118), (840, 118), (880, 285), (816, 642), (512, 874), (208, 642), (144, 285)]
    d.polygon(inner, fill=(22, 43, 63))
    d.line(inner + [inner[0]], fill=(239, 201, 104), width=13, joint="curve")
    centered(d, 170, "ENTERPRISE", font(FONT_CONDENSED, 66), (245, 221, 168))
    centered(d, 252, "COUNTY", font(FONT_BOLD, 74), (250, 246, 226))
    d.ellipse((346, 340, 678, 672), fill=(17, 34, 49), outline=(238, 196, 91), width=16)
    d.polygon(star_points(512, 506, 142, 67), fill=(238, 196, 91), outline=(255, 232, 168))
    d.ellipse((467, 461, 557, 551), fill=(25, 55, 74), outline=(250, 228, 168), width=9)
    centered(d, 690, "POLICE", font(FONT_BOLD, 102), (250, 246, 226), 2)
    centered(d, 814, "SERVICE  •  INTEGRITY", font(FONT_CONDENSED, 37), (237, 204, 131))
    image = image.filter(ImageFilter.GaussianBlur(0.25))
    return image


def police_shoulder_patch() -> Image.Image:
    image = fabric_image((25, 45, 65), 31, 4)
    d = ImageDraw.Draw(image)
    stitch_border(d, (52, 52, 972, 972), 110, (224, 186, 96), 16)
    d.rounded_rectangle((115, 118, 909, 906), radius=86, outline=(126, 151, 165), width=5)
    centered(d, 160, "ENTERPRISE", font(FONT_CONDENSED, 72), (220, 225, 224))
    centered(d, 244, "COUNTY", font(FONT_BOLD, 88), (249, 245, 224))
    d.ellipse((370, 370, 654, 654), fill=(14, 31, 47), outline=(224, 186, 96), width=13)
    d.polygon(star_points(512, 511, 122, 56), fill=(221, 184, 96))
    centered(d, 718, "POLICE", font(FONT_BOLD, 112), (246, 240, 217), 2)
    return image.filter(ImageFilter.GaussianBlur(0.18))


def ems_patch() -> Image.Image:
    image = fabric_image((18, 43, 55), 82, 5)
    d = ImageDraw.Draw(image)
    stitch_border(d, (48, 48, 976, 976), 92, (226, 220, 198), 15)
    d.rounded_rectangle((113, 116, 911, 908), radius=62, outline=(118, 154, 163), width=5)
    # A simple six-bar medical cross, centered and readable at small scale.
    d.rounded_rectangle((438, 284, 586, 714), radius=22, fill=(244, 241, 226), outline=(226, 80, 65), width=20)
    d.rounded_rectangle((297, 425, 727, 573), radius=22, fill=(244, 241, 226), outline=(226, 80, 65), width=20)
    centered(d, 132, "COUNTY", font(FONT_BOLD, 79), (221, 231, 222))
    centered(d, 746, "EMERGENCY MEDICAL", font(FONT_CONDENSED, 48), (221, 231, 222))
    centered(d, 809, "SERVICES", font(FONT_BOLD, 58), (236, 209, 143))
    return image.filter(ImageFilter.GaussianBlur(0.2))


def reflective_tape() -> Image.Image:
    image = Image.new("RGB", (SIZE, 384), (183, 205, 52))
    d = ImageDraw.Draw(image)
    # Silver retroreflective center with chartreuse edge, dark stitch channels, and weave.
    d.rectangle((0, 35, SIZE, 348), fill=(191, 211, 56))
    d.rectangle((0, 106, SIZE, 278), fill=(193, 199, 193))
    d.rectangle((0, 120, SIZE, 264), fill=(229, 232, 220))
    d.line((0, 90, SIZE, 90), fill=(66, 77, 69), width=8)
    d.line((0, 294, SIZE, 294), fill=(66, 77, 69), width=8)
    for x in range(12, SIZE, 24):
        d.line((x, 45, x - 120, 335), fill=(164, 187, 53), width=2)
    d.line((0, 42, SIZE, 42), fill=(229, 238, 123), width=4)
    d.line((0, 342, SIZE, 342), fill=(135, 156, 31), width=4)
    return image.filter(ImageFilter.GaussianBlur(0.12))


def judge_jabot() -> Image.Image:
    image = fabric_image((234, 231, 217), 118, 3)
    d = ImageDraw.Draw(image)
    # Tailored white neck tabs with raised cotton edges and soft pleat shadows.
    for x in (198, 270, 342, 414, 486, 558, 630, 702, 774):
        d.line((x, 40, x, 982), fill=(206, 204, 192), width=8)
        d.line((x + 12, 40, x + 12, 982), fill=(250, 248, 238), width=10)
    d.rectangle((110, 42, 914, 104), fill=(244, 241, 230))
    d.line((110, 43, 914, 43), fill=(255, 254, 246), width=10)
    d.line((112, 101, 912, 101), fill=(196, 194, 184), width=6)
    return image.filter(ImageFilter.GaussianBlur(0.18))


def judge_robe() -> Image.Image:
    image = fabric_image((30, 32, 37), 143, 3)
    d = ImageDraw.Draw(image)
    # Quiet satin panels and double-stitched hem are visible only in lit close-ups.
    for x in (90, 96, 928, 934):
        d.line((x, 0, x, SIZE), fill=(42, 44, 48), width=3)
    for y in (916, 925):
        d.line((0, y, SIZE, y), fill=(51, 52, 54), width=3)
    return image


def streetwear_patch() -> Image.Image:
    image = fabric_image((57, 52, 51), 204, 5)
    d = ImageDraw.Draw(image)
    stitch_border(d, (52, 52, 972, 972), 132, (160, 117, 88), 14)
    d.rounded_rectangle((130, 130, 894, 894), radius=100, outline=(100, 79, 72), width=8)
    # Original abstract river-road mark; no real-world gang or brand marks.
    d.arc((244, 220, 780, 750), 205, 335, fill=(189, 117, 77), width=56)
    d.arc((266, 285, 755, 812), 20, 155, fill=(195, 168, 129), width=28)
    centered(d, 782, "EC  /  COUNTY", font(FONT_CONDENSED, 50), (206, 192, 173))
    return image.filter(ImageFilter.GaussianBlur(0.15))


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    assets = {
        "T_CountyPoliceBadge.png": police_badge(),
        "T_CountyPoliceShoulder.png": police_shoulder_patch(),
        "T_CountyEMS.png": ems_patch(),
        "T_CountyReflectiveTape.png": reflective_tape(),
        "T_CountyJudgeJabot.png": judge_jabot(),
        "T_CountyJudgeRobe.png": judge_robe(),
        "T_CountyStreetwearPatch.png": streetwear_patch(),
    }
    for name, image in assets.items():
        path = OUT / name
        image.save(path, format="PNG", optimize=True)
        print(f"{path.relative_to(ROOT)} {path.stat().st_size} bytes")


if __name__ == "__main__":
    main()
