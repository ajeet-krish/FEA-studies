#!/usr/bin/env python3
"""Build a 1600x2000 academic-style LinkedIn MP4 infographic for the Hypersonic Titanium Grid Fin.

Combines the white-background Three.js animation at the top with the high-resolution
3-panel coupled FEA contour plot underneath, framed with academic typography and KPI callouts.
"""

from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

CANVAS_W = 1600
CANVAS_H = 2000

DEFAULT_VIDEO = (
    "/Users/ajeet/.gemini/antigravity/brain/22ac36ff-f452-4dce-8bc5-d9908f3a52ff/"
    ".user_uploaded/media_1797375852489_3b657d7c.mp4"
)
REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_PLOT = REPO_ROOT / "web" / "public" / "assets" / "images" / "pub" / "grid_fin_contour_fields.png"
DEFAULT_OUTPUT = REPO_ROOT / "output" / "grid_fin" / "grid_fin_linkedin_infographic.mp4"
DEFAULT_TEMPLATE = (
    Path("/Users/ajeet/.gemini/antigravity/brain/22ac36ff-f452-4dce-8bc5-d9908f3a52ff/scratch")
    / "grid_fin_infographic_template.png"
)

NAVY = "#1B4965"
GREEN = "#146C43"
SLATE_DARK = "#0F172A"
SLATE_MID = "#334155"
SLATE_MUTED = "#64748B"
BORDER = "#CBD5E1"
CARD_BG = "#F8FAFC"
WHITE = "#FFFFFF"


def load_font(candidates: list[str], size: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    for path in candidates:
        if os.path.exists(path):
            return ImageFont.truetype(path, size=size)
    return ImageFont.load_default()


def draw_rounded_rect(
    draw: ImageDraw.ImageDraw,
    xy: tuple[int, int, int, int],
    radius: int,
    fill: str | None = None,
    outline: str | None = None,
    width: int = 1,
) -> None:
    draw.rounded_rectangle(xy, radius=radius, fill=fill, outline=outline, width=width)


def build_template(plot_path: Path, template_path: Path) -> None:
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
    sans_bold = [
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
    ]
    sans_reg = [
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
    ]

    f_kicker = load_font(sans_bold, 18)
    f_pill = load_font(sans_bold, 17)
    f_title = load_font(georgia_bold, 44)
    f_subtitle = load_font(georgia_italic, 22)
    f_fig_bold = load_font(georgia_bold, 21)
    f_fig_reg = load_font(georgia_reg, 21)
    f_kpi_label = load_font(sans_bold, 15)
    f_kpi_val = load_font(georgia_bold, 30)
    f_kpi_sub = load_font(sans_reg, 16)
    f_footer = load_font(sans_reg, 17)

    # Top accent bar
    draw.rectangle((0, 0, CANVAS_W, 5), fill=NAVY)

    # Header kicker and right badge
    kicker = "CRUCIBLEFEA  |  3D AEROTHERMOELASTIC & MODAL SIMULATION  |  CASE STUDY 01"
    draw.text((60, 32), kicker, font=f_kicker, fill=NAVY)

    pill_text = "TI-6AL-4V · MACH 4"
    pill_bbox = draw.textbbox((0, 0), pill_text, font=f_pill)
    pill_w = (pill_bbox[2] - pill_bbox[0]) + 28
    pill_h = 32
    pill_x1 = CANVAS_W - 60
    pill_x0 = pill_x1 - pill_w
    draw_rounded_rect(draw, (pill_x0, 26, pill_x1, 26 + pill_h), radius=6, fill="#EBF3F8", outline=NAVY, width=1)
    draw.text((pill_x0 + 14, 33), pill_text, font=f_pill, fill=NAVY)

    # Title and subtitle
    draw.text((60, 74), "Hypersonic Titanium Grid Fin", font=f_title, fill=SLATE_DARK)
    draw.text(
        (60, 134),
        "Mach 4 reentry heating, supersonic air drag, and 3D vibration modes (30,239 nodes · 90,717 DOFs)",
        font=f_subtitle,
        fill=SLATE_MID,
    )
    draw.line((60, 194, CANVAS_W - 60, 194), fill=BORDER, width=2)

    # Figure 1 caption bar
    fig1_prefix = "Figure 1. "
    fig1_rest = "Live 3D Dynamic Response & Natural Vibration Modes"
    draw.text((60, 224), fig1_prefix, font=f_fig_bold, fill=SLATE_DARK)
    prefix_w = draw.textlength(fig1_prefix, font=f_fig_bold)
    draw.text((60 + prefix_w, 224), fig1_rest, font=f_fig_reg, fill=SLATE_MID)

    tag_text = "Mach 4 Reentry · Modes 198 to 651 Hz"
    tag_bbox = draw.textbbox((0, 0), tag_text, font=f_pill)
    tag_w = (tag_bbox[2] - tag_bbox[0]) + 24
    tag_x1 = CANVAS_W - 60
    tag_x0 = tag_x1 - tag_w
    draw_rounded_rect(draw, (tag_x0, 220, tag_x1, 252), radius=6, fill=CARD_BG, outline=BORDER, width=1)
    draw.text((tag_x0 + 12, 227), tag_text, font=f_pill, fill=SLATE_MID)

    # Figure 1 viewport frame
    draw.rectangle((60, 274, 60 + 1480, 274 + 820), fill=WHITE, outline=BORDER, width=2)

    # Middle KPI summary strip (y = 1126..1246)
    kpis = [
        ("PEAK REENTRY HEAT", "625 C (898 K)", "Glowing leading edges", NAVY),
        ("MAX TIP DEFLECTION", "2.64 mm", "Under Mach 4 drag", NAVY),
        ("SAFETY CUSHION", "4.83x FoS", "182.1 MPa vs 880 MPa limit", GREEN),
        ("LOWEST VIBRATION", "198.4 Hz", "High flutter stiffness", NAVY),
    ]
    card_gap = 20
    card_w = (1480 - card_gap * 3) // 4
    card_y0 = 1124
    card_y1 = 1244
    for i, (label, val, sub, accent) in enumerate(kpis):
        cx0 = 60 + i * (card_w + card_gap)
        cx1 = cx0 + card_w
        draw_rounded_rect(draw, (cx0, card_y0, cx1, card_y1), radius=6, fill=CARD_BG, outline=BORDER, width=1)
        draw.rectangle((cx0, card_y0, cx1, card_y0 + 4), fill=accent)
        draw.text((cx0 + 18, card_y0 + 16), label, font=f_kpi_label, fill=SLATE_MUTED)
        draw.text((cx0 + 18, card_y0 + 42), val, font=f_kpi_val, fill=SLATE_DARK)
        draw.text((cx0 + 18, card_y0 + 84), sub, font=f_kpi_sub, fill=SLATE_MID)

    # Figure 2 caption bar
    fig2_prefix = "Figure 2. "
    fig2_rest = "Coupled Temperature, Structural Stress, and Tip Deflection Fields"
    draw.text((60, 1276), fig2_prefix, font=f_fig_bold, fill=SLATE_DARK)
    prefix2_w = draw.textlength(fig2_prefix, font=f_fig_bold)
    draw.text((60 + prefix2_w, 1276), fig2_rest, font=f_fig_reg, fill=SLATE_MID)

    # Figure 2 static plot frame (60, 1326, w=1480, h=552)
    box_x, box_y, box_w, box_h = 60, 1324, 1480, 560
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

    # Footer
    draw.line((60, 1916, CANVAS_W - 60, 1916), fill=BORDER, width=2)
    draw.text(
        (60, 1938),
        "CrucibleFEA (C++20 / OpenMP / Eigen / Three.js)  |  Revived & Extended with Gemini Neon",
        font=f_footer,
        fill=SLATE_MUTED,
    )
    right_footer = "15,053 Quadratic T10 Elements · LinkedIn Series Part 1"
    rf_w = draw.textlength(right_footer, font=f_footer)
    draw.text((CANVAS_W - 60 - rf_w, 1938), right_footer, font=f_footer, fill=SLATE_MUTED)

    template_path.parent.mkdir(parents=True, exist_ok=True)
    img.save(template_path, format="PNG")


def composite_mp4(template_path: Path, video_path: Path, output_path: Path) -> None:
    output_path.parent.mkdir(parents=True, exist_ok=True)
    filter_complex = (
        "[1:v]crop=1480:940:34:130,"
        "scale=1468:808:force_original_aspect_ratio=decrease:flags=lanczos,"
        "pad=1468:808:(ow-iw)/2:(oh-ih)/2:color=white[vid];"
        "[0:v][vid]overlay=66:280:shortest=1[out]"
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
    parser.add_argument("--plot", type=Path, default=DEFAULT_PLOT)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--template", type=Path, default=DEFAULT_TEMPLATE)
    args = parser.parse_args()

    build_template(args.plot, args.template)
    composite_mp4(args.template, args.video, args.output)
    print(f"Created LinkedIn infographic MP4: {args.output}")


if __name__ == "__main__":
    main()
