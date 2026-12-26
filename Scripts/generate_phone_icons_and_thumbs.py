#!/usr/bin/env python3
"""Generate crisp glossy modern-iOS-style 128x128 smartphone app icons and
256x160 shop/product/vehicle/property thumbnail cards for Dealership Simulator.

Outputs:
  Assets/Source/CountyPhoneIcons/T_Icon_<App>.png          (128x128 RGBA)
  Assets/Source/CountyShopThumbnails/T_Thumb_<Key>.png     (256x160 RGBA)
"""

from __future__ import annotations

import math
from pathlib import Path
from typing import Tuple

from PIL import Image, ImageDraw, ImageFilter, ImageFont

REPO_ROOT = Path(__file__).resolve().parent.parent
ICONS_DIR = REPO_ROOT / "Assets" / "Source" / "CountyPhoneIcons"
THUMBS_DIR = REPO_ROOT / "Assets" / "Source" / "CountyShopThumbnails"

RGB = Tuple[int, int, int]


def lerp(a: float, b: float, t: float) -> float:
    return a + (b - a) * t


def lerp_rgb(c1: RGB, c2: RGB, t: float) -> RGB:
    t = max(0.0, min(1.0, t))
    return (int(lerp(c1[0], c2[0], t)), int(lerp(c1[1], c2[1], t)), int(lerp(c1[2], c2[2], t)))


def darken(c: RGB, factor: float = 0.65) -> RGB:
    return (max(0, int(c[0] * factor)), max(0, int(c[1] * factor)), max(0, int(c[2] * factor)))


def lighten(c: RGB, amount: float = 0.32) -> RGB:
    return lerp_rgb(c, (255, 255, 255), amount)


def load_font(size: int, bold: bool = True) -> ImageFont.ImageFont:
    candidates = [
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    ]
    for path in candidates:
        if Path(path).exists():
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def make_gradient(w: int, h: int, top_left: RGB, bottom_right: RGB, diagonal: bool = True) -> Image.Image:
    base = Image.new("RGBA", (w, h))
    px = base.load()
    denom = float(max(1, (w - 1) + (h - 1))) if diagonal else float(max(1, h - 1))
    for y in range(h):
        for x in range(w):
            t = (x + y) / denom if diagonal else y / denom
            r, g, b = lerp_rgb(top_left, bottom_right, t)
            px[x, y] = (r, g, b, 255)
    return base


def rounded_mask(w: int, h: int, radius: int) -> Image.Image:
    m = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(m)
    d.rounded_rectangle((0, 0, w - 1, h - 1), radius=radius, fill=255)
    return m


def add_radial_glow(img: Image.Image, cx: float, cy: float, radius: float, color: RGB, alpha: int) -> None:
    w, h = img.size
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(glow)
    steps = 16
    for i in range(steps, 0, -1):
        frac = i / steps
        r = radius * frac
        a = int(alpha * (1.0 - frac * 0.85) * 0.28)
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(*color, max(0, min(255, a))))
    img.alpha_composite(glow)


def add_soft_shadow(canvas: Image.Image, shape_fn, offset=(0, 14), blur=16, alpha=110) -> None:
    sh = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(sh)
    shape_fn(d, offset, (0, 0, 0, alpha))
    sh = sh.filter(ImageFilter.GaussianBlur(blur))
    canvas.alpha_composite(sh)


# =============================================================================
# 128x128 Glossy iOS-style App Icons (rendered at 512x512, downsampled 4x)
# =============================================================================

ICON_RES = 512
ICON_OUT = 128


def make_icon_base(c_top: RGB, c_bot: RGB, glow_color: RGB) -> Image.Image:
    out = Image.new("RGBA", (ICON_RES, ICON_RES), (0, 0, 0, 0))
    pad = 22
    size = ICON_RES - pad * 2
    radius = 108

    sh = Image.new("RGBA", (ICON_RES, ICON_RES), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.rounded_rectangle((pad, pad + 12, pad + size, pad + size + 12), radius=radius, fill=(0, 0, 0, 120))
    sh = sh.filter(ImageFilter.GaussianBlur(14))
    out.alpha_composite(sh)

    grad = make_gradient(size, size, c_top, c_bot, diagonal=True)
    add_radial_glow(grad, size * 0.30, size * 0.22, size * 0.62, glow_color, 175)
    add_radial_glow(grad, size * 0.78, size * 0.85, size * 0.45, darken(c_bot, 0.4), 120)

    sheen = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    shd = ImageDraw.Draw(sheen)
    shd.ellipse((-size * 0.2, -size * 0.48, size * 1.2, size * 0.46), fill=(255, 255, 255, 42))
    grad.alpha_composite(sheen)

    bd = ImageDraw.Draw(grad)
    bd.rounded_rectangle((2, 2, size - 3, size - 3), radius=radius - 2, outline=(255, 255, 255, 72), width=6)
    bd.rounded_rectangle((8, 8, size - 9, size - 9), radius=radius - 8, outline=(0, 0, 0, 36), width=3)

    mask = rounded_mask(size, size, radius)
    out.paste(grad, (pad, pad), mask)
    return out


def save_icon(name: str, img: Image.Image) -> None:
    final = img.resize((ICON_OUT, ICON_OUT), Image.Resampling.LANCZOS)
    final.save(ICONS_DIR / f"T_Icon_{name}.png", "PNG")


def build_icons() -> int:
    W = (255, 255, 255, 248)
    WD = (232, 240, 248, 225)
    count = 0

    # 1. BuildMart (Amber/Orange — Hardhat & brick wall)
    img = make_icon_base((255, 168, 52), (212, 76, 18), (255, 232, 168))
    add_soft_shadow(img, lambda d, o, col: d.pieslice((128 + o[0], 148 + o[1], 384 + o[0], 392 + o[1]), 180, 360, fill=col))
    d = ImageDraw.Draw(img)
    d.pieslice((130, 142, 382, 388), 180, 360, fill=W)
    d.rounded_rectangle((236, 128, 276, 260), radius=14, fill=(255, 245, 220, 255))
    d.rounded_rectangle((112, 250, 400, 290), radius=18, fill=(255, 235, 198, 255))
    for x in (130, 218, 306):
        d.rounded_rectangle((x, 316, x + 76, 360), radius=10, fill=(255, 255, 255, 220))
    for x in (172, 260):
        d.rounded_rectangle((x, 368, x + 76, 402), radius=9, fill=(255, 242, 214, 185))
    save_icon("BuildMart", img); count += 1

    # 2. Realty (Emerald/Teal — Modern house)
    img = make_icon_base((46, 212, 152), (10, 118, 96), (170, 255, 220))
    add_soft_shadow(img, lambda d, o, col: d.polygon([(256 + o[0], 116 + o[1]), (400 + o[0], 246 + o[1]), (112 + o[0], 246 + o[1])], fill=col))
    d = ImageDraw.Draw(img)
    d.polygon([(256, 114), (402, 248), (110, 248)], fill=W)
    d.rounded_rectangle((318, 134, 356, 214), radius=8, fill=WD)
    d.rounded_rectangle((150, 236, 362, 392), radius=20, fill=W)
    d.rounded_rectangle((226, 296, 286, 392), radius=14, fill=(18, 132, 104, 245))
    d.rounded_rectangle((172, 272, 212, 312), radius=8, fill=(56, 198, 146, 235))
    d.rounded_rectangle((300, 272, 340, 312), radius=8, fill=(56, 198, 146, 235))
    save_icon("Realty", img); count += 1

    # 3. AutoMarket (Cobalt/Cyan — Sports car)
    img = make_icon_base((58, 168, 255), (18, 68, 178), (176, 228, 255))
    add_soft_shadow(img, lambda d, o, col: d.rounded_rectangle((96 + o[0], 248 + o[1], 416 + o[0], 338 + o[1]), radius=36, fill=col))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((96, 166, 200, 182), radius=8, fill=(255, 255, 255, 110))
    d.rounded_rectangle((124, 194, 238, 208), radius=7, fill=(255, 255, 255, 80))
    d.polygon([(156, 248), (212, 186), (332, 186), (382, 248)], fill=W)
    d.polygon([(180, 244), (222, 202), (274, 202), (274, 244)], fill=(28, 92, 194, 225))
    d.polygon([(284, 244), (284, 202), (324, 202), (358, 244)], fill=(28, 92, 194, 225))
    d.rounded_rectangle((96, 242, 416, 330), radius=34, fill=W)
    d.rounded_rectangle((370, 260, 410, 286), radius=10, fill=(255, 238, 128, 255))
    for wx in (168, 344):
        d.ellipse((wx - 48, 290, wx + 48, 386), fill=(18, 36, 78, 255))
        d.ellipse((wx - 34, 304, wx + 34, 372), fill=W)
        d.ellipse((wx - 15, 323, wx + 15, 353), fill=(36, 122, 228, 255))
    save_icon("AutoMarket", img); count += 1

    # 4. Marketplace (Magenta/Berry — Shopping bag + tag)
    img = make_icon_base((238, 96, 192), (132, 32, 146), (255, 196, 240))
    add_soft_shadow(img, lambda d, o, col: d.rounded_rectangle((128 + o[0], 196 + o[1], 384 + o[0], 396 + o[1]), radius=32, fill=col))
    d = ImageDraw.Draw(img)
    d.arc((186, 110, 326, 270), 180, 360, fill=W, width=26)
    d.rounded_rectangle((128, 194, 384, 394), radius=34, fill=W)
    d.polygon([(256, 236), (308, 288), (256, 348), (204, 288)], fill=(196, 56, 152, 245))
    d.ellipse((244, 268, 268, 292), fill=W)
    save_icon("Marketplace", img); count += 1

    # 5. Businesses (Teal/Sky — Briefcase + chart bars)
    img = make_icon_base((34, 196, 214), (14, 88, 134), (168, 248, 255))
    add_soft_shadow(img, lambda d, o, col: d.rounded_rectangle((112 + o[0], 194 + o[1], 400 + o[0], 386 + o[1]), radius=30, fill=col))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((200, 128, 312, 210), radius=24, outline=W, width=24)
    d.rounded_rectangle((112, 190, 400, 386), radius=32, fill=W)
    d.rounded_rectangle((164, 304, 206, 352), radius=8, fill=(22, 132, 174, 255))
    d.rounded_rectangle((235, 268, 277, 352), radius=8, fill=(26, 162, 198, 255))
    d.rounded_rectangle((306, 224, 348, 352), radius=8, fill=(28, 196, 166, 255))
    save_icon("Businesses", img); count += 1

    # 6. Staff (Royal Violet — Trio silhouette)
    img = make_icon_base((164, 114, 255), (84, 44, 188), (222, 202, 255))
    add_soft_shadow(img, lambda d, o, col: d.ellipse((194 + o[0], 132 + o[1], 318 + o[0], 256 + o[1]), fill=col))
    d = ImageDraw.Draw(img)
    for cx in (154, 358):
        d.ellipse((cx - 42, 184, cx + 42, 268), fill=(255, 255, 255, 190))
        d.pieslice((cx - 66, 278, cx + 66, 406), 180, 360, fill=(255, 255, 255, 190))
    d.ellipse((196, 126, 316, 246), fill=W)
    d.pieslice((154, 256, 358, 422), 180, 360, fill=W)
    d.polygon([(256, 268), (274, 304), (256, 342), (238, 304)], fill=(122, 68, 228, 255))
    save_icon("Staff", img); count += 1

    # 7. Blueprints (Blueprint Navy — Grid + drafting compass)
    img = make_icon_base((62, 134, 255), (20, 52, 136), (168, 212, 255))
    d = ImageDraw.Draw(img)
    for p in range(72, 460, 48):
        d.line((p, 48, p, 464), fill=(255, 255, 255, 34), width=3)
        d.line((48, p, 464, p), fill=(255, 255, 255, 34), width=3)
    d.rounded_rectangle((118, 124, 394, 390), radius=24, outline=(255, 255, 255, 185), width=12)
    d.line((256, 124, 256, 286), fill=(255, 255, 255, 150), width=10)
    d.line((118, 266, 394, 266), fill=(255, 255, 255, 150), width=10)
    d.line((256, 146, 188, 364), fill=W, width=22)
    d.line((256, 146, 324, 364), fill=W, width=22)
    d.arc((184, 218, 328, 356), 20, 160, fill=(255, 232, 118, 255), width=14)
    d.ellipse((228, 122, 284, 178), fill=(255, 232, 118, 255))
    save_icon("Blueprints", img); count += 1

    # 8. Orders (Gold/Bronze — Clipboard receipt + checkmark)
    img = make_icon_base((250, 198, 72), (168, 96, 18), (255, 240, 186))
    add_soft_shadow(img, lambda d, o, col: d.rounded_rectangle((140 + o[0], 124 + o[1], 372 + o[0], 396 + o[1]), radius=28, fill=col))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((142, 126, 370, 392), radius=28, fill=W)
    d.rounded_rectangle((196, 102, 316, 150), radius=16, fill=(196, 122, 24, 255))
    d.rounded_rectangle((180, 196, 332, 218), radius=9, fill=(214, 158, 66, 225))
    d.rounded_rectangle((180, 242, 304, 264), radius=9, fill=(214, 158, 66, 195))
    d.ellipse((268, 284, 360, 376), fill=(32, 178, 104, 255))
    d.line((290, 330, 308, 348, 340, 310), fill=W, width=14, joint="curve")
    save_icon("Orders", img); count += 1

    # 9. Quests (Crimson/Rose — Star badge)
    img = make_icon_base((248, 94, 104), (154, 26, 48), (255, 188, 192))
    add_soft_shadow(img, lambda d, o, col: d.ellipse((128 + o[0], 128 + o[1], 384 + o[0], 384 + o[1]), fill=col))
    d = ImageDraw.Draw(img)
    d.ellipse((128, 128, 384, 384), outline=W, width=22)
    pts = []
    for i in range(10):
        ang = -math.pi / 2 + i * math.pi / 5
        r = 108 if i % 2 == 0 else 44
        pts.append((256 + math.cos(ang) * r, 256 + math.sin(ang) * r))
    d.polygon(pts, fill=W)
    save_icon("Quests", img); count += 1

    # 10. Skills (Electric Indigo & Mint — Connected skill tree)
    img = make_icon_base((118, 96, 255), (22, 168, 168), (186, 255, 246))
    d = ImageDraw.Draw(img)
    edges = [
        ((256, 364), (176, 272)), ((256, 364), (336, 272)),
        ((176, 272), (144, 174)), ((176, 272), (256, 174)),
        ((336, 272), (256, 174)), ((336, 272), (368, 174)),
    ]
    for a, b in edges:
        d.line((a[0], a[1], b[0], b[1]), fill=(255, 255, 255, 210), width=18)
    nodes = [
        (256, 364, 38, (255, 232, 126, 255)),
        (176, 272, 30, W),
        (336, 272, 30, W),
        (144, 174, 28, (150, 255, 224, 255)),
        (256, 146, 36, (255, 240, 146, 255)),
        (368, 174, 28, (150, 255, 224, 255)),
    ]
    for cx, cy, r, col in nodes:
        d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=col, outline=(20, 44, 96, 100), width=5)
    save_icon("Skills", img); count += 1

    # 11. LAN (Slate/Cyan — Wi-Fi arcs)
    img = make_icon_base((62, 124, 176), (24, 48, 84), (146, 224, 255))
    d = ImageDraw.Draw(img)
    for r, a in ((164, 170), (112, 215), (62, 245)):
        d.arc((256 - r, 294 - r, 256 + r, 294 + r), 220, 320, fill=(255, 255, 255, a), width=24)
    d.ellipse((220, 314, 292, 386), fill=W)
    d.ellipse((238, 332, 274, 368), fill=(52, 198, 222, 255))
    save_icon("LAN", img); count += 1

    return count


# =============================================================================
# 256x160 Product / Vehicle / Material / Machine / Property Thumbnails
# =============================================================================

TW = 512
TH = 320
TW_OUT = 256
TH_OUT = 160


def make_thumb_card(c_top: RGB, c_bot: RGB, badge_text: str, accent: RGB, floor_tint: RGB | None = None) -> Image.Image:
    grad = make_gradient(TW, TH, c_top, c_bot, diagonal=True)
    add_radial_glow(grad, TW * 0.50, TH * 0.44, TW * 0.46, lighten(accent, 0.35), 145)

    d = ImageDraw.Draw(grad)
    f_col = floor_tint if floor_tint else darken(c_bot, 0.62)
    d.rectangle((0, int(TH * 0.72), TW, TH), fill=(*f_col, 130))
    d.line((0, int(TH * 0.72), TW, int(TH * 0.72)), fill=(255, 255, 255, 38), width=2)

    font = load_font(20, bold=True)
    tw_b = d.textlength(badge_text, font=font)
    d.rounded_rectangle((18, 16, 18 + tw_b + 26, 52), radius=14, fill=(0, 0, 0, 128), outline=(*accent, 190), width=2)
    d.text((31, 22), badge_text, font=font, fill=(246, 250, 255, 255))
    d.rounded_rectangle((3, 3, TW - 4, TH - 4), radius=24, outline=(255, 255, 255, 62), width=4)

    mask = rounded_mask(TW, TH, 24)
    out = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    out.paste(grad, (0, 0), mask)
    return out


def save_thumb(key: str, img: Image.Image) -> None:
    final = img.resize((TW_OUT, TH_OUT), Image.Resampling.LANCZOS)
    final.save(THUMBS_DIR / f"T_Thumb_{key}.png", "PNG")


def draw_wheel(d: ImageDraw.ImageDraw, cx: int, cy: int, r: int) -> None:
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(22, 26, 32, 255))
    d.ellipse((cx - int(r * 0.64), cy - int(r * 0.64), cx + int(r * 0.64), cy + int(r * 0.64)), fill=(198, 210, 222, 255))
    d.ellipse((cx - int(r * 0.30), cy - int(r * 0.30), cx + int(r * 0.30), cy + int(r * 0.30)), fill=(62, 72, 86, 255))


def draw_vehicle(key: str, style: str, paint: RGB, badge: str, hp_tag: str = "") -> None:
    bg_a = lerp_rgb((20, 30, 46), paint, 0.22)
    bg_b = lerp_rgb((10, 15, 26), darken(paint, 0.38), 0.35)
    img = make_thumb_card(bg_a, bg_b, badge, lighten(paint, 0.25))
    d = ImageDraw.Draw(img)
    d.ellipse((78, 232, 434, 264), fill=(0, 0, 0, 125))
    dark_p = darken(paint, 0.68)
    hi_p = lighten(paint, 0.42)
    glass = (166, 212, 240, 220)

    if style == "sport":
        d.polygon([(130, 180), (206, 122), (336, 122), (402, 174)], fill=paint)
        d.polygon([(164, 176), (218, 134), (272, 134), (272, 176)], fill=glass)
        d.polygon([(282, 176), (282, 134), (326, 134), (372, 176)], fill=glass)
        d.rounded_rectangle((74, 170, 444, 228), radius=24, fill=paint, outline=dark_p, width=3)
        d.line((96, 182, 420, 182), fill=(*hi_p, 190), width=5)
        d.polygon([(74, 166), (112, 166), (104, 148), (68, 148)], fill=dark_p)
        d.rounded_rectangle((416, 182, 442, 200), radius=6, fill=(255, 242, 156, 255))
        d.rounded_rectangle((74, 184, 96, 198), radius=5, fill=(244, 64, 64, 255))
        draw_wheel(d, 152, 226, 36); draw_wheel(d, 366, 226, 36)
    elif style == "sedan":
        d.polygon([(132, 178), (192, 118), (338, 118), (398, 178)], fill=paint)
        d.polygon([(162, 174), (204, 130), (268, 130), (268, 174)], fill=glass)
        d.polygon([(278, 174), (278, 130), (328, 130), (368, 174)], fill=glass)
        d.rounded_rectangle((84, 170, 434, 228), radius=20, fill=paint, outline=dark_p, width=3)
        d.line((102, 182, 412, 182), fill=(*hi_p, 175), width=4)
        d.rounded_rectangle((406, 182, 432, 200), radius=6, fill=(255, 242, 156, 255))
        draw_wheel(d, 154, 226, 34); draw_wheel(d, 360, 226, 34)
    elif style == "hatch":
        d.polygon([(112, 178), (138, 116), (328, 116), (396, 178)], fill=paint)
        d.polygon([(140, 172), (160, 130), (256, 130), (256, 172)], fill=glass)
        d.polygon([(268, 172), (268, 130), (318, 130), (364, 172)], fill=glass)
        d.rounded_rectangle((96, 170, 424, 228), radius=22, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((396, 182, 422, 200), radius=6, fill=(255, 242, 156, 255))
        draw_wheel(d, 160, 226, 34); draw_wheel(d, 356, 226, 34)
    elif style == "suv":
        d.rounded_rectangle((94, 108, 356, 224), radius=22, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((318, 154, 432, 224), radius=18, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((118, 124, 202, 168), radius=8, fill=glass)
        d.rounded_rectangle((214, 124, 286, 168), radius=8, fill=glass)
        d.polygon([(298, 168), (298, 124), (344, 124), (376, 168)], fill=glass)
        d.rounded_rectangle((406, 172, 430, 192), radius=5, fill=(255, 242, 156, 255))
        draw_wheel(d, 156, 224, 38); draw_wheel(d, 366, 224, 38)
    elif style == "buggy":
        d.line((150, 180, 190, 106, 314, 106, 360, 170), fill=(224, 232, 242, 255), width=10, joint="curve")
        d.line((252, 106, 252, 180), fill=(224, 232, 242, 255), width=8)
        d.rounded_rectangle((100, 168, 412, 214), radius=18, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((132, 146, 214, 176), radius=10, fill=dark_p)
        draw_wheel(d, 152, 220, 44); draw_wheel(d, 362, 220, 44)
    elif style == "pickup":
        d.rounded_rectangle((84, 160, 276, 222), radius=10, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((226, 106, 358, 222), radius=14, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((334, 156, 436, 222), radius=16, fill=paint, outline=dark_p, width=3)
        d.polygon([(246, 160), (246, 120), (344, 120), (368, 160)], fill=glass)
        d.rounded_rectangle((410, 172, 434, 192), radius=5, fill=(255, 242, 156, 255))
        draw_wheel(d, 150, 222, 38); draw_wheel(d, 372, 222, 38)
    elif style == "van":
        d.rounded_rectangle((90, 96, 360, 226), radius=20, fill=paint, outline=dark_p, width=3)
        d.polygon([(332, 98), (390, 134), (428, 178), (428, 226), (332, 226)], fill=paint, outline=dark_p, width=3)
        d.polygon([(334, 168), (334, 114), (376, 138), (402, 168)], fill=glass)
        d.line((122, 166, 312, 166), fill=(*hi_p, 160), width=6)
        d.rounded_rectangle((404, 184, 426, 202), radius=5, fill=(255, 242, 156, 255))
        draw_wheel(d, 158, 226, 36); draw_wheel(d, 368, 226, 36)
    elif style == "boxtruck":
        d.rounded_rectangle((74, 86, 316, 214), radius=12, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((326, 124, 432, 220), radius=16, fill=lighten(paint, 0.08), outline=dark_p, width=3)
        d.rounded_rectangle((344, 138, 412, 174), radius=6, fill=glass)
        d.line((102, 148, 286, 148), fill=(*dark_p, 120), width=4)
        draw_wheel(d, 144, 226, 36); draw_wheel(d, 378, 226, 36)
    elif style == "flatbed":
        d.rectangle((74, 186, 326, 210), fill=dark_p)
        d.rounded_rectangle((96, 150, 220, 188), radius=6, fill=(186, 140, 82, 255))
        d.rounded_rectangle((326, 122, 432, 220), radius=16, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((344, 138, 412, 174), radius=6, fill=glass)
        draw_wheel(d, 136, 226, 36); draw_wheel(d, 212, 226, 36); draw_wheel(d, 378, 226, 36)
    elif style == "semi":
        d.rounded_rectangle((62, 88, 304, 212), radius=10, fill=(214, 222, 232, 255), outline=(112, 126, 144, 255), width=3)
        d.rounded_rectangle((312, 108, 444, 220), radius=16, fill=paint, outline=dark_p, width=3)
        d.rounded_rectangle((354, 124, 424, 166), radius=6, fill=glass)
        d.rectangle((322, 82, 336, 132), fill=(196, 206, 218, 255))
        draw_wheel(d, 118, 228, 34); draw_wheel(d, 182, 228, 34); draw_wheel(d, 314, 228, 34); draw_wheel(d, 404, 228, 34)
    elif style == "bus":
        d.rounded_rectangle((64, 96, 446, 222), radius=18, fill=paint, outline=dark_p, width=3)
        for wx in range(88, 390, 56):
            d.rounded_rectangle((wx, 118, wx + 44, 164), radius=6, fill=glass)
        d.rounded_rectangle((400, 118, 434, 170), radius=6, fill=glass)
        d.line((68, 182, 442, 182), fill=(246, 214, 96, 235), width=6)
        draw_wheel(d, 140, 228, 34); draw_wheel(d, 370, 228, 34)
    elif style == "refuse":
        d.rounded_rectangle((74, 98, 316, 216), radius=16, fill=paint, outline=dark_p, width=3)
        d.polygon([(74, 106), (126, 98), (126, 216), (74, 204)], fill=dark_p)
        d.rounded_rectangle((326, 126, 432, 220), radius=16, fill=lighten(paint, 0.08), outline=dark_p, width=3)
        d.rounded_rectangle((344, 140, 412, 176), radius=6, fill=glass)
        draw_wheel(d, 142, 228, 34); draw_wheel(d, 214, 228, 34); draw_wheel(d, 378, 228, 34)

    if hp_tag:
        f = load_font(20, bold=True)
        tw_b = d.textlength(hp_tag, font=f)
        d.rounded_rectangle((TW - tw_b - 42, 16, TW - 18, 52), radius=14, fill=(0, 0, 0, 120))
        d.text((TW - tw_b - 30, 22), hp_tag, font=f, fill=(238, 246, 255, 245))
    save_thumb(key, img)


def draw_material(key: str, badge: str, c_a: RGB, c_b: RGB, kind: str) -> None:
    img = make_thumb_card(lerp_rgb((24, 30, 42), c_a, 0.25), (14, 18, 28), badge, c_a)
    d = ImageDraw.Draw(img)
    d.ellipse((120, 232, 392, 268), fill=(0, 0, 0, 120))
    if kind == "concrete":
        for row, ox in ((0, 0), (1, 22)):
            for col in range(3):
                x = 122 + col * 86 + ox; y = 180 - row * 56
                d.rounded_rectangle((x, y, x + 78, y + 50), radius=6, fill=c_a, outline=darken(c_a, 0.65), width=3)
                d.ellipse((x + 12, y + 12, x + 32, y + 36), fill=c_b)
                d.ellipse((x + 46, y + 12, x + 66, y + 36), fill=c_b)
    elif kind == "lumber":
        for i in range(5):
            y = 206 - i * 24; ox = (i % 2) * 14
            d.rounded_rectangle((112 + ox, y, 392 + ox, y + 20), radius=4, fill=lerp_rgb(c_a, c_b, i / 5.0), outline=darken(c_a, 0.58), width=2)
    elif kind == "steel":
        for i, y in enumerate((194, 134)):
            ox = i * 24
            d.rectangle((116 + ox, y, 386 + ox, y + 14), fill=lighten(c_a, 0.3))
            d.rectangle((116 + ox, y + 14, 386 + ox, y + 38), fill=darken(c_a, 0.72))
            d.rectangle((116 + ox, y + 38, 386 + ox, y + 52), fill=c_a)
    elif kind == "fasteners":
        d.rounded_rectangle((146, 138, 366, 240), radius=14, fill=c_b, outline=lighten(c_a, 0.2), width=3)
        for bx in (192, 256, 320):
            d.rectangle((bx - 18, 102, bx + 18, 122), fill=lighten(c_a, 0.4))
            d.rectangle((bx - 8, 122, bx + 8, 186), fill=c_a)
            d.line((bx - 8, 140, bx + 8, 146), fill=darken(c_a, 0.55), width=3)
            d.line((bx - 8, 158, bx + 8, 164), fill=darken(c_a, 0.55), width=3)
    elif kind == "glass":
        for i in range(3):
            ox = i * 32; oy = i * -14
            d.polygon([(148 + ox, 232 + oy), (190 + ox, 104 + oy), (322 + ox, 104 + oy), (280 + ox, 232 + oy)],
                      fill=(*c_a, 145), outline=(224, 246, 255, 240), width=4)
            d.line((194 + ox, 118 + oy, 168 + ox, 206 + oy), fill=(255, 255, 255, 195), width=7)
    elif kind == "cladding":
        for i in range(6):
            x = 128 + i * 44
            d.rounded_rectangle((x, 108, x + 38, 242), radius=5, fill=lerp_rgb(c_a, c_b, (i % 2) * 0.65), outline=darken(c_a, 0.6), width=2)
    save_thumb(key, img)


def draw_machine(key: str, badge: str, accent: RGB, symbol: str) -> None:
    img = make_thumb_card(lerp_rgb((22, 32, 48), accent, 0.24), (10, 16, 28), badge, accent)
    d = ImageDraw.Draw(img)
    d.ellipse((142, 236, 370, 266), fill=(0, 0, 0, 125))
    body = (212, 224, 236, 255)
    body_d = (86, 100, 120, 255)

    if symbol == "panel":
        d.rounded_rectangle((176, 86, 336, 246), radius=14, fill=body_d, outline=accent, width=4)
        d.polygon([(264, 114), (222, 174), (254, 174), (242, 222), (294, 156), (260, 156)], fill=(255, 220, 74, 255))
    elif symbol == "water":
        d.rounded_rectangle((164, 126, 348, 240), radius=24, fill=accent, outline=(220, 248, 255, 230), width=4)
        d.polygon([(256, 78), (290, 126), (222, 126)], fill=(140, 226, 255, 255))
        d.ellipse((234, 156, 278, 206), fill=(224, 248, 255, 255))
    elif symbol == "rack":
        for x in (148, 356): d.rectangle((x, 96, x + 14, 246), fill=accent)
        for y in (118, 166, 214):
            d.rectangle((148, y, 370, y + 10), fill=lighten(accent, 0.3))
            d.rounded_rectangle((174, y - 30, 226, y), radius=4, fill=(214, 166, 98, 255))
            d.rounded_rectangle((240, y - 26, 310, y), radius=4, fill=(148, 176, 206, 255))
    elif symbol == "pos":
        d.rounded_rectangle((184, 168, 328, 240), radius=10, fill=body_d)
        d.rounded_rectangle((176, 94, 336, 176), radius=14, fill=(28, 38, 52, 255), outline=accent, width=4)
        d.rounded_rectangle((196, 112, 316, 156), radius=6, fill=(76, 228, 164, 240))
    elif symbol == "bench":
        d.rectangle((116, 146, 396, 168), fill=(196, 144, 86, 255))
        for x in (136, 360): d.rectangle((x, 168, x + 18, 246), fill=body_d)
        d.rounded_rectangle((158, 114, 232, 146), radius=6, fill=accent)
        d.rounded_rectangle((276, 108, 344, 146), radius=6, fill=(214, 224, 236, 255))
    elif symbol == "saw":
        d.rounded_rectangle((128, 170, 384, 238), radius=10, fill=body_d)
        d.ellipse((196, 96, 316, 216), fill=body, outline=accent, width=8)
        d.ellipse((238, 138, 274, 174), fill=accent)
    elif symbol == "conveyor":
        d.rounded_rectangle((100, 176, 412, 214), radius=18, fill=body_d, outline=accent, width=4)
        for wx in range(130, 396, 52): d.ellipse((wx - 12, 184, wx + 12, 206), fill=(196, 208, 220, 255))
        for bx in (154, 266): d.rounded_rectangle((bx, 116, bx + 78, 176), radius=6, fill=(212, 156, 86, 255))
    elif symbol == "kitchen":
        d.rounded_rectangle((132, 116, 380, 244), radius=12, fill=body, outline=body_d, width=4)
        d.rectangle((132, 152, 380, 166), fill=accent)
        for bx in (176, 256, 336): d.ellipse((bx - 22, 102, bx + 22, 128), fill=(255, 114, 52, 255))
        d.rounded_rectangle((164, 180, 348, 228), radius=8, fill=(44, 52, 66, 255))
    elif symbol == "grow":
        d.rectangle((146, 92, 366, 242), outline=body_d, width=8)
        d.rectangle((156, 98, 356, 112), fill=(226, 126, 255, 255))
        for px in (186, 256, 326):
            d.rounded_rectangle((px - 22, 206, px + 22, 236), radius=4, fill=(138, 92, 62, 255))
            d.ellipse((px - 26, 146, px + 26, 208), fill=(66, 204, 108, 255))
    elif symbol == "vat":
        d.rounded_rectangle((168, 96, 344, 236), radius=24, fill=body_d, outline=accent, width=4)
        d.rounded_rectangle((196, 122, 316, 198), radius=14, fill=(*accent, 210))
        d.ellipse((218, 146, 240, 168), fill=(255, 255, 255, 180))
        d.ellipse((268, 134, 286, 152), fill=(255, 255, 255, 160))
    elif symbol == "curing":
        d.rounded_rectangle((168, 86, 344, 244), radius=14, fill=body_d, outline=accent, width=4)
        for y in (122, 162, 202):
            d.line((182, y, 330, y), fill=(212, 224, 236, 220), width=5)
            d.rounded_rectangle((198, y - 16, 314, y - 2), radius=4, fill=accent)
    elif symbol == "scrubber":
        d.rounded_rectangle((146, 110, 366, 238), radius=22, fill=body, outline=accent, width=4)
        d.ellipse((196, 118, 316, 230), fill=body_d, outline=accent, width=4)
        for ang in (0, 60, 120, 180, 240, 300):
            rad = math.radians(ang)
            d.line((256, 174, 256 + math.cos(rad) * 44, 174 + math.sin(rad) * 44), fill=accent, width=10)
    elif symbol == "pump":
        d.rounded_rectangle((184, 86, 324, 246), radius=14, fill=accent, outline=(255, 255, 255, 180), width=3)
        d.rounded_rectangle((204, 108, 304, 160), radius=8, fill=(24, 34, 48, 255))
        d.rounded_rectangle((216, 120, 292, 148), radius=4, fill=(104, 238, 166, 255))
        d.arc((294, 116, 368, 230), -90, 90, fill=(32, 38, 48, 255), width=12)
    elif symbol == "lift":
        d.rectangle((140, 92, 162, 246), fill=accent)
        d.rectangle((350, 92, 372, 246), fill=accent)
        d.rectangle((132, 152, 380, 166), fill=(214, 224, 236, 255))
        d.rounded_rectangle((188, 112, 324, 152), radius=14, fill=(224, 68, 68, 255))
    elif symbol == "washer":
        d.rounded_rectangle((164, 86, 348, 246), radius=16, fill=body, outline=body_d, width=4)
        d.ellipse((194, 124, 318, 232), fill=body_d, outline=accent, width=6)
        d.pieslice((204, 134, 308, 222), 10, 175, fill=accent)
    elif symbol == "arcade":
        d.polygon([(176, 86), (336, 86), (348, 246), (164, 246)], fill=darken(accent, 0.72), outline=accent, width=4)
        d.rounded_rectangle((196, 118, 316, 186), radius=8, fill=(56, 236, 228, 245))
        d.rectangle((196, 94, 316, 112), fill=(255, 212, 74, 255))
        d.ellipse((212, 198, 236, 222), fill=(255, 76, 92, 255))
        d.ellipse((276, 200, 294, 218), fill=(112, 255, 136, 255))
    elif symbol == "clinic":
        d.rounded_rectangle((124, 174, 388, 214), radius=12, fill=body, outline=body_d, width=3)
        d.rounded_rectangle((132, 146, 206, 178), radius=10, fill=(238, 246, 255, 255))
        d.rectangle((144, 214, 160, 246), fill=body_d)
        d.rectangle((352, 214, 368, 246), fill=body_d)
        d.rectangle((242, 92, 270, 148), fill=(236, 62, 68, 255))
        d.rectangle((228, 106, 284, 134), fill=(236, 62, 68, 255))
    save_thumb(key, img)


def draw_item(key: str, badge: str, accent: RGB, icon_type: str) -> None:
    img = make_thumb_card(lerp_rgb((22, 28, 42), accent, 0.25), (12, 16, 26), badge, accent)
    d = ImageDraw.Draw(img)
    d.ellipse((150, 232, 362, 266), fill=(0, 0, 0, 120))
    if icon_type == "crate":
        d.rounded_rectangle((164, 106, 348, 240), radius=12, fill=accent, outline=darken(accent, 0.58), width=4)
        d.line((164, 152, 348, 152), fill=darken(accent, 0.65), width=4)
        d.line((256, 106, 256, 240), fill=darken(accent, 0.65), width=4)
    elif icon_type == "food":
        d.ellipse((156, 122, 356, 238), fill=(238, 244, 250, 255), outline=(170, 184, 200, 255), width=4)
        d.ellipse((194, 142, 318, 212), fill=accent)
        d.ellipse((212, 152, 256, 184), fill=(92, 204, 102, 255))
    elif icon_type == "drop":
        d.polygon([(256, 86), (318, 178), (256, 244), (194, 178)], fill=accent)
        d.ellipse((198, 146, 314, 242), fill=accent)
        d.ellipse((220, 164, 246, 198), fill=(255, 255, 255, 145))
    elif icon_type == "can":
        d.rounded_rectangle((188, 102, 324, 242), radius=16, fill=accent, outline=darken(accent, 0.6), width=4)
        d.rounded_rectangle((220, 82, 270, 106), radius=6, fill=darken(accent, 0.72))
        d.line((212, 134, 300, 210), fill=(255, 255, 255, 100), width=10)
        d.line((300, 134, 212, 210), fill=(255, 255, 255, 100), width=10)
    elif icon_type == "toolkit":
        d.rounded_rectangle((158, 128, 354, 238), radius=14, fill=accent, outline=darken(accent, 0.6), width=4)
        d.rounded_rectangle((216, 98, 296, 136), radius=10, outline=(228, 236, 244, 255), width=10)
        d.rectangle((158, 168, 354, 180), fill=(238, 244, 252, 220))
    elif icon_type == "medical":
        d.rounded_rectangle((164, 114, 348, 238), radius=16, fill=(242, 246, 252, 255), outline=(196, 206, 218, 255), width=4)
        d.rectangle((240, 138, 272, 214), fill=accent)
        d.rectangle((218, 160, 294, 192), fill=accent)
    elif icon_type == "chair":
        d.rounded_rectangle((184, 100, 328, 178), radius=14, fill=accent)
        d.rounded_rectangle((176, 174, 336, 206), radius=10, fill=lighten(accent, 0.14))
        d.rectangle((188, 206, 204, 246), fill=darken(accent, 0.62))
        d.rectangle((308, 206, 324, 246), fill=darken(accent, 0.62))
    elif icon_type == "leaf":
        d.ellipse((196, 100, 316, 228), fill=accent)
        d.polygon([(256, 86), (326, 160), (256, 236), (186, 160)], fill=lighten(accent, 0.12))
        d.line((256, 116, 256, 244), fill=darken(accent, 0.55), width=6)
    elif icon_type == "token":
        d.ellipse((178, 96, 334, 248), fill=accent, outline=(255, 255, 255, 190), width=6)
        d.ellipse((198, 116, 314, 228), outline=darken(accent, 0.6), width=5)
        d.polygon([(256, 136), (292, 172), (256, 208), (220, 172)], fill=(255, 255, 255, 235))
    elif icon_type == "board":
        for i in range(4):
            y = 204 - i * 26
            d.rounded_rectangle((128, y, 384, y + 20), radius=5, fill=lerp_rgb(accent, lighten(accent, 0.25), i / 4.0))
    save_thumb(key, img)


def draw_property(key: str, badge: str, zone_color: RGB, style: str) -> None:
    sky_top = lerp_rgb((28, 52, 86), zone_color, 0.18)
    sky_bot = (56, 88, 126)
    img = make_thumb_card(sky_top, sky_bot, badge, zone_color, floor_tint=(48, 86, 56))
    d = ImageDraw.Draw(img)
    if style == "shop":
        d.rounded_rectangle((132, 114, 380, 234), radius=8, fill=(224, 214, 198, 255), outline=(128, 116, 100, 255), width=3)
        d.rectangle((124, 104, 388, 126), fill=zone_color)
        for wx in (154, 286): d.rectangle((wx, 152, wx + 72, 208), fill=(154, 210, 238, 240))
        d.rectangle((236, 166, 276, 234), fill=(92, 66, 48, 255))
    elif style == "home":
        d.polygon([(256, 78), (394, 154), (118, 154)], fill=darken(zone_color, 0.7))
        d.rectangle((146, 150, 366, 236), fill=(238, 232, 218, 255))
        d.rectangle((236, 182, 276, 236), fill=(116, 72, 46, 255))
        for wx in (168, 300): d.rectangle((wx, 168, wx + 48, 204), fill=(166, 216, 242, 240))
    elif style == "industrial":
        d.rectangle((112, 128, 364, 236), fill=(162, 172, 184, 255))
        d.polygon([(112, 128), (186, 98), (186, 128), (260, 98), (260, 128), (334, 98), (334, 128)], fill=zone_color)
        d.rectangle((370, 74, 396, 236), fill=(112, 120, 130, 255))
        for gx in (138, 238): d.rectangle((gx, 168, gx + 76, 236), fill=(76, 86, 98, 255))
    elif style == "fuel":
        d.rectangle((124, 114, 388, 136), fill=zone_color)
        for px in (168, 336): d.rectangle((px, 136, px + 14, 236), fill=(214, 222, 232, 255))
        d.rounded_rectangle((226, 168, 286, 234), radius=6, fill=(238, 242, 248, 255))
    elif style == "farm":
        d.polygon([(204, 92), (288, 140), (120, 140)], fill=(144, 40, 36, 255))
        d.rectangle((132, 140, 276, 228), fill=(186, 52, 46, 255))
        d.rectangle((184, 168, 224, 228), fill=(240, 232, 222, 255))
        for row in range(4):
            y = 196 + row * 18
            d.line((296, y, 444, y), fill=(96, 194, 78, 255), width=9)
    elif style == "lakefront":
        d.rectangle((0, 206, TW, TH), fill=(42, 136, 198, 225))
        d.rounded_rectangle((116, 116, 396, 206), radius=10, fill=(240, 238, 232, 255))
        d.rectangle((116, 152, 396, 164), fill=zone_color)
        for wx in (142, 220, 298):
            d.rectangle((wx, 126, wx + 62, 150), fill=(148, 214, 248, 245))
            d.rectangle((wx, 170, wx + 62, 198), fill=(148, 214, 248, 245))
        # Re-apply rounded corner alpha mask so water never leaks outside rounded frame
        img.putalpha(Image.fromarray(
            __import__("numpy").minimum(
                __import__("numpy").array(img.getchannel("A")),
                __import__("numpy").array(rounded_mask(TW, TH, 24)),
            )
        ) if False else rounded_mask(TW, TH, 24))
    save_thumb(key, img)


def build_thumbs() -> int:
    count = 0

    # 6 BuildMart Materials
    draw_material("mat_concrete",  "MATERIAL", (166, 176, 186), (92, 102, 114), "concrete"); count += 1
    draw_material("mat_lumber",    "MATERIAL", (196, 138, 82),  (132, 82, 42),  "lumber");   count += 1
    draw_material("mat_steel",     "MATERIAL", (134, 162, 194), (68, 86, 110),  "steel");    count += 1
    draw_material("mat_fasteners", "MATERIAL", (212, 196, 116), (86, 102, 124), "fasteners");count += 1
    draw_material("mat_glass",     "MATERIAL", (128, 212, 248), (64, 138, 186), "glass");    count += 1
    draw_material("mat_cladding",  "MATERIAL", (184, 116, 86),  (92, 126, 112), "cladding"); count += 1

    # 18 BuildMart Machines
    machines = [
        ("mach_utility_panel",     "UTILITY",  (242, 186, 48),  "panel"),
        ("mach_water_node",        "UTILITY",  (56, 188, 242),  "water"),
        ("mach_storage_rack",      "STORAGE",  (118, 156, 206), "rack"),
        ("mach_pos_terminal",      "RETAIL",   (52, 210, 148),  "pos"),
        ("mach_workbench",         "CRAFT",    (232, 148, 62),  "bench"),
        ("mach_lumber_cutter",     "CRAFT",    (218, 106, 56),  "saw"),
        ("mach_goods_packer",      "LOGISTICS",(76, 172, 232),  "conveyor"),
        ("mach_kitchen_station",   "DINING",   (242, 112, 74),  "kitchen"),
        ("mach_botanical_planter", "BOTANICAL",(182, 102, 242), "grow"),
        ("mach_synthesis_station", "SPEC OPS", (196, 78, 206),  "vat"),
        ("mach_curing_rack",       "SPEC OPS", (166, 98, 224),  "curing"),
        ("mach_air_scrubber",      "AIR/ENV",  (86, 206, 218),  "scrubber"),
        ("mach_fuel_pump",         "FUEL",     (242, 122, 42),  "pump"),
        ("mach_repair_lift",       "AUTO",     (66, 152, 242),  "lift"),
        ("mach_washer_dryer",      "SERVICE",  (78, 186, 242),  "washer"),
        ("mach_arcade_cabinet",    "ARCADE",   (166, 86, 250),  "arcade"),
        ("mach_clinic_exam_bed",   "MEDICAL",  (236, 76, 84),   "clinic"),
        ("mach_warehouse_rack",    "FREIGHT",  (92, 148, 206),  "rack"),
    ]
    for k, b, c, s in machines:
        draw_machine(k, b, c, s); count += 1

    # 21 Dealership Vehicles
    cars = [
        ("car_county_compact",     "hatch",    (72, 118, 174),  "STARTER",  "125 HP"),
        ("car_trail_buggy",        "buggy",    (138, 122, 76),  "UTILITY",  "195 HP"),
        ("car_apex_coupe",         "sport",    (198, 24, 24),   "SPORT",    "440 HP"),
        ("car_midnight_gt",        "sport",    (32, 36, 46),    "SPORT",    "560 HP"),
        ("car_gold_roadster",      "sport",    (214, 164, 46),  "SPORT",    "465 HP"),
        ("car_cargo_van",          "van",      (228, 232, 238), "UTILITY",  "275 HP"),
        ("car_buildmart_van",      "van",      (236, 102, 16),  "UTILITY",  "290 HP"),
        ("car_civic_sedan",        "sedan",    (174, 184, 196), "SPORT",    "205 HP"),
        ("car_rancher_pickup",     "pickup",   (36, 108, 56),   "UTILITY",  "345 HP"),
        ("car_overland_suv",       "suv",      (32, 62, 144),   "UTILITY",  "320 HP"),
        ("car_interceptor",        "sedan",    (36, 42, 54),    "SPORT",    "480 HP"),
        ("car_townline_hatch",     "hatch",    (46, 108, 198),  "SPORT",    "205 HP"),
        ("car_roadline_sport",     "sport",    (200, 32, 22),   "SPORT",    "425 HP"),
        ("car_workhorse_pickup",   "pickup",   (52, 98, 58),    "UTILITY",  "310 HP"),
        ("car_enterprise_box",     "boxtruck", (208, 214, 220), "UTILITY",  "250 HP"),
        ("car_enterprise_flatbed", "flatbed",  (92, 102, 86),   "UTILITY",  "285 HP"),
        ("car_track_special",      "sport",    (128, 28, 184),  "SPORT",    "515 HP"),
        ("car_metro_van",          "van",      (214, 224, 234), "UTILITY",  "300 HP"),
        ("fleet_county_semi",      "semi",     (62, 76, 98),    "FLEET",    "450 HP"),
        ("fleet_county_bus",       "bus",      (52, 98, 184),   "FLEET",    "320 HP"),
        ("fleet_county_refuse",    "refuse",   (46, 108, 56),   "FLEET",    "360 HP"),
    ]
    for k, st, paint, badge, hp in cars:
        draw_vehicle(k, st, paint, badge, hp); count += 1

    # 24 Marketplace Catalog Items
    items = [
        ("item_raw_food",          "FOOD",       (108, 196, 86),  "food"),
        ("item_packaged_food",     "RETAIL",     (224, 152, 62),  "crate"),
        ("item_meal",              "DINER",      (236, 114, 62),  "food"),
        ("item_water_supply",      "UTILITY",    (56, 188, 242),  "drop"),
        ("item_fuel",              "ENERGY",     (238, 128, 38),  "can"),
        ("item_lumber",            "BUILD",      (192, 134, 78),  "board"),
        ("item_cut_board",         "MFG",        (216, 162, 98),  "board"),
        ("item_fasteners",         "BUILD",      (204, 192, 112), "toolkit"),
        ("item_furniture",         "GOODS",      (184, 112, 68),  "chair"),
        ("item_steel",             "BUILD",      (134, 162, 196), "board"),
        ("item_concrete",          "BUILD",      (166, 176, 188), "crate"),
        ("item_glass",             "BUILD",      (128, 214, 248), "crate"),
        ("item_packaging",         "LOGISTICS",  (198, 158, 102), "crate"),
        ("item_repair_kit",        "SERVICE",    (226, 78, 72),   "toolkit"),
        ("item_detergent",         "LAUNDRY",    (82, 182, 242),  "drop"),
        ("item_medical_supply",    "MEDICAL",    (234, 66, 74),   "medical"),
        ("item_office_supply",     "OFFICE",     (124, 168, 224), "crate"),
        ("item_arcade_part",       "ARCADE",     (168, 92, 248),  "toolkit"),
        ("item_decor",             "INTERIOR",   (232, 162, 196), "chair"),
        ("item_seed_food",         "FARM",       (98, 198, 92),   "leaf"),
        ("item_crop_output",       "BOTANICAL",  (118, 214, 124), "token"),
        ("item_contraband_input",  "SPEC OPS",   (192, 74, 212),  "token"),
        ("item_contraband_output", "SPEC OPS",   (224, 62, 148),  "crate"),
        ("item_salvage",           "SALVAGE",    (142, 154, 166), "toolkit"),
    ]
    for k, b, c, t in items:
        draw_item(k, b, c, t); count += 1

    # 10 Development Plots
    plots = [
        ("plot_mainstreetshop",   "COMMERCIAL",   (46, 174, 134), "shop"),
        ("plot_downtowncorner",   "COMMERCIAL",   (56, 148, 224), "shop"),
        ("plot_civicsquareeast",  "COMMERCIAL",   (96, 134, 214), "shop"),
        ("plot_midtownhomes",     "RESIDENTIAL",  (224, 138, 76), "home"),
        ("plot_industrialnorth",  "INDUSTRIAL",   (118, 138, 162),"industrial"),
        ("plot_industrialsouth",  "INDUSTRIAL",   (146, 118, 102),"industrial"),
        ("plot_roadsidefuel",     "FUEL LOT",     (238, 132, 42), "fuel"),
        ("plot_greenvalleyfarm",  "AGRICULTURAL", (86, 186, 92),  "farm"),
        ("plot_civicwarehouse",   "INDUSTRIAL",   (98, 138, 182), "industrial"),
        ("plot_lakefrontestate",  "ESTATE",       (52, 188, 214), "lakefront"),
    ]
    for k, b, c, st in plots:
        draw_property(k, b, c, st); count += 1

    # Blueprint default card (draw grid before rounded badge!)
    bp_bg = make_gradient(TW, TH, (32, 82, 168), (16, 36, 86), diagonal=True)
    bd = ImageDraw.Draw(bp_bg)
    for x in range(32, TW, 40): bd.line((x, 0, x, TH), fill=(255, 255, 255, 28), width=2)
    for y in range(32, TH, 40): bd.line((0, y, TW, y), fill=(255, 255, 255, 28), width=2)
    bp_font = load_font(20, bold=True)
    bp_tw = bd.textlength("BLUEPRINT", font=bp_font)
    bd.rounded_rectangle((18, 16, 18 + bp_tw + 26, 52), radius=14, fill=(0, 0, 0, 148), outline=(118, 194, 255, 210), width=2)
    bd.text((31, 22), "BLUEPRINT", font=bp_font, fill=(246, 250, 255, 255))
    bd.rounded_rectangle((132, 92, 380, 246), radius=12, outline=(255, 255, 255, 230), width=6)
    bd.line((256, 92, 256, 246), fill=(255, 255, 255, 190), width=5)
    bd.line((132, 174, 380, 174), fill=(255, 255, 255, 190), width=5)
    bd.rounded_rectangle((3, 3, TW - 4, TH - 4), radius=24, outline=(255, 255, 255, 62), width=4)
    bp = Image.new("RGBA", (TW, TH), (0, 0, 0, 0))
    bp.paste(bp_bg, (0, 0), rounded_mask(TW, TH, 24))
    save_thumb("blueprint_default", bp); count += 1

    return count


def main() -> None:
    ICONS_DIR.mkdir(parents=True, exist_ok=True)
    THUMBS_DIR.mkdir(parents=True, exist_ok=True)
    n_icons = build_icons()
    n_thumbs = build_thumbs()
    print(f"Generated {n_icons} app icons -> {ICONS_DIR}")
    print(f"Generated {n_thumbs} product/vehicle/property thumbnails -> {THUMBS_DIR}")
    print(f"TOTAL: {n_icons + n_thumbs} PNGs")


if __name__ == "__main__":
    main()
