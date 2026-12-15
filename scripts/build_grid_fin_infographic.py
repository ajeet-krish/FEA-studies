#!/usr/bin/env python3
"""Build a 1600x1600 academic-style LinkedIn MP4 infographic for the Hypersonic Titanium Grid Fin.

Pairs the real-life grid fin photo side-by-side with the white-background Three.js
animation in Figure 1, and places the static 3-panel FEA contour plot underneath in Figure 2.
"""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

CANVAS_W = 1600
CANVAS_H = 1600

DEFAULT_VIDEO = (
    "/Users/ajeet/.gemini/antigravity/brain/22ac36ff-f452-4dce-8bc5-d9908f3a52ff/"
    ".user_uploaded/media_1797376507872_4846fcbf.mp4"
)
DEFAULT_PHOTO = (
    "/Users/ajeet/.gemini/antigravity/brain/22ac36ff-f452-4dce-8bc5-d9908f3a52ff/"
    ".user_uploaded/media_1797376127738_05f0126c.jpg"
)
REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_PLOT = REPO_ROOT / "web" / "public" / "assets" / "images" / "pub" / "grid_fin_contour_fields.png"
DEFAULT_OUTPUT = REPO_ROOT / "output" / "grid_fin" / "grid_fin_linkedin_infographic.mp4"
DEFAULT_TEMPLATE = (
    Path("/Users/ajeet/.gemini/antigravity/brain/22ac36ff-f452-4dce-8bc5-d9908f3a52ff/scratch")
    / "grid_fin_infographic_template.png"
)

SLATE_DARK = "#0F172A"
SLATE_MID = "#334155"
BORDER = "#CBD5E1"
WHITE = "#FFFFFF"


def load_font(candidates: list[str], size: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    for path in candidates:
        if os.path.exists(path):
            return ImageFont.truetype(path, size=size)
    return ImageFont.load_default()


def build_template(photo_path: Path, plot_path: Path, template_path: Path) -> None:
    img = Image.new("RGB", (CANVAS_W, CANVAS_H), WHITE)
    draw = ImageDraw.Draw(img)

    georgia_bold = [
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/Library/Fonts/Georgia Bold.ttf",
    ]
    georgia_reg = [
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "/Library/Fonts/Georgia.ttf",
    ]
    georgia_italic = [
        "/System/Library/Fonts/Supplemental/Georgia Italic.ttf",
        "/Library/Fonts/Georgia Italic.ttf",
    ]

    f_title = load_font(georgia_bold, 44)
    f_subtitle = load_font(georgia_italic, 22)
    f_fig_bold = load_font(georgia_bold, 21)
    f_fig_reg = load_font(georgia_reg, 21)

    # Title and subtitle
    draw.text((60, 44), "Hypersonic Titanium Grid Fin", font=f_title, fill=SLATE_DARK)
    draw.text(
        (60, 102),
        "Mach 4 reentry heating, supersonic air drag, and 3D vibration modes",
        font=f_subtitle,
        fill=SLATE_MID,
    )
    draw.line((60, 148, CANVAS_W - 60, 148), fill=BORDER, width=2)

    # Figure 1 caption
    fig1_prefix = "Figure 1. "
    fig1_rest = "Live 3D Dynamic Response & Natural Vibration Modes"
    draw.text((60, 172), fig1_prefix, font=f_fig_bold, fill=SLATE_DARK)
    prefix1_w = draw.textlength(fig1_prefix, font=f_fig_bold)
    draw.text((60 + prefix1_w, 172), fig1_rest, font=f_fig_reg, fill=SLATE_MID)

    # Figure 1 left: real-life photo (x=60..526, y=212..912)
    draw.rectangle((60, 212, 526, 912), fill=WHITE, outline=BORDER, width=2)
    photo_img = Image.open(photo_path).convert("RGB")
    photo_resized = photo_img.resize((462, 696), Image.Resampling.LANCZOS)
    img.paste(photo_resized, (62, 214))

    # Figure 1 right: live 3D video container (x=546..1540, y=212..912)
    draw.rectangle((546, 212, 1540, 912), fill=WHITE, outline=BORDER, width=2)

    # Figure 2 caption
    fig2_prefix = "Figure 2. "
    fig2_rest = "Coupled Temperature, Structural Stress, and Tip Deflection Fields"
    draw.text((60, 946), fig2_prefix, font=f_fig_bold, fill=SLATE_DARK)
    prefix2_w = draw.textlength(fig2_prefix, font=f_fig_bold)
    draw.text((60 + prefix2_w, 946), fig2_rest, font=f_fig_reg, fill=SLATE_MID)

    # Figure 2 static plot (x=60..1540, y=986..1540)
    box_x, box_y, box_w, box_h = 60, 986, 1480, 554
    draw.rectangle((box_x, box_y, box_x + box_w, box_y + box_h), fill=WHITE, outline=BORDER, width=2)

    plot_img = Image.open(plot_path).convert("RGB")
    pad_inner = 16
    avail_w = box_w - pad_inner * 2
    avail_h = box_h - pad_inner * 2
    scale = min(avail_w / plot_img.width, avail_h / plot_img.height)
    new_w = int(round(plot_img.width * scale))
    new_h = int(round(plot_img.height * scale))
    plot_resized = plot_img.resize((new_w, new_h), Image.Resampling.LANCZOS)
    paste_x = box_x + (box_w - new_w) // 2
    paste_y = box_y + (box_h - new_h) // 2
    img.paste(plot_resized, (paste_x, paste_y))

    template_path.parent.mkdir(parents=True, exist_ok=True)
    img.save(template_path, format="PNG")


def composite_mp4(template_path: Path, video_path: Path, output_path: Path) -> None:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    filter_complex = (
        "[1:v]scale=982:688:force_original_aspect_ratio=decrease:flags=lanczos,"
        "pad=982:688:(ow-iw)/2:(oh-ih)/2:color=white[vid];"
        "[0:v][vid]overlay=552:218:shortest=1[out]"
    )
    cmd = [
        "ffmpeg",
        "-y",
        "-loop",
        "1",
        "-i",
        str(template_path),
        "-i",
        str(video_path),
        "-filter_complex",
        filter_complex,
        "-map",
        "[out]",
        "-c:v",
        "libx264",
        "-pix_fmt",
        "yuv420p",
        "-r",
        "30",
        "-crf",
        "16",
        "-preset",
        "slow",
        "-movflags",
        "+faststart",
        str(output_path),
    ]
    subprocess.run(cmd, check=True)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build LinkedIn academic infographic MP4 for grid fin.")
    parser.add_argument("--video", type=Path, default=Path(DEFAULT_VIDEO))
    parser.add_argument("--photo", type=Path, default=Path(DEFAULT_PHOTO))
    parser.add_argument("--plot", type=Path, default=DEFAULT_PLOT)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--template", type=Path, default=DEFAULT_TEMPLATE)
    args = parser.parse_args()

    build_template(args.photo, args.plot, args.template)
    composite_mp4(args.template, args.video, args.output)
    print(f"Created LinkedIn infographic MP4: {args.output}")


if __name__ == "__main__":
    main()
