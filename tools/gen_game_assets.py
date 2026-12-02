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

# -*- coding: utf-8 -*-
# 谷仓共创计划 · 接福纳财 · 游戏素材生成工具
# Copyright (c) 2026
# SPDX-License-Identifier: Apache-2.0
"""Generate the original pale-ink Chinese festive art set used by JIE_FU_NA_CAI.

The sources are deterministic SVG files authored for this project.  They use the
provided in-game references only as a style direction: pale rice-paper washes,
soft teal ink, warm cinnabar, gold outlines and chibi proportions.  No pixels are
copied from the reference image.

Usage:
    python tools/gen_game_assets.py
"""

from __future__ import annotations

import math
import os
import re
from pathlib import Path
from xml.sax.saxutils import escape

import cairosvg
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "source"
PNG = ROOT / "assets" / "png"
OUT = ROOT / "main" / "assets"
OUT_C = OUT / "game_assets.c"
OUT_H = OUT / "game_assets.h"

INK = "#3d3a30"
DEEP = "#315b56"
TEAL = "#6f9c91"
SAGE = "#abc2b3"
GOLD = "#d7a84b"
GOLD_L = "#f4d98c"
GOLD_D = "#9a6b27"
RED = "#b84338"
RED_L = "#dd7767"
PINK = "#f4b3aa"
CREAM = "#fff8e8"
PALE = "#e8efe4"
JADE = "#76b69d"
BLUE = "#6f9ba3"
BROWN = "#76513b"

DEFS = f"""
<defs>
  <linearGradient id="gold" x1="0" y1="0" x2="1" y2="1">
    <stop offset="0" stop-color="{GOLD_L}"/><stop offset=".5" stop-color="{GOLD}"/><stop offset="1" stop-color="{GOLD_D}"/>
  </linearGradient>
  <linearGradient id="red" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="{RED_L}"/><stop offset="1" stop-color="{RED}"/>
  </linearGradient>
  <linearGradient id="jade" x1="0" y1="0" x2="1" y2="1">
    <stop offset="0" stop-color="#b7ddc9"/><stop offset=".48" stop-color="{JADE}"/><stop offset="1" stop-color="#4d8977"/>
  </linearGradient>
  <linearGradient id="bamboo" x1="0" y1="0" x2="1" y2="1">
    <stop offset="0" stop-color="#d7bd7a"/><stop offset=".5" stop-color="#a67b3f"/><stop offset="1" stop-color="#78512d"/>
  </linearGradient>
  <linearGradient id="peach" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#fde0d2"/><stop offset=".55" stop-color="{PINK}"/><stop offset="1" stop-color="#e68f86"/>
  </linearGradient>
  <linearGradient id="lantern" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#f8b37b"/><stop offset=".55" stop-color="#e16648"/><stop offset="1" stop-color="#a73c35"/>
  </linearGradient>
  <radialGradient id="glow"><stop offset="0" stop-color="#fff8ca" stop-opacity=".9"/><stop offset="1" stop-color="#fff8ca" stop-opacity="0"/></radialGradient>
  <filter id="softshadow" x="-30%" y="-30%" width="160%" height="160%">
    <feDropShadow dx="0" dy="2" stdDeviation="2.5" flood-color="#34544d" flood-opacity=".28"/>
  </filter>
  <filter id="blur6"><feGaussianBlur stdDeviation="6"/></filter>
</defs>
"""

def svg(body: str, w: int = 128, h: int = 128) -> str:
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{DEFS}{body}</svg>'

def petals(cx, cy, n=5, r=8, color="#f8eef2", stroke="#c89b9f"):
    out=[]
    for i in range(n):
        a=2*math.pi*i/n-math.pi/2
        x=cx+math.cos(a)*r*.62; y=cy+math.sin(a)*r*.62
        out.append(f'<ellipse cx="{x:.1f}" cy="{y:.1f}" rx="{r*.55:.1f}" ry="{r*.78:.1f}" fill="{color}" stroke="{stroke}" stroke-width="1.4" transform="rotate({math.degrees(a)+90:.1f} {x:.1f} {y:.1f})"/>')
    out.append(f'<circle cx="{cx}" cy="{cy}" r="{r*.28:.1f}" fill="{GOLD_L}" stroke="{GOLD_D}" stroke-width="1"/>')
    return "".join(out)

def icon_coin():
    b=f'''<ellipse cx="64" cy="104" rx="28" ry="5" fill="#57766e" opacity=".16"/>
    <circle cx="64" cy="55" r="43" fill="url(#gold)" stroke="{INK}" stroke-width="4"/>
    <circle cx="64" cy="55" r="34" fill="none" stroke="#fff3bd" stroke-width="3" opacity=".9"/>
    <circle cx="64" cy="55" r="28" fill="none" stroke="{GOLD_D}" stroke-width="2" stroke-dasharray="2 4"/>
    <rect x="53" y="44" width="22" height="22" rx="2" fill="{CREAM}" stroke="{INK}" stroke-width="3"/>
    <path d="M64 98v12M54 108l10-6 10 6" fill="none" stroke="{RED}" stroke-width="5" stroke-linecap="round"/>
    <path d="M64 16l3 7 7 1-5 5 1 7-6-3-6 3 1-7-5-5 7-1z" fill="{CREAM}" opacity=".8"/>'''
    return svg(b)

def icon_gourd():
    b=f'''<ellipse cx="64" cy="110" rx="22" ry="5" fill="#57766e" opacity=".15"/>
    <path d="M64 18c-5 0-8 5-5 10-2 9-17 10-20 23-3 12 6 19 10 24-4 4-8 10-7 18 2 13 13 21 23 21s22-8 23-21c1-8-3-14-7-18 4-5 13-12 10-24-3-13-18-14-20-23 3-5 0-10-7-10z" fill="url(#gold)" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M64 57c-13 0-18 11-14 20 3 8 9 8 14 13 5-5 11-5 14-13 4-9-1-20-14-20z" fill="none" stroke="#fff1b7" stroke-width="2" opacity=".8"/>
    <path d="M64 18c1-7 8-11 14-9-1 7-7 11-14 9z" fill="{JADE}" stroke="{DEEP}" stroke-width="2"/>
    <path d="M54 26c-10-6-19-1-20 7 8 3 16 1 20-7z" fill="{JADE}" stroke="{DEEP}" stroke-width="2"/>
    <path d="M62 74l-9 10 10 10" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>
    <circle cx="49" cy="44" r="5" fill="#fff4bf" opacity=".7"/>'''
    return svg(b)

def icon_peach():
    b=f'''<ellipse cx="64" cy="107" rx="31" ry="5" fill="#57766e" opacity=".14"/>
    <path d="M34 70c-2-25 14-49 34-49 9 0 12 8 7 16 12-6 24 2 24 18 0 25-17 44-38 47-20 3-34-9-27-32z" fill="url(#peach)" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M66 55c-11 5-19 17-21 31" fill="none" stroke="#fff1e6" stroke-width="3" stroke-linecap="round" opacity=".9"/>
    <path d="M72 34c7-14 20-16 29-10-6 12-18 18-29 10z" fill="{JADE}" stroke="{DEEP}" stroke-width="3"/>
    <path d="M74 35c5-9 13-13 20-14" fill="none" stroke="#c9ebcf" stroke-width="2" stroke-linecap="round"/>
    <path d="M39 87c13 9 35 10 51 0" fill="none" stroke="#c66262" stroke-width="2" opacity=".45"/>'''
    return svg(b)

def icon_pomegranate():
    b=f'''<ellipse cx="64" cy="108" rx="31" ry="5" fill="#57766e" opacity=".14"/>
    <path d="M64 31c-16 0-31 10-34 28-4 23 11 38 34 38s38-15 34-38c-3-18-18-28-34-28z" fill="url(#red)" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M53 31l4-16 7 10 7-10 4 16z" fill="{RED_L}" stroke="{INK}" stroke-width="3"/>
    <path d="M61 36c-4-9-2-15 3-18 4 5 3 12-3 18z" fill="{JADE}" stroke="{DEEP}" stroke-width="2"/>
    <path d="M40 58c3-11 12-18 23-19" fill="none" stroke="#ffd2c8" stroke-width="3" stroke-linecap="round" opacity=".8"/>
    <g fill="#ffd7b4" stroke="{GOLD_D}" stroke-width="1">
      <circle cx="49" cy="74" r="3"/><circle cx="60" cy="69" r="3"/><circle cx="72" cy="73" r="3"/>
      <circle cx="55" cy="84" r="3"/><circle cx="67" cy="85" r="3"/><circle cx="79" cy="83" r="3"/>
    </g>'''
    return svg(b)

def icon_necklace():
    b=f'''<path d="M27 31c7 33 16 54 37 54s30-21 37-54" fill="none" stroke="{GOLD_D}" stroke-width="7" stroke-linecap="round"/>
    <path d="M27 31c7 33 16 54 37 54s30-21 37-54" fill="none" stroke="{GOLD_L}" stroke-width="3" stroke-linecap="round" stroke-dasharray="2 7"/>
    <g>
      <circle cx="34" cy="48" r="7" fill="url(#jade)" stroke="{DEEP}" stroke-width="2"/>
      <circle cx="43" cy="66" r="6" fill="{CREAM}" stroke="{GOLD_D}" stroke-width="2"/>
      <circle cx="53" cy="80" r="7" fill="url(#jade)" stroke="{DEEP}" stroke-width="2"/>
      <circle cx="64" cy="88" r="9" fill="{CREAM}" stroke="{GOLD_D}" stroke-width="2"/>
      <circle cx="76" cy="81" r="7" fill="url(#jade)" stroke="{DEEP}" stroke-width="2"/>
      <circle cx="86" cy="66" r="6" fill="{CREAM}" stroke="{GOLD_D}" stroke-width="2"/>
      <circle cx="94" cy="48" r="7" fill="url(#jade)" stroke="{DEEP}" stroke-width="2"/>
    </g>
    {petals(64,88,5,9,'#fff5e9','#b8888d')}
    <path d="M64 97v14M55 111l9-7 9 7" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>'''
    return svg(b)

def icon_knot():
    b=f'''<ellipse cx="64" cy="111" rx="24" ry="5" fill="#57766e" opacity=".13"/>
    <path d="M64 19v13M64 96v13" stroke="{GOLD_D}" stroke-width="5" stroke-linecap="round"/>
    <path d="M35 39l29-14 29 14v42L64 94 35 81z" fill="none" stroke="{RED}" stroke-width="10" stroke-linejoin="round"/>
    <path d="M43 47l21-9 21 9v27L64 83 43 74z" fill="none" stroke="#e98777" stroke-width="3" stroke-linejoin="round"/>
    <path d="M35 39l29 25 29-25M35 81l29-25 29 25M64 25v50" fill="none" stroke="{RED}" stroke-width="4"/>
    <circle cx="64" cy="64" r="11" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="2"/>
    <circle cx="64" cy="64" r="4" fill="{RED}"/>
    <path d="M50 94l-7 17M78 94l7 17M57 91l-3 20M71 91l3 20" stroke="{RED}" stroke-width="3" stroke-linecap="round"/>'''
    return svg(b)

def icon_jade():
    b=f'''<ellipse cx="64" cy="110" rx="27" ry="5" fill="#57766e" opacity=".14"/>
    <circle cx="64" cy="57" r="39" fill="url(#jade)" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <circle cx="64" cy="57" r="13" fill="{CREAM}" stroke="{DEEP}" stroke-width="3"/>
    <path d="M35 47c9 2 14 7 17 14M93 47c-9 2-14 7-17 14M39 76c8-2 15-6 20-11M89 76c-8-2-15-6-20-11" fill="none" stroke="#d8f1dc" stroke-width="2.5" stroke-linecap="round"/>
    <path d="M64 96v10" stroke="{GOLD_D}" stroke-width="5"/>
    <path d="M56 106l8 8 8-8" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>
    <path d="M64 111v10" stroke="{RED}" stroke-width="3"/>'''
    return svg(b)

def icon_brush():
    b=f'''<g transform="rotate(34 64 64)">
    <rect x="58" y="29" width="12" height="57" rx="6" fill="url(#bamboo)" stroke="{INK}" stroke-width="3"/>
    <rect x="56" y="21" width="16" height="12" rx="3" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="2"/>
    <path d="M58 84h12l-2 11c-1 8-3 13-4 13s-3-5-4-13z" fill="{DEEP}" stroke="{INK}" stroke-width="3"/>
    <path d="M60 88h8" stroke="#bfe1d3" stroke-width="2"/>
    <path d="M52 37l6 7M76 37l-6 7" stroke="{RED}" stroke-width="2.5" stroke-linecap="round"/>
    </g>
    <circle cx="95" cy="101" r="4" fill="{DEEP}" opacity=".8"/>'''
    return svg(b)

def icon_guqin():
    b=f'''<g transform="rotate(-22 64 64)">
    <path d="M18 48c0-8 5-12 12-12h70c8 0 12 5 12 13v21c0 9-5 15-13 15H30c-8 0-12-6-12-14z" fill="#7b5b3e" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M23 48h82v8H23z" fill="#a47a4d"/>
    <path d="M25 64h78M25 71h78M25 78h78M25 85h78" stroke="#f4d690" stroke-width="1.6" opacity=".9"/>
    <path d="M36 43v43M47 43v43M58 43v43M70 43v43M82 43v43M94 43v43" stroke="#4d3829" stroke-width="1" opacity=".6"/>
    <circle cx="36" cy="43" r="2.3" fill="{GOLD_L}"/><circle cx="58" cy="43" r="2.3" fill="{GOLD_L}"/><circle cx="82" cy="43" r="2.3" fill="{GOLD_L}"/>
    <path d="M22 82c14-5 20 5 30 0" fill="none" stroke="#c9a26e" stroke-width="2"/>
    </g>'''
    return svg(b)

def icon_xiao():
    b=f'''<g transform="rotate(10 64 64)">
    <rect x="54" y="15" width="18" height="94" rx="8" fill="url(#bamboo)" stroke="{INK}" stroke-width="3"/>
    <path d="M54 33h18M54 62h18M54 90h18" stroke="#654725" stroke-width="2" opacity=".7"/>
    <circle cx="63" cy="45" r="2.5" fill="#4e3925"/><circle cx="63" cy="53" r="2.5" fill="#4e3925"/>
    <circle cx="63" cy="72" r="2.5" fill="#4e3925"/><circle cx="63" cy="79" r="2.5" fill="#4e3925"/>
    <path d="M74 21c8 0 13 4 13 10" fill="none" stroke="{GOLD}" stroke-width="2"/>
    </g>
    <path d="M78 88c12 6 16 15 11 25" fill="none" stroke="{RED}" stroke-width="3" stroke-linecap="round"/>
    <path d="M86 112l-5 7M91 111l-2 8" stroke="{RED}" stroke-width="2"/>'''
    return svg(b)

def icon_dizi():
    b=f'''<g transform="rotate(-28 64 64)">
    <rect x="20" y="51" width="88" height="18" rx="8" fill="url(#bamboo)" stroke="{INK}" stroke-width="3"/>
    <path d="M36 51v18M60 51v18M82 51v18M102 51v18" stroke="#654725" stroke-width="2" opacity=".7"/>
    <circle cx="48" cy="60" r="2.4" fill="#4e3925"/><circle cx="57" cy="60" r="2.4" fill="#4e3925"/>
    <circle cx="70" cy="60" r="2.4" fill="#4e3925"/><circle cx="91" cy="60" r="2.4" fill="#4e3925"/>
    <path d="M105 55c8 1 11 5 9 10" fill="none" stroke="{GOLD}" stroke-width="2"/>
    </g>
    <path d="M32 36c-11 6-13 15-8 24" fill="none" stroke="{RED}" stroke-width="3"/>
    <path d="M20 63l-4 10M27 65l-1 10" stroke="{RED}" stroke-width="2"/>'''
    return svg(b)

def icon_sachet():
    b=f'''<ellipse cx="64" cy="108" rx="25" ry="5" fill="#57766e" opacity=".14"/>
    <path d="M42 34h44l-7 20c13 8 20 22 19 36-2 17-15 27-34 27S32 107 30 90c-1-14 6-28 19-36z" fill="{BLUE}" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M43 35c5 10 37 10 42 0" fill="none" stroke="{GOLD_D}" stroke-width="4"/>
    <path d="M55 34c-8-10-11-18-7-25 7 3 11 11 11 23M73 34c8-10 11-18 7-25-7 3-11 11-11 23" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>
    {petals(64,70,6,15,'#f9e9c9','#c58939')}
    <path d="M64 87v13" stroke="{GOLD_D}" stroke-width="3"/>
    <path d="M55 99l9 7 9-7" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>
    <path d="M64 104v11" stroke="{RED}" stroke-width="2.5"/>'''
    return svg(b)

def icon_rabbit_lantern():
    b=f'''<circle cx="64" cy="65" r="48" fill="url(#glow)"/>
    <ellipse cx="64" cy="99" rx="27" ry="7" fill="#57766e" opacity=".15"/>
    <path d="M54 42C45 17 40 13 34 18c-5 5-3 22 7 34M74 42c9-25 14-29 20-24 5 5 3 22-7 34" fill="{CREAM}" stroke="{INK}" stroke-width="3"/>
    <path d="M50 43c-5-15-7-19-12-17-3 2 0 12 7 23M78 43c5-15 7-19 12-17 3 2 0 12-7 23" fill="{PINK}" stroke="#bd7f7c" stroke-width="2"/>
    <circle cx="64" cy="58" r="29" fill="{CREAM}" stroke="{INK}" stroke-width="3" filter="url(#softshadow)"/>
    <path d="M44 58c5-7 12-7 17-1M87 58c-5-7-12-7-17-1" fill="none" stroke="{INK}" stroke-width="2.5" stroke-linecap="round"/>
    <circle cx="52" cy="63" r="5" fill="{RED}" stroke="{INK}" stroke-width="1.5"/><circle cx="76" cy="63" r="5" fill="{RED}" stroke="{INK}" stroke-width="1.5"/>
    <path d="M60 69q4-4 8 0-4 5-8 0z" fill="{PINK}" stroke="{RED}" stroke-width="1.5"/>
    <ellipse cx="64" cy="87" rx="24" ry="16" fill="url(#red)" stroke="{INK}" stroke-width="3"/>
    <path d="M48 84q16-11 32 0M50 91q14-9 28 0" fill="none" stroke="{GOLD_L}" stroke-width="2"/>
    <path d="M64 103v8M57 111h14" stroke="{GOLD_D}" stroke-width="3" stroke-linecap="round"/>'''
    return svg(b)

def icon_koi():
    b=f'''<path d="M20 73c12-24 31-34 49-29 12 4 20 14 24 27 7-4 13-9 18-17 7 8 10 17 9 25-1 7-6 14-16 20 7 5 12 11 15 18-10 1-20-1-28-6-10 12-24 19-41 16-21-4-34-23-30-54z" fill="#fff4df" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M27 70c14-18 30-24 43-19 10 4 16 12 19 23-7 6-12 14-14 24-17 10-34 8-48-28z" fill="#ef8b57" opacity=".95"/>
    <path d="M46 56c12 6 21 15 23 28M61 50c15 9 20 20 18 34M34 82c10-2 17-7 21-13" fill="none" stroke="#fff1d8" stroke-width="2.5" opacity=".9"/>
    <path d="M82 72c8-4 14-1 17 5-6 5-12 5-17-5z" fill="{GOLD_L}" stroke="{GOLD_D}" stroke-width="2"/>
    <circle cx="90" cy="73" r="2.5" fill="{INK}"/>
    <path d="M45 80c-5 9-2 15 6 17M65 83c-3 8 0 13 7 15" fill="none" stroke="{INK}" stroke-width="2.5" stroke-linecap="round"/>
    <path d="M112 56c-3 8-2 14 4 20M115 79c-5 4-8 9-8 15" fill="none" stroke="{RED}" stroke-width="2.5"/>
    <circle cx="41" cy="60" r="5" fill="#d65c42" opacity=".7"/><circle cx="47" cy="69" r="3" fill="#d65c42" opacity=".7"/>'''
    return svg(b)

def icon_lantern():
    b=f'''<circle cx="64" cy="58" r="50" fill="url(#glow)"/>
    <path d="M64 17v11" stroke="{GOLD_D}" stroke-width="3"/>
    <path d="M42 32h44l-7 10H49z" fill="{GOLD_L}" stroke="{GOLD_D}" stroke-width="2"/>
    <path d="M41 42h46l9 28-10 28H42l-10-28z" fill="url(#lantern)" stroke="{INK}" stroke-width="3" filter="url(#softshadow)"/>
    <path d="M48 48c11-8 22-8 33 0M46 58h37M47 88h35" fill="none" stroke="{GOLD_L}" stroke-width="2" opacity=".9"/>
    <path d="M64 65c-7 5-8 15 0 20 8-5 7-15 0-20z" fill="#fff2b6"/>
    <path d="M45 98h38l-5 8H50z" fill="{GOLD_L}" stroke="{GOLD_D}" stroke-width="2"/>
    <path d="M64 106v10M56 115l8-6 8 6" fill="none" stroke="{RED}" stroke-width="3" stroke-linecap="round"/>'''
    return svg(b)

def icon_cloud():
    body=f'''<path d="M24 60c-11-1-18-9-17-19 1-12 11-19 23-17 4-13 16-20 29-16 8 2 13 7 16 14 6-3 14-2 19 4 6 7 5 18-2 23 6 2 10 7 10 14 0 10-9 17-20 17H31c-15 0-23-9-20-20 3-8 11-11 19-11z" fill="#465a5a" stroke="#263b3b" stroke-width="4" filter="url(#softshadow)"/>
    <path d="M20 41c8-10 20-12 31-8M44 23c8-6 20-5 26 4M82 42c8-3 16 1 18 8" fill="none" stroke="#899b98" stroke-width="3" stroke-linecap="round" opacity=".7"/>
    <path d="M53 74l-8 13 10 2-10 17M80 72l8 13-9 4 9 16" fill="none" stroke="{GOLD_L}" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>
    <circle cx="96" cy="38" r="2.5" fill="#dbe2cf"/><circle cx="28" cy="72" r="2" fill="#dbe2cf"/>'''
    return svg(body)

def icon_lightning():
    body=f'''<circle cx="64" cy="64" r="52" fill="url(#glow)"/>
    <path d="M72 9L30 69h25l-8 50 48-67H68z" fill="#fff7be" stroke="{GOLD_D}" stroke-width="4" stroke-linejoin="round" filter="url(#softshadow)"/>
    <path d="M68 17L40 63h23l-4 35 30-46H65z" fill="#fff" opacity=".9"/>'''
    return svg(body, 128, 128)

def icon_tray():
    body=f'''<ellipse cx="90" cy="69" rx="66" ry="12" fill="#345c55" opacity=".18"/>
    <path d="M18 52c20 7 45 10 72 10s52-3 72-10c-8 27-30 40-72 40S26 79 18 52z" fill="#e8e2cd" stroke="{INK}" stroke-width="3"/>
    <path d="M22 52c24 8 49 11 68 11s44-3 68-11" fill="none" stroke="{GOLD_L}" stroke-width="5"/>
    <path d="M28 59c22 7 42 9 62 9s40-2 62-9" fill="none" stroke="{TEAL}" stroke-width="2"/>
    <path d="M32 68c18 5 37 7 58 7s40-2 58-7" fill="none" stroke="#c9b98f" stroke-width="2"/>
    <path d="M14 53c-9-9-6-21 6-24 8-2 15 4 14 13M166 53c9-9 6-21-6-24-8-2-15 4-14 13" fill="none" stroke="{TEAL}" stroke-width="4" stroke-linecap="round"/>
    <path d="M17 73c5 8 8 15 6 23M163 73c-5 8-8 15-6 23" stroke="{RED}" stroke-width="3" stroke-linecap="round"/>'''
    return svg(body, 180, 88)


def icon_ingot():
    b=f'''<ellipse cx="64" cy="105" rx="35" ry="6" fill="#57766e" opacity=".15"/>
    <path d="M24 58c3-13 18-24 40-24s37 11 40 24l-8 25c-8 10-19 15-32 15s-24-5-32-15z" fill="url(#gold)" stroke="{INK}" stroke-width="4" filter="url(#softshadow)"/>
    <ellipse cx="64" cy="55" rx="38" ry="15" fill="#f8df94" stroke="{INK}" stroke-width="4"/>
    <path d="M42 51c11-7 33-7 44 0-9 8-35 8-44 0z" fill="#fff4c7" opacity=".9"/>
    <path d="M34 73c14 7 46 7 60 0M40 85c10 5 38 5 48 0" fill="none" stroke="#fff0ae" stroke-width="2.5" stroke-linecap="round"/>
    <path d="M64 18l3 8 7 1-5 5 1 7-6-3-6 3 1-7-5-5 7-1z" fill="#fff8d4" opacity=".9"/>'''
    return svg(b,128,128)

def icon_ruyi():
    b=f'''<g filter="url(#softshadow)">
    <path d="M24 77c12-17 32-23 54-17l18-19c8-9 20-4 20 6 0 7-5 12-12 12l-19-1-8 20c-8 18-28 25-45 16-10-5-15-10-8-17z" fill="url(#jade)" stroke="{INK}" stroke-width="4"/>
    <path d="M109 47c4 3 5 7 3 11-4-1-7-4-8-8" fill="#d9f1df" stroke="{DEEP}" stroke-width="2"/>
    <path d="M29 82c12 10 30 8 39-3M90 57c5-4 11-5 17-2" fill="none" stroke="#e0f4e4" stroke-width="2.5" stroke-linecap="round"/>
    </g>
    <path d="M64 105v9M55 109l9 8 9-8" fill="none" stroke="{RED}" stroke-width="4" stroke-linecap="round"/>
    <path d="M64 117v7" stroke="{RED}" stroke-width="2.5"/>'''
    return svg(b,128,128)

def bunny():
    b=f'''<ellipse cx="64" cy="113" rx="30" ry="6" fill="#345c55" opacity=".14"/>
    <path d="M46 59C37 32 30 23 22 29c-7 6-1 27 13 42M78 58c8-27 15-35 23-29 7 6 1 27-13 41" fill="#fffaf1" stroke="{INK}" stroke-width="4"/>
    <path d="M44 56c-5-17-9-23-14-20-4 3 1 15 9 28M80 55c5-17 9-23 14-20 4 3-1 15-9 28" fill="#f6c4bf" stroke="#c68888" stroke-width="2"/>
    <ellipse cx="62" cy="77" rx="29" ry="31" fill="#fffaf1" stroke="{INK}" stroke-width="4"/>
    <path d="M42 75c5-8 12-8 17-2M83 75c-5-8-12-8-17-2" fill="none" stroke="{INK}" stroke-width="2.5" stroke-linecap="round"/>
    <circle cx="50" cy="83" r="5" fill="{RED}" stroke="{INK}" stroke-width="1.5"/><circle cx="75" cy="83" r="5" fill="{RED}" stroke="{INK}" stroke-width="1.5"/>
    <path d="M58 88q5-4 10 0-5 5-10 0z" fill="{PINK}" stroke="{RED}" stroke-width="1.5"/>
    <path d="M34 96c11 10 46 10 57 0" fill="none" stroke="{TEAL}" stroke-width="4"/>
    <circle cx="63" cy="107" r="7" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="2"/>
    <path d="M63 114v8M56 120l7 6 7-6" fill="none" stroke="{RED}" stroke-width="3" stroke-linecap="round"/>'''
    return svg(b,128,128)

def avatar():
    b=f'''<circle cx="64" cy="64" r="61" fill="#e7eee4"/>
    <path d="M18 120c7-24 24-38 46-38s39 14 46 38z" fill="#f8f4e8" stroke="{INK}" stroke-width="2"/>
    <path d="M32 60c0-29 14-45 33-45 23 0 37 17 36 46-10-8-17-19-19-33-9 12-23 18-42 16-1 6-3 11-8 16z" fill="#302a28" stroke="{INK}" stroke-width="3"/>
    <path d="M34 45c-7 13-8 31-5 49M94 44c7 13 8 31 5 50" fill="none" stroke="#302a28" stroke-width="8" stroke-linecap="round"/>
    <ellipse cx="64" cy="66" rx="28" ry="31" fill="#f8ddc4" stroke="{INK}" stroke-width="2.5"/>
    <path d="M47 63q5-6 10 0M72 63q5-6 10 0" fill="none" stroke="#3b302b" stroke-width="2.5" stroke-linecap="round"/>
    <ellipse cx="53" cy="70" rx="5" ry="7" fill="#483631"/><ellipse cx="76" cy="70" rx="5" ry="7" fill="#483631"/>
    <circle cx="54.5" cy="67" r="1.5" fill="#fff"/><circle cx="77.5" cy="67" r="1.5" fill="#fff"/>
    <ellipse cx="43" cy="79" rx="6" ry="3" fill="#eaa59f" opacity=".55"/><ellipse cx="86" cy="79" rx="6" ry="3" fill="#eaa59f" opacity=".55"/>
    <path d="M61 80q4 3 8 0" fill="none" stroke="#b8615d" stroke-width="2"/>
    {petals(37,37,5,6,'#fff8ef','#cd9798')}
    {petals(91,35,5,6,'#fff8ef','#cd9798')}'''
    return svg(b,128,128)

def floral_corner():
    b=f'''<g opacity=".95">
    <path d="M4 113C25 107 37 89 43 64" fill="none" stroke="#5f7e70" stroke-width="3"/>
    <path d="M28 98c-13 3-21 0-25-8 9-7 19-5 25 8zM40 78c-13 3-21 0-24-9 9-7 19-4 24 9zM48 58c-11 3-18 0-21-8 8-6 17-4 21 8z" fill="#94b6a3" stroke="#58776b" stroke-width="1.5"/>
    {petals(31,91,5,11,'#fff7f0','#c58a8e')}
    {petals(49,64,5,12,'#fff7f0','#c58a8e')}
    {petals(18,73,5,9,'#fff7f0','#c58a8e')}
    <path d="M27 114c-4 10-11 15-22 17M40 99c-1 9-5 16-12 21" fill="none" stroke="#6a897b" stroke-width="2" opacity=".7"/>
    </g>'''
    return svg(b,100,140)

def lantern_string():
    b=f'''<path d="M2 18c32 12 61 19 94 20" fill="none" stroke="#56776e" stroke-width="2.5"/>
    <g>
      <path d="M16 26v10M42 34v10M70 39v10" stroke="#8b6a3e" stroke-width="2"/>
      <g transform="translate(7 27)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(33 35)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(61 40)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
    </g>'''
    return svg(b,128,72)

def butterfly():
    b=f'''<g stroke="{DEEP}" stroke-width="2">
    <path d="M60 65C31 36 10 51 25 78c9 15 25 10 35-3z" fill="#8ac4b7" opacity=".9"/>
    <path d="M68 65c29-29 50-14 35 13-9 15-25 10-35-3z" fill="#a6d3c3" opacity=".9"/>
    <path d="M61 70C39 72 27 87 37 102c9 12 22 4 27-16z" fill="#79ad9f"/>
    <path d="M67 70c22 2 34 17 24 32-9 12-22 4-27-16z" fill="#94c4b4"/>
    <path d="M64 51v68" fill="none" stroke="{INK}" stroke-width="3" stroke-linecap="round"/>
    <path d="M55 42c-7-9-4-17 5-18M73 42c7-9 4-17-5-18" fill="none" stroke="{INK}" stroke-width="2" stroke-linecap="round"/>
    </g>'''
    return svg(b,128,128)



def bg_ink():
    body=f"""<rect width="180" height="180" fill="#f5efe0"/>
    <ellipse cx="27" cy="33" rx="72" ry="63" fill="#d9e7dc" opacity=".62"/>
    <ellipse cx="158" cy="31" rx="62" ry="57" fill="#e7efe5" opacity=".76"/>
    <ellipse cx="152" cy="133" rx="80" ry="63" fill="#cddfd5" opacity=".48"/>
    <ellipse cx="26" cy="140" rx="61" ry="51" fill="#e8dfc9" opacity=".6"/>
    <path d="M0 140c30-12 48-10 74 4 25 13 62 10 106-9v45H0z" fill="#a9c2b4" opacity=".34"/>
    <path d="M0 157c29-16 51-15 76-3 29 14 67 11 104-10v36H0z" fill="#789d92" opacity=".22"/>
    <path d="M95 139c13-20 20-19 29 0M111 144c7-14 12-14 19 0" fill="none" stroke="#6b948a" stroke-width="2" opacity=".24"/>
    <g opacity=".34" stroke="#5f847b" fill="none" stroke-width="1.4">
      <path d="M126 7l24 12 24-12M133 19h34v33h-34zM139 26h22M139 36h22M126 52h49M121 58h59"/>
      <path d="M135 52V39M151 52V33M166 52V39"/>
      <path d="M0 33l25-15 25 15M5 38h40v24H5zM12 44h26M12 55h26"/>
      <path d="M-5 62h52M10 38v24M29 37v25"/>
    </g>
    <g opacity=".72">
      <path d="M0 24c20 8 37 15 58 21" fill="none" stroke="#56776e" stroke-width="1.6"/>
      <path d="M180 28c-17 9-35 16-57 22" fill="none" stroke="#56776e" stroke-width="1.6"/>
      <g transform="translate(12 31) scale(.55)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(35 45) scale(.44)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(130 48) scale(.48)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
    </g>
    <g opacity=".74" stroke="#4e7469" stroke-width="1.2">
      <path d="M-14 160c16-14 34-13 47 0-15 11-32 11-47 0zM18 172c19-13 38-10 49 3-17 11-36 9-49-3z" fill="#6d988a"/>
      <path d="M143 157c20-13 39-8 49 5-18 10-36 8-49-5z" fill="#719c8f"/>
      {petals(16,143,6,11,'#fff5f2','#cf8d94')}
      {petals(158,141,6,10,'#fff5f2','#cf8d94')}
    </g>
    <g opacity=".52">
      <g transform="translate(108 74) scale(.32)"><path d="M64 65C31 36 10 51 25 78c9 15 25 10 35-3z" fill="#8ac4b7"/><path d="M68 65c29-29 50-14 35 13-9 15-25 10-35-3z" fill="#a6d3c3"/><path d="M64 51v68" stroke="{INK}" stroke-width="3"/></g>
      <g transform="translate(73 128) scale(.25)"><path d="M64 65C31 36 10 51 25 78c9 15 25 10 35-3z" fill="#8ac4b7"/><path d="M68 65c29-29 50-14 35 13-9 15-25 10-35-3z" fill="#a6d3c3"/><path d="M64 51v68" stroke="{INK}" stroke-width="3"/></g>
    </g>
    <g opacity=".2" fill="#fffaf0">
      <path d="M7 62c9-11 26-10 32 0 10-5 20 2 18 11H8c-9 0-8-8-1-11z"/>
      <path d="M139 84c12-14 31-12 37 0 10-4 19 3 17 11h-51c-10 0-10-8-3-11z"/>
    </g>
    <g opacity=".72">
      <path d="M-4 24c20 4 34 17 47 38" fill="none" stroke="#6a5546" stroke-width="2"/>
      <path d="M8 26c8 0 12 4 13 10M20 31c7-1 12 2 14 8M31 40c8-2 13 1 16 7" fill="none" stroke="#6a5546" stroke-width="1.5"/>
      {petals(8,26,5,5,'#fff9f1','#c99196')}
      {petals(33,45,5,5,'#fff9f1','#c99196')}
      {petals(49,58,5,4,'#fff9f1','#c99196')}
    </g>
    <g fill="#fffaf0" opacity=".7">
      <circle cx="56" cy="24" r="1.2"/><circle cx="119" cy="52" r="1"/><circle cx="71" cy="145" r="1"/>
      <circle cx="160" cy="75" r="1.1"/><circle cx="26" cy="101" r="1"/>
    </g>
    <g fill="url(#gold)" opacity=".6">
      <path d="M86 13l2 4 4 .6-3 3 .8 4-3.8-2-3.8 2 .8-4-3-3 4-.6z"/>
      <path d="M155 158l1.5 3 3 .5-2.2 2.2.5 3-2.8-1.5-2.8 1.5.5-3-2.2-2.2 3-.5z"/>
    </g>"""
    return svg(body, 180, 180)

def bg_wish():
    body=f"""<defs>
      <linearGradient id="day" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#d9ece3"/><stop offset=".55" stop-color="#eef1e3"/><stop offset="1" stop-color="#f8efdc"/></linearGradient>
      <linearGradient id="pond2" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#a9cbbd"/><stop offset="1" stop-color="#70998e"/></linearGradient>
    </defs>
    <rect width="180" height="180" fill="url(#day)"/>
    <ellipse cx="126" cy="29" rx="39" ry="31" fill="#fff8d8" opacity=".56"/>
    <g opacity=".3" fill="none" stroke="#668b80" stroke-width="1.3">
      <path d="M127 27l20 10 20-10M134 38h26v26h-26zM140 44h14M140 52h14M127 65h40"/>
      <path d="M0 53l19-11 19 11M5 58h29v19H5z"/>
    </g>
    <path d="M0 106c28-13 54-12 87 0 27 10 60 7 93-8v82H0z" fill="url(#pond2)"/>
    <path d="M0 118c30-8 52-5 79 5M99 122c27-5 52-3 79 5M24 148c22-7 43-5 58 6M103 156c24-9 47-7 68 2" fill="none" stroke="#d8eadf" stroke-width="1.4" opacity=".6"/>
    <g fill="#527c6d" stroke="#315d54" stroke-width="1">
      <path d="M-8 139c20-16 40-12 49 2-18 12-36 10-49-2zM109 132c21-14 39-9 48 4-18 11-35 9-48-4zM145 153c21-14 39-9 48 4-18 11-35 9-48-4z"/>
    </g>
    <g>
      {petals(18,132,6,11,'#fff6f3','#cf8d94')}
      {petals(162,150,6,10,'#fff6f3','#cf8d94')}
      {petals(138,121,6,8,'#fff6f3','#cf8d94')}
    </g>
    <g opacity=".86">
      <g transform="translate(158 30) scale(.48)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(25 45) scale(.62)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
      <g transform="translate(86 32) scale(.36)"><path d="M0 4h18l4 11-4 11H0L-4 15z" fill="url(#red)" stroke="{INK}" stroke-width="2"/><path d="M1 8h16M1 23h16" stroke="{GOLD_L}" stroke-width="2"/><path d="M9 26v8" stroke="{RED}" stroke-width="2"/></g>
    </g>
    <g opacity=".6">
      <g transform="translate(69 76) scale(.25)"><path d="M64 65C31 36 10 51 25 78c9 15 25 10 35-3z" fill="#8ac4b7"/><path d="M68 65c29-29 50-14 35 13-9 15-25 10-35-3z" fill="#a6d3c3"/><path d="M64 51v68" stroke="{INK}" stroke-width="3"/></g>
      <g transform="translate(137 79) scale(.22)"><path d="M64 65C31 36 10 51 25 78c9 15 25 10 35-3z" fill="#8ac4b7"/><path d="M68 65c29-29 50-14 35 13-9 15-25 10-35-3z" fill="#a6d3c3"/><path d="M64 51v68" stroke="{INK}" stroke-width="3"/></g>
    </g>
    <g fill="#fffaf0" opacity=".8">
      <circle cx="42" cy="21" r="1.2"/><circle cx="75" cy="49" r=".9"/><circle cx="125" cy="63" r="1"/>
    </g>"""
    return svg(body, 180, 180)

def hero():
    b=f'''<g filter="url(#softshadow)">
    <!-- long hair behind -->
    <path d="M53 42c-20 7-28 29-27 61 1 30 10 57 17 67h42c7-10 16-37 17-67 1-32-7-54-27-61z" fill="#2f2a29" stroke="{INK}" stroke-width="3"/>
    <path d="M50 100c-4 24-1 46 8 64M110 100c4 24 1 46-8 64" fill="none" stroke="#5d504a" stroke-width="2" opacity=".7"/>
    <!-- body -->
    <path d="M49 105c-16 8-27 25-31 47l-6 28h104l-6-28c-4-22-15-39-31-47z" fill="#f8f4e8" stroke="{INK}" stroke-width="3"/>
    <path d="M48 108l10 22h44l10-22" fill="none" stroke="{TEAL}" stroke-width="6"/>
    <path d="M64 129l-12 51M96 129l12 51M61 158c12 7 26 7 38 0" fill="none" stroke="{GOLD}" stroke-width="2.5"/>
    <path d="M54 139c-9 0-16 5-20 13M106 139c9 0 16 5 20 13" fill="none" stroke="{SAGE}" stroke-width="3"/>
    <!-- sleeves / raised arms -->
    <path d="M54 108c-16-10-26-28-33-52l13-10c15 17 25 29 38 37z" fill="#fbf7ed" stroke="{INK}" stroke-width="3"/>
    <path d="M106 108c16-10 26-28 33-52l-13-10c-15 17-25 29-38 37z" fill="#fbf7ed" stroke="{INK}" stroke-width="3"/>
    <path d="M25 54c8 4 13 9 17 15M135 54c-8 4-13 9-17 15" fill="none" stroke="{TEAL}" stroke-width="3"/>
    <!-- hands -->
    <path d="M28 48c-2-7 1-13 7-14 4 0 7 3 8 7l1 10z" fill="#f3d3b9" stroke="{INK}" stroke-width="2.5"/>
    <path d="M132 48c2-7-1-13-7-14-4 0-7 3-8 7l-1 10z" fill="#f3d3b9" stroke="{INK}" stroke-width="2.5"/>
    <!-- neck / face -->
    <path d="M71 91h18v17H71z" fill="#f2cfb4" stroke="{INK}" stroke-width="2"/>
    <path d="M48 49c0-20 13-33 32-33s32 13 32 33v25c0 20-14 34-32 34S48 94 48 74z" fill="#f8ddc4" stroke="{INK}" stroke-width="3"/>
    <!-- hair bangs -->
    <path d="M46 54c-3-21 10-40 35-40 23 0 38 16 37 40-9-7-15-16-18-27-9 10-20 15-35 15-5 7-11 11-19 12z" fill="#302a28" stroke="{INK}" stroke-width="3"/>
    <path d="M59 22c-7 9-11 17-12 28M83 18c2 9 7 17 15 24" fill="none" stroke="#5b504b" stroke-width="2"/>
    <!-- buns and ornaments -->
    <circle cx="49" cy="19" r="14" fill="#332d2b" stroke="{INK}" stroke-width="3"/>
    <circle cx="111" cy="19" r="14" fill="#332d2b" stroke="{INK}" stroke-width="3"/>
    <circle cx="49" cy="19" r="5" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="1.5"/>
    <circle cx="111" cy="19" r="5" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="1.5"/>
    <path d="M38 33c-8 10-10 21-8 33M122 33c8 10 10 21 8 33" fill="none" stroke="{TEAL}" stroke-width="3"/>
    {petals(35,40,5,6,'#fff8ef','#cd9798')}
    {petals(126,43,5,6,'#fff8ef','#cd9798')}
    <!-- face -->
    <path d="M60 70q8-8 16 0" fill="none" stroke="#3b302b" stroke-width="3" stroke-linecap="round"/>
    <path d="M84 70q8-8 16 0" fill="none" stroke="#3b302b" stroke-width="3" stroke-linecap="round"/>
    <ellipse cx="68" cy="77" rx="6" ry="8" fill="#483631"/><ellipse cx="92" cy="77" rx="6" ry="8" fill="#483631"/>
    <circle cx="70" cy="74" r="2" fill="#fff"/><circle cx="94" cy="74" r="2" fill="#fff"/>
    <ellipse cx="56" cy="88" rx="7" ry="3.5" fill="#eaa59f" opacity=".55"/>
    <ellipse cx="104" cy="88" rx="7" ry="3.5" fill="#eaa59f" opacity=".55"/>
    <path d="M76 91q4 3 8 0" fill="none" stroke="#b8615d" stroke-width="2.3" stroke-linecap="round"/>
    <!-- collar -->
    <path d="M48 108c9 8 20 13 32 19 12-6 23-11 32-19" fill="none" stroke="{TEAL}" stroke-width="5"/>
    <path d="M64 133l16 18 16-18" fill="none" stroke="{GOLD}" stroke-width="2.5"/>
    </g>'''
    return svg(b, 160, 180)

ASSETS = {
    "item_coin": icon_coin,
    "item_gourd": icon_gourd,
    "item_peach": icon_peach,
    "item_pomegranate": icon_pomegranate,
    "item_necklace": icon_necklace,
    "item_knot": icon_knot,
    "item_jade": icon_jade,
    "item_brush": icon_brush,
    "item_guqin": icon_guqin,
    "item_xiao": icon_xiao,
    "item_dizi": icon_dizi,
    "item_sachet": icon_sachet,
    "item_rabbit_lantern": icon_rabbit_lantern,
    "item_koi": icon_koi,
    "item_ingot": icon_ingot,
    "item_ruyi": icon_ruyi,
    "item_sky_lantern": icon_lantern,
    "bunny": bunny,
    "avatar": avatar,
    "floral_corner": floral_corner,
    "lantern_string": lantern_string,
    "butterfly": butterfly,
    "obstacle_cloud": icon_cloud,
    "fx_lightning": icon_lightning,
    "ui_tray": icon_tray,
    "bg_ink": bg_ink,
    "bg_wish": bg_wish,
    "hero": hero,
}

ICON_UI = {
    "icon_book": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M28 38c12-7 24-7 36 0v54c-12-7-24-7-36 0zM100 38c-12-7-24-7-36 0v54c12-7 24-7 36 0z" fill="#f9f3df" stroke="{INK}" stroke-width="3"/>
      <path d="M64 38v54M35 48c8-3 14-3 22 0M35 59c8-3 14-3 22 0M71 48c8-3 14-3 22 0M71 59c8-3 14-3 22 0" fill="none" stroke="{TEAL}" stroke-width="2"/>
      {petals(92,88,5,8,'#f8cdd0','#bd777b')}''',
    "icon_medal": f'''<path d="M40 14l18 34 12 20 12-20 18-34-14-4-16 25-16-25z" fill="{RED}" stroke="{INK}" stroke-width="3"/>
      <circle cx="64" cy="77" r="32" fill="url(#gold)" stroke="{INK}" stroke-width="4"/>
      {petals(64,77,6,18,'#fff5d9','#b77c2c')}''',
    "icon_help": f'''<path d="M31 20h52c9 0 14 5 14 14v61c0 9-5 14-14 14H31c-8 0-13-6-13-14V34c0-9 5-14 13-14z" fill="{CREAM}" stroke="{INK}" stroke-width="4"/>
      <path d="M31 29h51M26 78h66" stroke="{TEAL}" stroke-width="3" opacity=".7"/>
      <text x="64" y="72" text-anchor="middle" font-size="52" font-family="Songti SC,serif" fill="{DEEP}" font-weight="bold">?</text>''',
    "icon_pause": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <rect x="45" y="38" width="12" height="52" rx="5" fill="{DEEP}"/><rect x="71" y="38" width="12" height="52" rx="5" fill="{DEEP}"/>''',
    "icon_home": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M28 65l36-31 36 31" fill="none" stroke="{DEEP}" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>
      <path d="M38 61v34h52V61M55 95V72h18v23" fill="none" stroke="{DEEP}" stroke-width="6" stroke-linejoin="round"/>''',
    "icon_replay": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M92 48c-13-15-38-13-49 4-10 16-3 38 14 45" fill="none" stroke="{DEEP}" stroke-width="7" stroke-linecap="round"/>
      <path d="M92 30v22H70" fill="none" stroke="{DEEP}" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/>''',

    "icon_play": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M50 37l35 27-35 27z" fill="{DEEP}" stroke="{DEEP}" stroke-width="3" stroke-linejoin="round"/>''',
    "icon_close": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M43 43l42 42M85 43L43 85" stroke="{DEEP}" stroke-width="7" stroke-linecap="round"/>''',
    "icon_calendar": f'''<rect x="23" y="28" width="82" height="78" rx="12" fill="{CREAM}" stroke="{INK}" stroke-width="4"/>
      <path d="M23 48h82M42 18v22M86 18v22" stroke="{DEEP}" stroke-width="6" stroke-linecap="round"/>
      <text x="64" y="91" text-anchor="middle" font-size="35" font-family="Songti SC,serif" fill="{RED}" font-weight="bold">福</text>''',
    "icon_clock": f'''<circle cx="64" cy="64" r="47" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <circle cx="64" cy="64" r="34" fill="none" stroke="{TEAL}" stroke-width="3"/>
      <path d="M64 42v24l17 11" fill="none" stroke="{DEEP}" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/>
      <path d="M64 22v7M64 99v7M22 64h7M99 64h7" stroke="{GOLD_D}" stroke-width="3" stroke-linecap="round"/>''',
    "icon_back": f'''<circle cx="64" cy="64" r="48" fill="{CREAM}" stroke="{GOLD}" stroke-width="4"/>
      <path d="M79 39L50 64l29 25" fill="none" stroke="{DEEP}" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>''',
    "icon_gear": f'''<path d="M55 10h18l3 13 10 5 12-6 13 13-7 12 5 10 14 3v18l-14 3-5 10 7 12-13 13-12-6-10 5-3 14H55l-3-14-10-5-12 6-13-13 7-12-5-10-14-3V55l14-3 5-10-7-12 13-13 12 6 10-5z" fill="{CREAM}" stroke="{DEEP}" stroke-width="4"/>
      <circle cx="64" cy="64" r="18" fill="{PALE}" stroke="{TEAL}" stroke-width="4"/>''',
    "icon_flower_coin": f'''<circle cx="64" cy="64" r="48" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="3"/>
      {petals(64,64,6,25,'#fff7d8','#c18a35')}
      <circle cx="64" cy="64" r="10" fill="{RED}" stroke="{GOLD_L}" stroke-width="2"/>''',
    "icon_flower_reward": f'''{petals(64,64,8,31,'#fffaf1','#7ca398')}
      <circle cx="64" cy="64" r="13" fill="url(#gold)" stroke="{GOLD_D}" stroke-width="2"/>''',
    "icon_scroll_reward": f'''<path d="M34 26h58c8 0 14 6 14 14v58H39c-10 0-16-6-16-14v-44c0-8 4-14 11-14z" fill="{CREAM}" stroke="{INK}" stroke-width="4"/>
      <path d="M37 32h54M37 96h58M45 48h39M45 60h39M45 72h25" stroke="{TEAL}" stroke-width="3" stroke-linecap="round"/>
      <circle cx="94" cy="84" r="9" fill="{RED}" stroke="{GOLD_L}" stroke-width="2"/>''',
    "icon_trophy": f'''<path d="M42 18h44v24c0 18-9 29-22 32-13-3-22-14-22-32z" fill="url(#gold)" stroke="{INK}" stroke-width="4"/>
      <path d="M42 26H25c0 16 7 25 20 25M86 26h17c0 16-7 25-20 25" fill="none" stroke="{GOLD_D}" stroke-width="5"/>
      <path d="M64 74v18M48 104h32M54 92h20v12H54z" fill="{GOLD_L}" stroke="{GOLD_D}" stroke-width="3"/>''',
}
for k,v in ICON_UI.items():
    ASSETS[k]=lambda v=v: svg(v,128,128)

# Title is rendered with a system song typeface for a hand-brushed look.
def make_title():
    W,H=240,72
    im=Image.new("RGBA",(W,H),(0,0,0,0)); d=ImageDraw.Draw(im)
    font_path="/System/Library/Fonts/Supplemental/Songti.ttc"
    try:
        f=ImageFont.truetype(font_path,50,index=1)
    except Exception:
        f=ImageFont.truetype(font_path,50)
    text="接福纳财"
    # soft shadow and gold ink layers
    d.text((119,38), text, font=f, anchor="mm", fill=(52,70,62,80), stroke_width=3, stroke_fill=(244,217,140,70))
    d.text((118,35), text, font=f, anchor="mm", fill=(47,75,66,255), stroke_width=2, stroke_fill=(239,204,120,255))
    d.text((118,34), text, font=f, anchor="mm", fill=(75,105,92,180), stroke_width=1, stroke_fill=(252,235,174,220))
    # seal
    d.rounded_rectangle((216,13,235,42), radius=4, fill=(171,55,47,235), outline=(244,212,137,255), width=2)
    try:
        sf=ImageFont.truetype(font_path,11)
    except Exception:
        sf=ImageFont.load_default()
    d.multiline_text((225,27),"纳\n福",font=sf,fill=(255,244,218,255),anchor="mm",spacing=-1)
    im.save(PNG/"title_jie_fu_na_cai.png")
    return im


def make_banners():
    font_path="/System/Library/Fonts/Supplemental/Songti.ttc"
    def banner(name,text,size=34):
        W,H=210,52
        im=Image.new("RGBA",(W,H),(0,0,0,0)); d=ImageDraw.Draw(im)
        # ribbon tails
        d.polygon([(14,22),(3,12),(3,40),(14,30)], fill=(226,205,158,230), outline=(182,139,62,240))
        d.polygon([(196,22),(207,12),(207,40),(196,30)], fill=(226,205,158,230), outline=(182,139,62,240))
        # scroll banner
        d.rounded_rectangle((15,5,195,47), radius=12, fill=(255,248,226,246), outline=(211,164,72,255), width=2)
        d.line((32,12,178,12), fill=(246,222,159,255), width=2)
        d.line((32,40,178,40), fill=(246,222,159,255), width=2)
        for x in (24,186):
            d.ellipse((x-3,23,x+3,29), fill=(186,64,54,255), outline=(242,211,130,255), width=1)
        try:
            f=ImageFont.truetype(font_path,size,index=1)
        except Exception:
            f=ImageFont.truetype(font_path,size)
        d.text((105,27), text, font=f, anchor="mm", fill=(48,74,66,255), stroke_width=1, stroke_fill=(249,229,171,255))
        im.save(PNG/f"{name}.png")
    banner("banner_fuqi_manman","福气满满",28)
    banner("banner_chengjiu","成就达成",27)
    banner("banner_xifu_zailai","惜福再来",27)


def render_assets():
    SRC.mkdir(parents=True,exist_ok=True); PNG.mkdir(parents=True,exist_ok=True); OUT.mkdir(parents=True,exist_ok=True)
    for name, fn in ASSETS.items():
        s=fn()
        (SRC/f"{name}.svg").write_text(s,encoding="utf-8")
        # Render large then downsample for cleaner edges on the 360px display.
        if name.startswith("bg_"):
            target=(180,180); scale=3
        elif name == "hero":
            target=(160,180); scale=3
        elif name == "avatar":
            target=(64,64); scale=4
        elif name == "bunny":
            target=(64,82); scale=4
        elif name == "floral_corner":
            target=(90,126); scale=4
        elif name == "lantern_string":
            target=(128,72); scale=4
        elif name == "butterfly":
            target=(48,48); scale=4
        elif name == "ui_tray":
            target=(180,88); scale=3
        elif name == "obstacle_cloud":
            target=(110,70); scale=3
        else:
            target=(48,48) if name.startswith("item_") else (48,48)
            scale=4
        tmp=PNG/(name+"_large.png")
        cairosvg.svg2png(bytestring=s.encode(),write_to=str(tmp),output_width=target[0]*scale,output_height=target[1]*scale)
        im=Image.open(tmp).convert("RGBA")
        im=im.resize(target,Image.Resampling.LANCZOS)
        im.save(PNG/f"{name}.png")
        tmp.unlink()
    make_title()
    make_banners()
    print(f"rendered {len(ASSETS)+4} PNG assets")

def png_to_lvgl(name,path):
    im=Image.open(path).convert("RGBA")
    w,h=im.size
    data=bytearray()
    for r,g,b,a in im.getdata():
        if a==0:
            data += b"\0\0\0"
            continue
        c=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
        # This BSP uses CONFIG_LV_COLOR_16_SWAP=1: true-colour image
        # pixels are stored high byte first (RRRRRGGG then BBBBBGGG).
        data += bytes(((c>>8)&0xff,c&0xff,a))
    vals=[f"0x{x:02x}" for x in data]
    lines=[", ".join(vals[i:i+24]) for i in range(0,len(vals),24)]
    arr=",\n    ".join(lines)
    ident=f"img_{name}"
    return f'''const lv_img_dsc_t {ident} = {{
    .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,
    .header.always_zero = 0,
    .header.reserved = 0,
    .header.w = {w},
    .header.h = {h},
    .data_size = {len(data)},
    .data = (const uint8_t[]){{
    {arr}
    }},
}};

'''

def generate_c():
    names=sorted([p.stem for p in PNG.glob("*.png")])
    decls="\n".join(f"LV_IMG_DECLARE(img_{n});" for n in names)
    hdr=f'''/*
 * 接福纳财 · generated image assets
 * SPDX-License-Identifier: Apache-2.0
 * Generated by tools/gen_game_assets.py. Do not edit by hand.
 */
#pragma once
#include "lvgl.h"
{decls}
'''
    OUT_H.write_text(hdr,encoding="utf-8")
    src=f'''/*
 * 接福纳财 · generated LVGL image assets
 * SPDX-License-Identifier: Apache-2.0
 * Generated by tools/gen_game_assets.py. Do not edit by hand.
 */
#include "game_assets.h"

'''
    for n in names:
        src += png_to_lvgl(n,PNG/f"{n}.png")
    OUT_C.write_text(src,encoding="utf-8")
    print(f"wrote {OUT_H} and {OUT_C} ({OUT_C.stat().st_size/1024:.0f} KiB)")

if __name__ == "__main__":
    render_assets()
    generate_c()
