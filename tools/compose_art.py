#!/usr/bin/env python3
# 谷仓共创计划 · 谷仓 SDGOODS 开放平台基础工程 · 开发工具
# https://github.com/SDGOODS/SDGOODS-ESP32S3
#
# Copyright (c) 2026 深圳希德创新网络有限公司 (SDGOODS)
# 「谷仓共创计划」与「谷仓 SDGOODS 开放平台」项目、谷仓次元屏（谷仓电子徽章）设备，
#   以及本基础代码的著作权与相关权利，均归深圳希德创新网络有限公司所有。
# SPDX-License-Identifier: Apache-2.0
#
# 本工具以 Apache-2.0 发布：可自由商用。详见 LICENSING.md。
#

# SPDX-License-Identifier: Apache-2.0
"""Compose the final 接福纳财 art from the user's reference art.

The reference sheet is used as the visual source (the user explicitly asked for
an identical IP style).  Backgrounds are recomposed from clean reference pieces,
while the foreground sprites are alpha-cutout with an anime segmentation model.
Only the generated PNGs are consumed by pack_assets.py.

Usage: python3 tools/compose_art.py
Requires: pillow, numpy, opencv-python-headless
"""
from __future__ import annotations

import math
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
REF = ROOT / "assets" / "ref_cut"
SRC = ROOT / "assets" / "ref_src"
PNG = ROOT / "assets" / "png"
FONT = ROOT / "assets" / "fonts" / "MaShanZheng-Regular.ttf"
RNG = np.random.default_rng(23)
W = H = 1080


def gradient(colors):
    y = np.linspace(0, 1, H)[:, None]
    stops = [(0.0, np.array(colors[0])), (0.48, np.array(colors[1])), (1.0, np.array(colors[2]))]
    out = np.zeros((H, W, 3), float)
    for i in range(len(stops) - 1):
        p0, c0 = stops[i]
        p1, c1 = stops[i + 1]
        m = (y[:, 0] >= p0) & (y[:, 0] <= p1)
        t = ((y[:, 0][m] - p0) / (p1 - p0))[:, None]
        out[m] = c0[None, :] + (c1 - c0)[None, :] * t[:, None]
    return Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).convert("RGBA")


def feather_rgba(src, feather=60, opacity=255, blur=0):
    if blur:
        src = src.filter(ImageFilter.GaussianBlur(blur))
    arr = np.array(src).astype(float)
    h, w = arr.shape[:2]
    gx = np.minimum(np.arange(w), np.arange(w)[::-1]) / max(1, feather)
    gy = np.minimum(np.arange(h), np.arange(h)[::-1]) / max(1, feather)
    f = np.clip(np.minimum(gx[None, :], gy[:, None]), 0, 1)
    arr[:, :, 3] *= f * opacity / 255
    return Image.fromarray(arr.astype(np.uint8), "RGBA")


def paste_crop(im, path, box, pos, size, opacity=200, feather=70, blur=1.5):
    src = Image.open(path).convert("RGBA").crop(box).resize(size, Image.Resampling.LANCZOS)
    src = feather_rgba(src, feather, opacity, blur)
    im.alpha_composite(src, pos)


def paste_sprite(im, path, pos, size, opacity=255, flip=False, rotate=0):
    s = Image.open(path).convert("RGBA").resize(size, Image.Resampling.LANCZOS)
    if flip:
        s = s.transpose(Image.FLIP_LEFT_RIGHT)
    if rotate:
        s = s.rotate(rotate, expand=True, resample=Image.Resampling.BICUBIC)
    if opacity < 255:
        a = s.getchannel("A").point(lambda v: int(v * opacity / 255))
        s.putalpha(a)
    im.alpha_composite(s, pos)


def mountains(im):
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for base, alpha, col, amp in [(610, 36, (126, 160, 148), 60),
                                  (675, 50, (108, 146, 134), 50),
                                  (745, 60, (86, 124, 114), 40)]:
        pts = [(0, base)]
        for x in range(0, W + 100, 100):
            pts.append((x, base - amp * math.sin(x / 300.0) - 20 * math.sin(x / 110.0)))
        pts += [(W, H), (0, H)]
        d.polygon(pts, fill=col + (alpha,))
    im.alpha_composite(layer.filter(ImageFilter.GaussianBlur(16)))


def make_background(dusk=False):
    if dusk:
        im = gradient(((214, 232, 233), (244, 229, 212), (196, 219, 212)))
    else:
        im = gradient(((234, 244, 237), (251, 247, 232), (214, 232, 221)))
    mountains(im)
    paste_crop(im, SRC / "ref_panel1.png", (0, 55, 95, 230), (-40, 10), (235, 420), 175, 75, 2.0)
    paste_crop(im, SRC / "ref_panel1.png", (315, 55, 404, 230), (W - 195, -5), (220, 400), 170, 75, 2.0)
    paste_crop(im, SRC / "ref_panel1.png", (330, 60, 404, 225), (W // 2 - 85, 60), (170, 330), 55, 90, 4.0)

    p5 = Image.open(SRC / "ref_panel5.png").convert("RGBA")
    pond = p5.crop((18, 590, 386, 634)).resize((W, int(44 * W / 368)), Image.Resampling.LANCZOS)
    pond = feather_rgba(pond, 26, 255, 2)
    arr = np.array(pond).astype(float)
    ramp = np.clip(np.arange(arr.shape[0]) / 70.0, 0, 1)[:, None]
    arr[:, :, 3] *= ramp
    pond = Image.fromarray(arr.astype(np.uint8), "RGBA")
    py = H - pond.height + 4
    im.alpha_composite(pond, (0, py))

    wash = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    wd = ImageDraw.Draw(wash)
    for yy in range(py - 90, py + 30):
        a = int(70 * max(0, yy - (py - 90)) / 120)
        wd.line([(0, yy), (W, yy)], fill=(126, 166, 154, a))
    im.alpha_composite(wash.filter(ImageFilter.GaussianBlur(12)))

    for path, pos, size, op, flip in [
        (REF / "lantern_tr.png", (205, 30), (74, 100), 245, False),
        (REF / "lantern_ml.png", (W - 255, 35), (70, 98), 235, True),
        (REF / "lantern_tr.png", (26, 420), (48, 66), 175, False),
        (REF / "lantern_ml.png", (W - 72, 365), (46, 64), 185, True),
    ]:
        paste_sprite(im, path, pos, size, op, flip)

    mist = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    md = ImageDraw.Draw(mist)
    for (cx, cy, rx, ry, a) in [(520, 500, 410, 80, 100), (260, 420, 310, 70, 65),
                                (830, 455, 300, 60, 65), (500, 640, 560, 65, 70),
                                (540, 190, 360, 60, 50)]:
        md.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=(255, 252, 244, a))
    im.alpha_composite(mist.filter(ImageFilter.GaussianBlur(28)))

    if dusk:
        moon = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        md = ImageDraw.Draw(moon)
        md.ellipse([W // 2 - 68, 62, W // 2 + 96, 226], fill=(255, 248, 214, 225))
        im.alpha_composite(moon.filter(ImageFilter.GaussianBlur(2)))
        glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        gd = ImageDraw.Draw(glow)
        gd.ellipse([W // 2 - 200, -20, W // 2 + 230, 320], fill=(255, 244, 200, 70))
        im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(40)))
        d = ImageDraw.Draw(im)
        for _ in range(72):
            x = int(RNG.uniform(40, W - 40))
            y = int(RNG.uniform(0, H * 0.52))
            r = RNG.uniform(1.2, 3.0)
            d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 250, 226, int(RNG.uniform(80, 210))))

    d = ImageDraw.Draw(im)
    for _ in range(55):
        x = int(RNG.uniform(0, W))
        y = int(RNG.uniform(0, H))
        r = RNG.uniform(1.2, 3.8)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(246, 220, 151, int(RNG.uniform(50, 150))))

    arr = np.array(im).astype(float)
    grain = RNG.normal(0, 2.0, (H, W, 1)).repeat(3, axis=2)
    arr[:, :, :3] = np.clip(arr[:, :, :3] + grain, 0, 255)
    im = Image.fromarray(arr.astype(np.uint8), "RGBA")

    vig = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    vd = ImageDraw.Draw(vig)
    for i in range(18):
        a = int(4 + i * 1.3)
        vd.ellipse([-i * 10, -i * 10, W + i * 10, H + i * 10],
                   outline=(40, 70, 62, a), width=14)
    im.alpha_composite(vig.filter(ImageFilter.GaussianBlur(8)))
    return im


def normalize_item(name, box=56):
    im = Image.open(REF / f"{name}.png").convert("RGBA")
    arr = np.array(im)
    # Drop disconnected bits of background/badges left by the segmenter.
    mask = (arr[:, :, 3] > 20).astype(np.uint8)
    n, lab, stats, _ = cv2.connectedComponentsWithStats(mask, 8)
    if n > 2:
        keep = 1 + int(np.argmax(stats[1:, cv2.CC_STAT_AREA]))
        keep_mask = (lab == keep).astype(np.uint8)
        keep_mask = cv2.dilate(keep_mask, np.ones((3, 3), np.uint8))
        arr[:, :, 3] = np.where(keep_mask > 0, arr[:, :, 3], 0)
        im = Image.fromarray(arr, "RGBA")
    bb = im.getbbox()
    if bb:
        im = im.crop(bb)
    scale = min((box - 8) / im.width, (box - 8) / im.height)
    im = im.resize((max(1, int(im.width * scale)), max(1, int(im.height * scale))),
                   Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (box, box), (0, 0, 0, 0))
    x = (box - im.width) // 2
    y = (box - im.height) // 2
    # soft contact shadow
    sh = Image.new("RGBA", (box, box), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.ellipse([x + 4, y + im.height - 4, x + im.width - 4, y + im.height + 2],
               fill=(46, 75, 67, 55))
    sh = sh.filter(ImageFilter.GaussianBlur(2))
    canvas.alpha_composite(sh)
    canvas.alpha_composite(im, (x, y))
    canvas.save(PNG / f"item_{name}.png")


def make_title():
    Wt, Ht = 540, 164
    im = Image.new("RGBA", (Wt, Ht), (0, 0, 0, 0))
    font = ImageFont.truetype(str(FONT), 108)
    text = "接福纳财"
    mask = Image.new("L", (Wt, Ht), 0)
    md = ImageDraw.Draw(mask)
    md.text((Wt // 2 - 20, Ht // 2 + 4), text, font=font, anchor="mm", fill=255,
            stroke_width=2, stroke_fill=255)
    outline = mask.filter(ImageFilter.MaxFilter(5))
    shadow = Image.new("RGBA", (Wt, Ht), (53, 78, 70, 110))
    shadow.putalpha(mask.filter(ImageFilter.GaussianBlur(4)))
    im.alpha_composite(shadow, (0, 5))
    gold = Image.new("RGBA", (Wt, Ht), (213, 168, 73, 255))
    gold.putalpha(outline)
    im.alpha_composite(gold)
    fill = Image.new("RGBA", (Wt, Ht), (47, 72, 63, 255))
    fill.putalpha(mask)
    im.alpha_composite(fill)
    # seal
    sd = ImageDraw.Draw(im)
    sd.rounded_rectangle((Wt - 78, 16, Wt - 22, 90), radius=8,
                         fill=(176, 61, 50, 235), outline=(244, 213, 140, 255), width=3)
    sf = ImageFont.truetype(str(FONT), 30)
    sd.multiline_text((Wt - 50, 53), "纳\n福", font=sf, fill=(255, 246, 220, 255),
                      anchor="mm", spacing=-3)
    im.resize((260, 79), Image.Resampling.LANCZOS).save(PNG / "title_jie_fu_na_cai.png")


def make_banner(name, text):
    Wb, Hb = 480, 124
    im = Image.new("RGBA", (Wb, Hb), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.polygon([(34, 50), (8, 20), (8, 96), (34, 70)], fill=(226, 203, 154, 240),
              outline=(168, 124, 55, 255))
    d.polygon([(Wb - 34, 50), (Wb - 8, 20), (Wb - 8, 96), (Wb - 34, 70)],
              fill=(226, 203, 154, 240), outline=(168, 124, 55, 255))
    d.rounded_rectangle((30, 14, Wb - 30, Hb - 14), radius=34,
                        fill=(255, 249, 230, 248), outline=(206, 158, 66, 255), width=4)
    d.rounded_rectangle((40, 24, Wb - 40, Hb - 24), radius=26,
                        outline=(244, 216, 147, 255), width=2)
    for x in (34, Wb - 34):
        d.ellipse((x - 7, Hb // 2 - 7, x + 7, Hb // 2 + 7),
                  fill=(183, 62, 51, 255), outline=(244, 213, 140, 255), width=2)
    font = ImageFont.truetype(str(FONT), 62)
    mask = Image.new("L", (Wb, Hb), 0)
    md = ImageDraw.Draw(mask)
    md.text((Wb // 2, Hb // 2 + 4), text, font=font, anchor="mm", fill=255,
            stroke_width=1, stroke_fill=255)
    sh = Image.new("RGBA", (Wb, Hb), (60, 85, 75, 90))
    sh.putalpha(mask.filter(ImageFilter.GaussianBlur(2)))
    im.alpha_composite(sh, (0, 2))
    fill = Image.new("RGBA", (Wb, Hb), (49, 77, 68, 255))
    fill.putalpha(mask)
    im.alpha_composite(fill)
    im.save(PNG / f"{name}.png")


def make_lightning():
    Wl, Hl = 260, 420
    im = Image.new("RGBA", (Wl, Hl), (0, 0, 0, 0))
    glow = Image.new("RGBA", (Wl, Hl), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((20, 20, Wl - 20, Hl - 20), fill=(255, 240, 150, 90))
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(18)))
    bolt = [(150, 8), (78, 190), (132, 190), (92, 412), (196, 166), (140, 166)]
    d = ImageDraw.Draw(im)
    d.polygon(bolt, fill=(255, 250, 196, 255), outline=(209, 158, 56, 255))
    d.line(bolt + [bolt[0]], fill=(255, 255, 240, 255), width=5)
    im.save(PNG / "fx_lightning.png")


def make_ruyi():
    # A jade ruyi in the same palette, used for the extra catalog entry.
    import cairosvg
    svg = """<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
    <defs>
      <linearGradient id="j" x1="0" y1="0" x2="1" y2="1">
        <stop offset="0" stop-color="#d9f0d4"/><stop offset=".45" stop-color="#87c2a6"/>
        <stop offset="1" stop-color="#4c8b74"/>
      </linearGradient>
      <linearGradient id="g" x1="0" y1="0" x2="1" y2="0">
        <stop offset="0" stop-color="#f6df9b"/><stop offset=".5" stop-color="#d9a94b"/>
        <stop offset="1" stop-color="#a97727"/>
      </linearGradient>
      <filter id="s"><feDropShadow dx="0" dy="2" stdDeviation="2" flood-color="#315b56" flood-opacity=".35"/></filter>
    </defs>
    <path d="M22 82c10-19 31-27 55-21l20-18c10-9 23-2 21 9-1 8-7 12-15 11l-19-2-9 22c-9 20-31 28-49 18-11-6-16-11-4-19z" fill="url(#j)" stroke="#2f5c56" stroke-width="4" filter="url(#s)"/>
    <path d="M113 48c5 3 6 8 3 12-4-1-7-4-8-8" fill="#e6f6df" stroke="#2f5c56" stroke-width="2"/>
    <path d="M29 84c13 9 31 7 40-4M88 58c6-4 12-5 18-2" fill="none" stroke="#effbe7" stroke-width="2.5" stroke-linecap="round"/>
    <path d="M22 82c-7 2-12 8-12 15 7-2 13-6 18-12" fill="url(#j)" stroke="#2f5c56" stroke-width="3"/>
    <circle cx="64" cy="100" r="7" fill="url(#g)" stroke="#9a6b27" stroke-width="2"/>
    <path d="M64 107v9M55 112l9 8 9-8" fill="none" stroke="#b84338" stroke-width="4" stroke-linecap="round"/>
    <path d="M64 120v6" stroke="#b84338" stroke-width="2.5"/>
    </svg>"""
    cairosvg.svg2png(bytestring=svg.encode(), write_to=str(PNG / "item_ruyi.png"),
                     output_width=128, output_height=128)


def main():
    PNG.mkdir(parents=True, exist_ok=True)
    for name in ["coin", "gourd", "peach", "pomegranate", "necklace", "knot", "jade",
                 "brush", "guqin", "xiao", "dizi", "sachet", "rabbit_lantern",
                 "koi", "sky_lantern", "ingot"]:
        normalize_item(name)
    make_ruyi()
    # Hero: keep the lotus and rabbit, they fall below the screen in gameplay.
    hero = Image.open(REF / "hero.png").convert("RGBA")
    bb = hero.getbbox()
    hero = hero.crop(bb)
    hero.thumbnail((240, 211), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (240, 211), (0, 0, 0, 0))
    canvas.alpha_composite(hero, ((240 - hero.width) // 2, 211 - hero.height))
    canvas.save(PNG / "hero.png")
    for src, dst, size in [
        ("cloud_manual.png", "obstacle_cloud.png", (96, 64)),
        ("avatar.png", "avatar.png", (72, 72)),
        ("bunny.png", "bunny.png", (78, 86)),
        ("lantern_tr.png", "lantern.png", (64, 76)),
        ("floral_corner2.png", "floral_corner.png", (96, 74)),
        ("floral_branch.png", "floral_branch.png", (36, 56)),
        ("icon_flower_reward.png", "icon_flower_reward.png", (48, 38)),
        ("icon_scroll_reward.png", "icon_scroll_reward.png", (44, 52)),
        ("icon_medal_big.png", "icon_medal_big.png", (78, 62)),
        ("lotus_right.png", "lotus.png", (96, 72)),
    ]:
        im = Image.open(REF / src).convert("RGBA")
        im.thumbnail(size, Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", size, (0, 0, 0, 0))
        canvas.alpha_composite(im, ((size[0] - im.width) // 2, (size[1] - im.height) // 2))
        if dst == "avatar.png":
            # Circular portrait medallion.
            m = Image.new("L", size, 0)
            ImageDraw.Draw(m).ellipse((1, 1, size[0] - 2, size[1] - 2), fill=255)
            m = m.filter(ImageFilter.GaussianBlur(1))
            canvas.putalpha(Image.composite(canvas.getchannel("A"), Image.new("L", size, 0), m))
        canvas.save(PNG / dst)
    make_background(False).convert("RGB").resize((360, 360), Image.Resampling.LANCZOS).save(PNG / "bg_ink.png")
    make_background(True).convert("RGB").resize((360, 360), Image.Resampling.LANCZOS).save(PNG / "bg_wish.png")
    make_title()
    make_banner("banner_fuqi_manman", "福气满满")
    make_banner("banner_chengjiu", "成就达成")
    make_banner("banner_xifu_zailai", "惜福再来")
    make_lightning()
    # Final display-size pass: the panel is 360x360, so storing more pixels
    # than can ever be shown only wastes flash.
    finals = {
        "banner_fuqi_manman": (240, 62), "banner_chengjiu": (240, 62),
        "banner_xifu_zailai": (240, 62), "fx_lightning": (110, 190),
        "title_jie_fu_na_cai": (240, 73), "hero": (220, 193),
        "item_ruyi": (80, 80), "avatar": (64, 64), "bunny": (64, 70),
        "lotus": (80, 60), "floral_corner": (80, 62), "lantern": (56, 66),
        "obstacle_cloud": (88, 58), "icon_medal_big": (64, 51), "bg_wish": (300, 300),
    }
    for name, size in finals.items():
        p = PNG / f"{name}.png"
        im = Image.open(p).convert("RGBA")
        im.resize(size, Image.Resampling.LANCZOS).save(p)
    for name in ("butterfly", "icon_help", "icon_trophy", "lantern_string", "bunny", "lantern", "lotus", "floral_branch", "ui_tray"):
        p = PNG / f"{name}.png"
        if p.exists():
            p.unlink()
    print("composed", len(list(PNG.glob('*.png'))), "png assets")


if __name__ == "__main__":
    main()
