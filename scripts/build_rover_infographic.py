#!/usr/bin/env python3
"""Build a 1440x1800 academic-style LinkedIn infographic MP4 for the Mars Rover Titanium C-Spring Wheel.

The poster layout is rendered at 2x supersampling in Pillow, downsampled with Lanczos, and the five
simulation videos (one rock-impact stress clip plus four modal-shape clips) are auto-cropped,
loop-synchronized to an exact 9.000 s at 30 fps, and composited in a single ffmpeg -filter_complex
pass.

Usage:
    python3 scripts/build_rover_infographic.py preview
        Writes rover_wheel_preview.png (1440x1800) with frame 0 of every auto-cropped clip in its
        final slot for fast layout and callout QA.

    python3 scripts/build_rover_infographic.py
        Writes rover_wheel_canvas.png, rover_wheel_linkedin_infographic.mp4, and QA frames at
        t = 0.0 s, 4.5 s, and 8.9 s, then asserts the final MP4 properties with ffprobe.

All filenames, copy, crop boxes, normalized callout coordinates, and loop cycle counts live in the
top-level CONFIG dictionary so the script can be reused for future CrucibleFEA posts.
"""

from __future__ import annotations

import argparse
import io
import json
import os
import shutil
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

import PIL
from PIL import Image, ImageDraw, ImageFont, ImageStat

REPO_ROOT = Path(__file__).resolve().parent.parent
OUTPUT_DIR = REPO_ROOT / "output" / "rover_wheel"
ASSETS_DIR = OUTPUT_DIR / "assets"
STYLE_REFERENCE = (
    REPO_ROOT / "output" / "grid_fin" / "grid_fin_linkedin_infographic.mp4"
)

Rect = Tuple[int, int, int, int]
Box = Tuple[float, float, float, float]

CONFIG = {
    "canvas": {
        "width": 1440,
        "height": 1800,
        "supersample": 2,
        "margin_x": 48,
        "background": "#FFFFFF",
    },
    "colors": {
        "background": "#FFFFFF",
        "title": "#0F172A",
        "subtitle": "#334155",
        "caption_bold": "#0F172A",
        "caption_rest": "#334155",
        "card_border": "#D0D5DD",
        "hairline": "#CBD5E1",
        "column_hairline": "#E5E7EB",
        "strip_fill": "#F8FAFC",
        "strip_border": "#E5E7EB",
        "strip_text": "#475467",
        "label": "#0F172A",
        "mode_subtitle": "#667085",
        "pill_fill": "#D85A28",
        "pill_shadow": "#8F3A1B",
        "pill_text": "#FFFFFF",
        "line_shadow": "#1F2937",
        "line": "#FFFFFF",
        "target_fill": "#FFFFFF",
        "target_outline": "#1F2937",
        "inset_shadow": "#CBD5E1",
    },
    "fonts": {
        "serif_bold": [
            "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
            "/Library/Fonts/Georgia Bold.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSerif-Bold.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
            "/usr/share/fonts/dejavu/DejaVuSerif-Bold.ttf",
        ],
        "serif_regular": [
            "/System/Library/Fonts/Supplemental/Georgia.ttf",
            "/Library/Fonts/Georgia.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSerif-Regular.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
            "/usr/share/fonts/dejavu/DejaVuSerif.ttf",
        ],
        "serif_italic": [
            "/System/Library/Fonts/Supplemental/Georgia Italic.ttf",
            "/Library/Fonts/Georgia Italic.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSerif-Italic.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSerif-Italic.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Italic.ttf",
            "/usr/share/fonts/dejavu/DejaVuSerif-Italic.ttf",
        ],
        "sans_bold": [
            "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
            "/Library/Fonts/Arial Bold.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
        ],
        "sans_regular": [
            "/System/Library/Fonts/Supplemental/Arial.ttf",
            "/Library/Fonts/Arial.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        ],
    },
    "copy": {
        "title": "Mars Rover Titanium C-Spring Wheel",
        "subtitle": "2.5 kN rock-strike impact stress, rim flex, and 3D natural vibration modes",
        "spec_strip": (
            "Ti-6Al-4V Grade 5 (880 MPa yield)  |  320 mm OD, 12 cleats, 6 C-spring spokes  |  "
            "2,500 N radial + 600 N lateral  |  25,485 nodes / 76,455 DOFs"
        ),
        "captions": [
            (
                "Figure 1. ",
                "Physical Wheel Architecture & Live 3D Rock-Strike Von Mises Stress",
                "fig1_caption_y",
            ),
            (
                "Figure 2. ",
                "3D Natural Vibration Modes (Simultaneous Modal Shapes)",
                "fig2_caption_y",
            ),
            (
                "Figure 3. ",
                "Static Rock-Strike Stress, Rim Deflection, and Structural Margin",
                "fig3_caption_y",
            ),
        ],
        "rock_label": "Live 3D Von Mises Stress (2.5 kN Rock Impact)",
    },
    "layout": {
        "title_y": 22,
        "title_size": 40,
        "subtitle_y": 73,
        "subtitle_size": 21,
        "strip_y": 103,
        "strip_h": 25,
        "strip_text_size": 16,
        "strip_min_size": 10.0,
        "strip_pad_x": 12,
        "strip_radius": 4,
        "rule_y": 139,
        "rule_width": 1.0,
        "caption_size": 21,
        "fig1_caption_y": 146,
        "fig1_top": 175,
        "fig1_height": 532,
        "fig2_caption_y": 720,
        "fig2_top": 749,
        "fig2_height": 380,
        "fig3_caption_y": 1142,
        "fig3_top": 1171,
        "fig3_height": 570,
        "card_radius": 5,
        "card_border": 1.5,
        "fig1_inner_pad": 9,
        "fig1_panel_gap": 12,
        "fig1_label_y_offset": 10,
        "fig1_label_size": 17.5,
        "fig1_video_top_pad": 39,
        "fig1_video_side_pad": 4,
        "fig1_video_bottom_pad": 4,
    },
    "figure1": {
        "photo_key": "wheel_photo",
        # (left, top, right, bottom) in source pixels, tightly framed on the foreground wheel.
        "photo_crop": [760, 280, 1910, 1180],
        "photo_panel_border": 1.0,
        "mars_key": "mars_context",
        "mars_crop": [0, 0, 2000, 1334],
        "mars_inset": {
            "offset_x": 8,
            "offset_y": 8,
            "width": 132,
            "height": 88,
            "mat": 4,
            "shadow": 2,
            "radius": 2,
        },
        "callouts": [
            {
                "label": "Titanium Alloy (Ti-6Al-4V)",
                "target": [0.439130, 0.472222],
                "pill_center": [0.500000, 0.050000],
            },
            {
                "label": "Grouser Treads",
                "target": [0.286957, 0.577778],
                "pill_center": [0.170000, 0.700000],
            },
            {
                "label": "Flexible Outer Rim",
                "target": [0.869565, 0.577778],
                "pill_center": [0.790000, 0.920000],
            },
            {
                "label": "6\u00d7 C-Spring Spokes",
                "target": [0.708696, 0.616667],
                "pill_center": [0.800000, 0.050000],
            },
            {
                "label": "Rigid Drive Hub",
                "target": [0.597391, 0.477778],
                "pill_center": [0.200000, 0.920000],
            },
        ],
        "pill_font_size": 15,
        "pill_pad_x": 10,
        "pill_pad_y": 5,
        "pill_radius": 4,
        "pill_shadow_offset": 1.5,
        "line_width": 1.6,
        "line_shadow_width": 2.4,
        "line_shadow_offset": [1.4, 1.4],
        "target_radius": 4.6,
        "target_outline_width": 1.2,
    },
    "figure2": {
        "modes": [
            {
                "title": "Mode 1 \u00b7 204.6 Hz",
                "subtitle": "Hub-Rim Axial (Fundamental)",
                "video_key": "mode1",
            },
            {
                "title": "Mode 2 \u00b7 402.1 Hz",
                "subtitle": "Radial Bending",
                "video_key": "mode2",
            },
            {
                "title": "Mode 3 \u00b7 402.5 Hz",
                "subtitle": "Radial Bending",
                "video_key": "mode3",
            },
            {
                "title": "Mode 4 \u00b7 482.0 Hz",
                "subtitle": "Higher-Order Rim Wave",
                "video_key": "mode4",
            },
        ],
        "column_pad": 10,
        "hairline_inset": 16,
        "title_y_offset": 14,
        "subtitle_y_offset": 39,
        "tile_y_offset": 66,
        "tile_pad": 12,
        "tile_bottom_pad": 12,
        "title_size": 17,
        "subtitle_size": 14.5,
    },
    "figure3": {
        "image_key": "static_plot",
        "pad_x": 10,
        "pad_y": 8,
    },
    "assets": {
        "style_reference": str(STYLE_REFERENCE),
        "images": {
            "mars_context": str(
                ASSETS_DIR / "AEAE4673-01A0-4CBA-98D4-4B9EFB5A5068.png"
            ),
            "wheel_photo": str(ASSETS_DIR / "F608C005-3257-40EA-8276-24A9107AE468.png"),
            "static_plot": str(ASSETS_DIR / "33230C35-9FBE-45C0-9DF7-BE3EC40629F7.png"),
        },
        "videos": [
            {
                "key": "rock",
                "path": str(ASSETS_DIR / "2026-12-18 12-47-53.mp4"),
                "cycles": 2,
                "role": "Figure 1 rock-impact Von Mises stress",
            },
            {
                "key": "mode1",
                "path": str(ASSETS_DIR / "2026-12-18 12-48-03.mp4"),
                "cycles": 4,
                "role": "Figure 2 Mode 1 (204.6 Hz)",
            },
            {
                "key": "mode2",
                "path": str(ASSETS_DIR / "2026-12-18 12-48-08.mp4"),
                "cycles": 4,
                "role": "Figure 2 Mode 2 (402.1 Hz)",
            },
            {
                "key": "mode3",
                "path": str(ASSETS_DIR / "2026-12-18 12-48-14.mp4"),
                "cycles": 3,
                "role": "Figure 2 Mode 3 (402.5 Hz)",
            },
            {
                "key": "mode4",
                "path": str(ASSETS_DIR / "2026-12-18 12-48-22.mp4"),
                "cycles": 3,
                "role": "Figure 2 Mode 4 (482.0 Hz)",
            },
        ],
    },
    "video": {
        "target_duration": 9.0,
        "fps": 30,
        "black_row_threshold": 24,
        "bar_safety_margin": 6,
        "near_white_clamp": 250,
        "scale_flags": "lanczos",
    },
    "encode": {
        "codec": "libx264",
        "profile": "high",
        "level": "4.2",
        "crf": 16,
        "preset": "slow",
        "pix_fmt": "yuv420p",
        "fps": 30,
        "duration": "9.000",
        "movflags": "+faststart",
        "audio": False,
    },
    "outputs": {
        "canvas_png": str(OUTPUT_DIR / "rover_wheel_canvas.png"),
        "preview_png": str(OUTPUT_DIR / "rover_wheel_preview.png"),
        "video_mp4": str(OUTPUT_DIR / "rover_wheel_linkedin_infographic.mp4"),
        "qa_frames": [
            {"time": 0.0, "path": str(OUTPUT_DIR / "qa_t0.png")},
            {"time": 4.5, "path": str(OUTPUT_DIR / "qa_t45.png")},
            {"time": 8.9, "path": str(OUTPUT_DIR / "qa_t89.png")},
        ],
    },
    "verification": {
        "expected_width": 1440,
        "expected_height": 1800,
        "expected_codec": "h264",
        "expected_pix_fmt": "yuv420p",
        "expected_fps": "30/1",
        "expected_duration": 9.0,
        "duration_tolerance": 0.05,
        "expected_audio_streams": 0,
        "expected_frames": 270,
        "expected_profile": "High",
        "expected_level": 42,
    },
}

SS = int(CONFIG["canvas"]["supersample"])
_FONT_PATH_CACHE: Dict[str, str] = {}


# =========================================================================
# Small shared helpers
# =========================================================================


def rect_contains(outer: Box, inner: Box) -> bool:
    return (
        inner[0] >= outer[0]
        and inner[1] >= outer[1]
        and inner[2] <= outer[2]
        and inner[3] <= outer[3]
    )


def rects_overlap(a: Box, b: Box, gap: float = 0.0) -> bool:
    return not (
        a[2] + gap <= b[0]
        or b[2] + gap <= a[0]
        or a[3] + gap <= b[1]
        or b[3] + gap <= a[1]
    )


def segment_intersects_rect(
    p0: Tuple[float, float], p1: Tuple[float, float], rect: Box
) -> bool:
    """Liang-Barsky segment versus axis-aligned rectangle intersection test."""
    x0, y0, x1, y1 = rect
    dx = p1[0] - p0[0]
    dy = p1[1] - p0[1]
    t0 = 0.0
    t1 = 1.0
    for p, q in (
        (-dx, p0[0] - x0),
        (dx, x1 - p0[0]),
        (-dy, p0[1] - y0),
        (dy, y1 - p0[1]),
    ):
        if abs(p) < 1e-12:
            if q < 0:
                return False
        else:
            r = q / p
            if p < 0:
                if r > t1:
                    return False
                if r > t0:
                    t0 = r
            else:
                if r < t0:
                    return False
                if r < t1:
                    t1 = r
    return t0 <= t1


def even_inside(start: int, span: int, fit_span: int) -> int:
    pos = start + (span - fit_span) // 2
    if pos % 2 == 0:
        return pos
    if pos - 1 >= start:
        return pos - 1
    if pos + 1 + fit_span <= start + span:
        return pos + 1
    return pos


def fit_rect(aw: int, ah: int, slot: Rect, even: bool = True) -> Rect:
    slot_x, slot_y, slot_w, slot_h = slot
    scale = min(slot_w / float(aw), slot_h / float(ah))
    fw = int(aw * scale)
    fh = int(ah * scale)
    if even:
        fw &= ~1
        fh &= ~1
    fw = max(1, min(fw, slot_w))
    fh = max(1, min(fh, slot_h))
    if even:
        x = even_inside(slot_x, slot_w, fw)
        y = even_inside(slot_y, slot_h, fh)
    else:
        x = slot_x + (slot_w - fw) // 2
        y = slot_y + (slot_h - fh) // 2
    return (x, y, fw, fh)


def resolve_font_path(key: str) -> str:
    if key in _FONT_PATH_CACHE:
        return _FONT_PATH_CACHE[key]
    candidates = CONFIG["fonts"].get(key, [])
    for candidate in candidates:
        if os.path.exists(candidate):
            _FONT_PATH_CACHE[key] = candidate
            return candidate
    raise RuntimeError(
        "No TrueType font found for '{}'. Checked candidates: {}".format(
            key, candidates
        )
    )


def load_font(key: str, size_1x: float) -> ImageFont.FreeTypeFont:
    path = resolve_font_path(key)
    size_2x = max(1, int(round(size_1x * SS)))
    return ImageFont.truetype(path, size=size_2x)


def run_ffmpeg_stream(args: List[str], tolerate_empty: bool = False) -> bytes:
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0:
        message = proc.stderr.decode("utf-8", errors="replace").strip()
        if not (tolerate_empty and not message):
            raise RuntimeError(
                "Command failed ({}): {}\n{}".format(
                    proc.returncode, " ".join(args), message
                )
            )
    return proc.stdout


# =========================================================================
# Environment, inputs, probing, and loop scheduling
# =========================================================================


def check_dependencies() -> bool:
    print("1. Dependencies")
    missing = []
    for tool in ("ffmpeg", "ffprobe"):
        found = shutil.which(tool)
        if not found:
            missing.append(tool)
        else:
            print("   [ok] {}: {}".format(tool, found))
    print(
        "   [ok] Python: {}; Pillow: {}".format(sys.version.split()[0], PIL.__version__)
    )
    if missing:
        print("   MISSING DEPENDENCIES: {}".format(", ".join(missing)))
        return False
    return True


def required_inputs() -> List[Tuple[str, Path]]:
    assets = CONFIG["assets"]
    items: List[Tuple[str, Path]] = [
        ("style reference video", Path(assets["style_reference"])),
    ]
    items.append(
        ("Mars surface rover context photo", Path(assets["images"]["mars_context"]))
    )
    items.append(("Rover wheel close-up photo", Path(assets["images"]["wheel_photo"])))
    items.append(
        ("Static FEA stress and deflection plot", Path(assets["images"]["static_plot"]))
    )
    for video in assets["videos"]:
        items.append(
            (
                "Simulation video {} ({})".format(video["key"], video["role"]),
                Path(video["path"]),
            )
        )
    return items


def check_required_inputs() -> bool:
    items = required_inputs()
    print("2. Required input files ({} expected)".format(len(items)))
    missing: List[Tuple[str, Path]] = []
    for label, path in items:
        if path.is_file():
            print("   [ok] {}: {}".format(label, path))
        else:
            missing.append((label, path))
    if missing:
        print("   MISSING REQUIRED FILES:")
        for label, path in missing:
            print("     - {}: {}".format(label, path))
        return False
    return True


def probe_video(path: Path) -> Dict[str, object]:
    args = [
        "ffprobe",
        "-v",
        "error",
        "-select_streams",
        "v:0",
        "-show_entries",
        "stream=width,height,r_frame_rate,avg_frame_rate,nb_frames,duration:format=duration",
        "-of",
        "json",
        str(path),
    ]
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0:
        raise RuntimeError(
            "ffprobe failed for {}: {}".format(
                path, proc.stderr.decode("utf-8", errors="replace")
            )
        )
    data = json.loads(proc.stdout.decode("utf-8"))
    streams = data.get("streams") or []
    if not streams:
        raise RuntimeError("No video stream found in {}".format(path))
    stream = streams[0]
    fmt_duration = data.get("format", {}).get("duration")
    stream_duration = stream.get("duration")
    native_duration = float(
        fmt_duration if fmt_duration is not None else stream_duration
    )
    nb_frames_raw = stream.get("nb_frames")
    nb_frames = (
        int(nb_frames_raw)
        if nb_frames_raw not in (None, "N/A")
        else int(round(native_duration * 60.0))
    )
    return {
        "width": int(stream["width"]),
        "height": int(stream["height"]),
        "r_frame_rate": str(stream.get("r_frame_rate", "")),
        "avg_frame_rate": str(stream.get("avg_frame_rate", "")),
        "nb_frames": nb_frames,
        "duration": native_duration,
    }


def extract_frame0(path: Path) -> Image.Image:
    args = [
        "ffmpeg",
        "-hide_banner",
        "-v",
        "error",
        "-i",
        str(path),
        "-frames:v",
        "1",
        "-f",
        "image2pipe",
        "-vcodec",
        "png",
        "-",
    ]
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0 or not proc.stdout:
        raise RuntimeError(
            "Could not extract frame 0 from {}: {}".format(
                path, proc.stderr.decode("utf-8", errors="replace")
            )
        )
    return Image.open(io.BytesIO(proc.stdout)).convert("RGB")


def detect_bottom_bar(frame: Image.Image) -> Tuple[int, int, int, int, int]:
    """Detect a solid dark strip along the bottom edge of frame 0 and trim it with a safety margin.

    Returns (crop_x, crop_y, crop_w, crop_h, detected_bar_rows).
    """
    video_cfg = CONFIG["video"]
    threshold = int(video_cfg["black_row_threshold"])
    safety = int(video_cfg["bar_safety_margin"])

    gray = frame.convert("L")
    row_means = gray.resize((1, gray.height), Image.Resampling.BOX)
    means = list(row_means.getdata())

    bar_rows = 0
    for value in reversed(means):
        if value <= threshold:
            bar_rows += 1
        else:
            break

    w = frame.width & ~1
    if bar_rows > 0:
        h = (frame.height - bar_rows - safety) & ~1
    else:
        h = frame.height & ~1
    if h <= 0 or h > frame.height:
        raise RuntimeError("Invalid cropped height {} from detection".format(h))
    return (0, 0, w, h, bar_rows)


def apply_near_white_clamp(image: Image.Image) -> Image.Image:
    clamp = CONFIG["video"].get("near_white_clamp")
    if not clamp:
        return image
    threshold = int(clamp)
    if threshold <= 0:
        return image
    lut = [255 if i >= threshold else i for i in range(256)] * 3
    return image.point(lut)


def border_ring_stats(image: Image.Image) -> Tuple[int, float]:
    w, h = image.size
    strips = [
        image.crop((0, 0, w, 2)),
        image.crop((0, h - 2, w, h)),
        image.crop((0, 0, 2, h)),
        image.crop((w - 2, 0, w, h)),
    ]
    min_val = 255
    weighted_sum = 0.0
    count = 0
    for strip in strips:
        gray = strip.convert("L")
        min_val = min(min_val, int(gray.getextrema()[0]))
        stat = ImageStat.Stat(gray)
        pixels = strip.width * strip.height
        weighted_sum += stat.mean[0] * pixels
        count += pixels
    return (min_val, weighted_sum / max(1, count))


@dataclass
class VideoPrep:
    key: str
    role: str
    path: Path
    width: int
    height: int
    fps_text: str
    nb_frames: int
    native_duration: float
    cycles: int
    cycle_duration: float
    setpts: float
    bar_px: int
    crop: Rect
    ring_min: int
    ring_mean: float
    frame0: Optional[Image.Image] = None


def prepare_videos(need_frames: bool) -> List[VideoPrep]:
    video_cfg = CONFIG["video"]
    total_duration = float(video_cfg["target_duration"])
    preps: List[VideoPrep] = []
    for spec in CONFIG["assets"]["videos"]:
        path = Path(spec["path"])
        probe = probe_video(path)
        frame0 = extract_frame0(path)
        x, y, w, h, bar_px = detect_bottom_bar(frame0)
        cropped = frame0.crop((x, y, x + w, y + h))
        clamped = apply_near_white_clamp(cropped)
        ring_min, ring_mean = border_ring_stats(clamped)
        cycles = int(spec["cycles"])
        if cycles <= 0:
            raise RuntimeError(
                "Cycle count for {} must be positive".format(spec["key"])
            )
        cycle_duration = total_duration / float(cycles)
        setpts = cycle_duration / float(probe["duration"])
        preps.append(
            VideoPrep(
                key=str(spec["key"]),
                role=str(spec["role"]),
                path=path,
                width=int(probe["width"]),
                height=int(probe["height"]),
                fps_text="{} (avg {})".format(
                    probe["r_frame_rate"], probe["avg_frame_rate"]
                ),
                nb_frames=int(probe["nb_frames"]),
                native_duration=float(probe["duration"]),
                cycles=cycles,
                cycle_duration=cycle_duration,
                setpts=setpts,
                bar_px=bar_px,
                crop=(x, y, w, h),
                ring_min=ring_min,
                ring_mean=ring_mean,
                frame0=clamped if need_frames else None,
            )
        )
    return preps


def print_verification_table(preps: Sequence[VideoPrep]) -> None:
    print()
    print("3. Video verification table (frame-0 black-bar detection and loop schedule)")
    header = (
        "{:<6} {:<28} {:<10} {:<16} {:>6} {:>9} {:>7} {:<22} {:>6} {:>8} {:>10}".format(
            "key",
            "file",
            "native",
            "fps",
            "frames",
            "native_s",
            "bar_px",
            "crop w x h @ (x,y)",
            "cycles",
            "cycle_s",
            "setpts",
        )
    )
    print(header)
    print("-" * len(header))
    for p in preps:
        crop_text = "{}x{} @ ({},{})".format(p.crop[2], p.crop[3], p.crop[0], p.crop[1])
        print(
            "{:<6} {:<28} {:<10} {:<16} {:>6} {:>9.6f} {:>7} {:<22} {:>6} {:>8.3f} {:>10}".format(
                p.key,
                p.path.name,
                "{}x{}".format(p.width, p.height),
                p.fps_text,
                p.nb_frames,
                p.native_duration,
                p.bar_px,
                crop_text,
                p.cycles,
                p.cycle_duration,
                "x{:.6f}".format(p.setpts),
            )
        )
    print()
    print("Seam check (frame-0 border ring after crop + near-white clamp):")
    for p in preps:
        crop = p.crop
        print(
            "   {:<6} crop={}x{}  ring_min={}  ring_mean={:.2f}  effective_aspect={:.4f}".format(
                p.key,
                crop[2],
                crop[3],
                p.ring_min,
                p.ring_mean,
                crop[2] / float(crop[3]),
            )
        )


# =========================================================================
# Layout geometry (1x design coordinates)
# =========================================================================


def compute_layout(config: Dict) -> Dict[str, object]:
    W = int(config["canvas"]["width"])
    H = int(config["canvas"]["height"])
    m = int(config["canvas"]["margin_x"])
    cw = W - 2 * m
    L = config["layout"]
    F1 = config["figure1"]
    F2 = config["figure2"]
    F3 = config["figure3"]

    lay: Dict[str, object] = {
        "width": W,
        "height": H,
        "margin_x": m,
        "content_x": m,
        "content_w": cw,
        "rule_y": int(L["rule_y"]),
        "strip_rect": (m, int(L["strip_y"]), cw, int(L["strip_h"])),
        "fig1_card": (m, int(L["fig1_top"]), cw, int(L["fig1_height"])),
        "fig2_card": (m, int(L["fig2_top"]), cw, int(L["fig2_height"])),
        "fig3_card": (m, int(L["fig3_top"]), cw, int(L["fig3_height"])),
    }

    # Figure 1 two-panel split.
    c1x, c1y, c1w, c1h = lay["fig1_card"]
    pad = int(L["fig1_inner_pad"])
    gap = int(L["fig1_panel_gap"])
    inner_w = c1w - 2 * pad
    inner_h = c1h - 2 * pad
    panel_w = (inner_w - gap) // 2
    left_panel = (c1x + pad, c1y + pad, panel_w, inner_h)
    right_panel = (c1x + pad + panel_w + gap, c1y + pad, panel_w, inner_h)
    lay["fig1_left_panel"] = left_panel
    lay["fig1_right_panel"] = right_panel

    inset = F1["mars_inset"]
    frame_w = int(inset["width"]) + 2 * int(inset["mat"])
    frame_h = int(inset["height"]) + 2 * int(inset["mat"])
    frame_rect = (
        left_panel[0] + int(inset["offset_x"]),
        left_panel[1] + int(inset["offset_y"]),
        frame_w,
        frame_h,
    )
    image_rect = (
        frame_rect[0] + int(inset["mat"]),
        frame_rect[1] + int(inset["mat"]),
        int(inset["width"]),
        int(inset["height"]),
    )
    lay["mars_inset_frame"] = frame_rect
    lay["mars_inset_image"] = image_rect

    label_top = right_panel[1] + int(L["fig1_label_y_offset"])
    lay["fig1_label_origin"] = (right_panel[0] + right_panel[2] // 2, label_top)
    vs = (
        right_panel[0] + int(L["fig1_video_side_pad"]),
        right_panel[1] + int(L["fig1_video_top_pad"]),
        right_panel[2] - 2 * int(L["fig1_video_side_pad"]),
        right_panel[3] - int(L["fig1_video_top_pad"]) - int(L["fig1_video_bottom_pad"]),
    )
    lay["fig1_video_slot"] = vs

    # Figure 2 four-column strip.
    c2x, c2y, c2w, c2h = lay["fig2_card"]
    col_pad = int(F2["column_pad"])
    inner_w2 = c2w - 2 * col_pad
    col_w = inner_w2 // 4
    columns = []
    hairlines = []
    for i in range(4):
        x0 = c2x + col_pad + i * col_w
        columns.append((x0, c2y, col_w, c2h))
        if i > 0:
            hairlines.append(x0)
    lay["fig2_columns"] = columns
    lay["fig2_hairlines"] = hairlines
    tile_size = min(
        col_w - 2 * int(F2["tile_pad"]),
        c2h - int(F2["tile_y_offset"]) - int(F2["tile_bottom_pad"]),
    )
    tile_size &= ~1
    tile_y = c2y + int(F2["tile_y_offset"])
    slots = []
    for i in range(4):
        cx_col = columns[i][0] + col_w / 2.0
        x0 = int(round(cx_col - tile_size / 2.0)) & ~1
        slots.append((x0, tile_y, tile_size, tile_size))
    lay["fig2_tile_slots"] = slots
    lay["fig2_tile_size"] = tile_size

    # Figure 3 full-width static plot slot.
    c3x, c3y, c3w, c3h = lay["fig3_card"]
    lay["fig3_image_slot"] = (
        c3x + int(F3["pad_x"]),
        c3y + int(F3["pad_y"]),
        c3w - 2 * int(F3["pad_x"]),
        c3h - 2 * int(F3["pad_y"]),
    )
    return lay


def video_slots(lay: Dict[str, object]) -> Dict[str, Rect]:
    slots: Dict[str, Rect] = {"rock": lay["fig1_video_slot"]}
    modes = CONFIG["figure2"]["modes"]
    tile_slots = lay["fig2_tile_slots"]
    for idx, mode in enumerate(modes):
        slots[str(mode["video_key"])] = tile_slots[idx]
    return slots


# =========================================================================
# 2x supersampled Pillow poster rendering
# =========================================================================


def compute_callout_geometry(
    draw: ImageDraw.ImageDraw,
    lay: Dict[str, object],
    pill_font: ImageFont.FreeTypeFont,
) -> List[Dict[str, object]]:
    F1 = CONFIG["figure1"]
    px0, py0, pw, ph = lay["fig1_left_panel"]
    geometry: List[Dict[str, object]] = []
    for callout in F1["callouts"]:
        label = str(callout["label"])
        tu, tv = callout["target"]
        pu, pv = callout["pill_center"]
        cx = px0 + float(pu) * pw
        cy = py0 + float(pv) * ph
        tx = px0 + float(tu) * pw
        ty = py0 + float(tv) * ph
        bbox = draw.textbbox((0, 0), label, font=pill_font)
        tw2 = float(bbox[2] - bbox[0])
        th2 = float(bbox[3] - bbox[1])
        pill_w = tw2 / SS + 2.0 * float(F1["pill_pad_x"])
        pill_h = th2 / SS + 2.0 * float(F1["pill_pad_y"])
        rect = (
            cx - pill_w / 2.0,
            cy - pill_h / 2.0,
            cx + pill_w / 2.0,
            cy + pill_h / 2.0,
        )
        dx = tx - cx
        dy = ty - cy
        if abs(dx) < 1e-6 and abs(dy) < 1e-6:
            attach = (cx, cy)
            inside = True
        else:
            sx = (pill_w / 2.0) / abs(dx) if abs(dx) > 1e-9 else float("inf")
            sy = (pill_h / 2.0) / abs(dy) if abs(dy) > 1e-9 else float("inf")
            s = min(sx, sy)
            attach = (cx + dx * s, cy + dy * s)
            inside = s >= 1.0
        geometry.append(
            {
                "label": label,
                "pill_center": (cx, cy),
                "target": (tx, ty),
                "pill_rect": rect,
                "attach": attach,
                "bbox": bbox,
                "text_size_2x": (tw2, th2),
                "target_inside_pill": inside,
            }
        )
    return geometry


def check_callout_geometry(
    config: Dict,
    lay: Dict[str, object],
    geometry: Sequence[Dict[str, object]],
    problems: List[str],
) -> None:
    px0, py0, pw, ph = lay["fig1_left_panel"]
    panel_rect = (float(px0), float(py0), float(px0 + pw), float(py0 + ph))
    inset_frame = lay["mars_inset_frame"]
    inset_rect = (
        float(inset_frame[0]),
        float(inset_frame[1]),
        float(inset_frame[0] + inset_frame[2]),
        float(inset_frame[1] + inset_frame[3]),
    )
    for idx, g in enumerate(geometry):
        label = g["label"]
        rect = g["pill_rect"]
        target = g["target"]
        attach = g["attach"]
        if not rect_contains(panel_rect, rect):
            problems.append(
                "Callout '{}' pill rect {} is outside the Figure 1 photo panel".format(
                    label, rect
                )
            )
        if rects_overlap(rect, inset_rect, gap=1.0):
            problems.append(
                "Callout '{}' pill overlaps the Mars context inset".format(label)
            )
        if not (
            panel_rect[0] <= target[0] <= panel_rect[2]
            and panel_rect[1] <= target[1] <= panel_rect[3]
        ):
            problems.append(
                "Callout '{}' target ({:.1f},{:.1f}) is outside the photo panel".format(
                    label, target[0], target[1]
                )
            )
        if g["target_inside_pill"]:
            problems.append(
                "Callout '{}' target lies inside its own pill; move the pill or target".format(
                    label
                )
            )
        if segment_intersects_rect(attach, target, inset_rect):
            problems.append(
                "Callout '{}' leader line crosses the Mars context inset".format(label)
            )
        for jdx, other in enumerate(geometry):
            if idx == jdx:
                continue
            if rects_overlap(rect, other["pill_rect"], gap=1.0):
                problems.append(
                    "Callout '{}' pill overlaps callout '{}' pill (needs >= 1 px gap)".format(
                        label, other["label"]
                    )
                )
            if segment_intersects_rect(attach, target, other["pill_rect"]):
                problems.append(
                    "Callout '{}' leader line crosses callout '{}' pill".format(
                        label, other["label"]
                    )
                )


def render_poster(
    config: Dict,
    lay: Dict[str, object],
    preview_frames: Optional[Dict[str, Image.Image]] = None,
) -> Tuple[Image.Image, List[str], List[str], List[Dict[str, object]]]:
    W1 = int(config["canvas"]["width"])
    H1 = int(config["canvas"]["height"])
    W2 = W1 * SS
    H2 = H1 * SS
    colors = config["colors"]
    L = config["layout"]
    F1 = config["figure1"]
    F2 = config["figure2"]
    copy = config["copy"]

    img = Image.new("RGB", (W2, H2), colors["background"])
    draw = ImageDraw.Draw(img)
    problems: List[str] = []
    notes: List[str] = []

    def r2(value: float) -> int:
        return int(round(value * SS))

    def stroke(value: float) -> int:
        return max(1, int(round(value * SS)))

    def width_1x(text: str, font: ImageFont.FreeTypeFont) -> float:
        return float(draw.textlength(text, font=font)) / SS

    m = int(config["canvas"]["margin_x"])
    cw = int(lay["content_w"])

    # Fonts.
    f_title = load_font("serif_bold", float(L["title_size"]))
    f_subtitle = load_font("serif_italic", float(L["subtitle_size"]))
    f_caption_bold = load_font("serif_bold", float(L["caption_size"]))
    f_caption_reg = load_font("serif_regular", float(L["caption_size"]))
    f_label = load_font("serif_bold", float(L["fig1_label_size"]))
    f_mode_title = load_font("serif_bold", float(F2["title_size"]))
    f_mode_sub = load_font("serif_italic", float(F2["subtitle_size"]))
    f_pill = load_font("sans_bold", float(F1["pill_font_size"]))

    # Header.
    draw.text(
        (r2(m), r2(L["title_y"])),
        copy["title"],
        font=f_title,
        fill=colors["title"],
        anchor="la",
    )
    if width_1x(copy["title"], f_title) > cw:
        problems.append("Title is wider than the {} px content width".format(cw))

    draw.text(
        (r2(m), r2(L["subtitle_y"])),
        copy["subtitle"],
        font=f_subtitle,
        fill=colors["subtitle"],
        anchor="la",
    )
    if width_1x(copy["subtitle"], f_subtitle) > cw:
        problems.append("Subtitle is wider than the {} px content width".format(cw))

    strip_x, strip_y, strip_w, strip_h = lay["strip_rect"]
    strip_size = float(L["strip_text_size"])
    strip_font = load_font("sans_regular", strip_size)
    max_strip_text = strip_w - 2.0 * float(L["strip_pad_x"])
    while width_1x(
        copy["spec_strip"], strip_font
    ) > max_strip_text and strip_size > float(L["strip_min_size"]):
        strip_size -= 0.25
        strip_font = load_font("sans_regular", strip_size)
    strip_text_w = width_1x(copy["spec_strip"], strip_font)
    if strip_text_w > max_strip_text + 0.01:
        problems.append(
            "Spec strip text is wider than available space ({:.1f} > {:.1f} px)".format(
                strip_text_w, max_strip_text
            )
        )
    notes.append(
        "spec strip font size {:.2f} px (text {:.1f} px of {:.1f} px)".format(
            strip_size, strip_text_w, max_strip_text
        )
    )
    draw.rounded_rectangle(
        (r2(strip_x), r2(strip_y), r2(strip_x + strip_w), r2(strip_y + strip_h)),
        radius=r2(float(L["strip_radius"])),
        fill=colors["strip_fill"],
        outline=colors["strip_border"],
        width=stroke(1.0),
    )
    draw.text(
        (r2(strip_x + float(L["strip_pad_x"])), r2(strip_y + strip_h / 2.0)),
        copy["spec_strip"],
        font=strip_font,
        fill=colors["strip_text"],
        anchor="lm",
    )
    draw.line(
        (r2(m), r2(L["rule_y"]), r2(m + cw), r2(L["rule_y"])),
        fill=colors["hairline"],
        width=stroke(float(L["rule_width"])),
    )

    # Figure captions.
    for prefix, rest, y_key in copy["captions"]:
        y = float(L[y_key])
        pw2 = float(draw.textlength(prefix, font=f_caption_bold))
        rw2 = float(draw.textlength(rest, font=f_caption_reg))
        if (pw2 + rw2) / SS > cw:
            problems.append(
                "Caption '{}' is wider than the content width".format(prefix.strip())
            )
        draw.text(
            (r2(m), r2(y)),
            prefix,
            font=f_caption_bold,
            fill=colors["caption_bold"],
            anchor="la",
        )
        draw.text(
            (int(round(r2(m) + pw2)), r2(y)),
            rest,
            font=f_caption_reg,
            fill=colors["caption_rest"],
            anchor="la",
        )

    # Cards.
    card_radius = r2(float(L["card_radius"]))
    card_border = stroke(float(L["card_border"]))
    for key in ("fig1_card", "fig2_card", "fig3_card"):
        x, y, w, h = lay[key]
        draw.rounded_rectangle(
            (r2(x), r2(y), r2(x + w), r2(y + h)),
            radius=card_radius,
            fill=colors["background"],
            outline=colors["card_border"],
            width=card_border,
        )

    # Figure 1 left panel: tightly cropped wheel photo.
    lx, ly, lpw, lph = lay["fig1_left_panel"]
    image_paths = config["assets"]["images"]
    with Image.open(image_paths[F1["photo_key"]]) as photo_raw:
        photo = photo_raw.convert("RGB")
    crop = tuple(int(v) for v in F1["photo_crop"])
    if crop[2] <= crop[0] or crop[3] <= crop[1]:
        problems.append("Invalid Figure 1 photo_crop: {}".format(crop))
    crop_w = crop[2] - crop[0]
    crop_h = crop[3] - crop[1]
    if crop[2] > photo.width or crop[3] > photo.height:
        problems.append(
            "Figure 1 photo_crop {} exceeds source image {}x{}".format(
                crop, photo.width, photo.height
            )
        )
    panel_aspect = lpw / float(lph)
    crop_aspect = crop_w / float(crop_h)
    if abs(crop_aspect / panel_aspect - 1.0) > 0.005:
        problems.append(
            "Figure 1 photo crop aspect {:.4f} differs from panel aspect {:.4f} by more than 0.5%".format(
                crop_aspect, panel_aspect
            )
        )
    photo_resized = photo.crop(crop).resize(
        (r2(lpw), r2(lph)), Image.Resampling.LANCZOS
    )
    img.paste(photo_resized, (r2(lx), r2(ly)))
    draw.rectangle(
        (r2(lx), r2(ly), r2(lx + lpw), r2(ly + lph)),
        outline=colors["card_border"],
        width=stroke(float(F1["photo_panel_border"])),
    )

    # Mars context inset, top-left of the photo panel.
    inset = F1["mars_inset"]
    frame_x, frame_y, frame_w, frame_h = lay["mars_inset_frame"]
    shadow_px = float(inset["shadow"])
    shadow_col = colors["inset_shadow"]
    draw.rounded_rectangle(
        (
            r2(frame_x + shadow_px),
            r2(frame_y + shadow_px),
            r2(frame_x + frame_w + shadow_px),
            r2(frame_y + frame_h + shadow_px),
        ),
        radius=r2(float(inset["radius"])),
        fill=shadow_col,
    )
    draw.rounded_rectangle(
        (r2(frame_x), r2(frame_y), r2(frame_x + frame_w), r2(frame_y + frame_h)),
        radius=r2(float(inset["radius"])),
        fill=colors["background"],
        outline=colors["card_border"],
        width=stroke(1.0),
    )
    with Image.open(image_paths[F1["mars_key"]]) as mars_raw:
        mars = mars_raw.convert("RGB")
    mars_crop = tuple(int(v) for v in F1["mars_crop"])
    if (
        mars_crop[2] > mars.width
        or mars_crop[3] > mars.height
        or mars_crop[2] <= mars_crop[0]
        or mars_crop[3] <= mars_crop[1]
    ):
        problems.append(
            "Invalid Figure 1 mars_crop {} for source {}x{}".format(
                mars_crop, mars.width, mars.height
            )
        )
    ix, iy, iw, ih = lay["mars_inset_image"]
    mars_resized = mars.crop(mars_crop).resize(
        (r2(iw), r2(ih)), Image.Resampling.LANCZOS
    )
    img.paste(mars_resized, (r2(ix), r2(iy)))

    # Figure 1 callouts on the wheel photo.
    callout_geom = compute_callout_geometry(draw, lay, f_pill)
    check_callout_geometry(config, lay, callout_geom, problems)
    line_shadow_width = stroke(float(F1["line_shadow_width"]))
    line_white_width = stroke(float(F1["line_width"]))
    sh_dx, sh_dy = F1["line_shadow_offset"]
    target_r = float(F1["target_radius"])

    # Leader line shadows and white lines.
    for g in callout_geom:
        ax, ay = g["attach"]
        tx, ty = g["target"]
        # Shadow line.
        sx0, sy0 = r2(ax + float(sh_dx)), r2(ay + float(sh_dy))
        sx1, sy1 = r2(tx + float(sh_dx)), r2(ty + float(sh_dy))
        draw.line(
            (sx0, sy0, sx1, sy1), fill=colors["line_shadow"], width=line_shadow_width
        )
        cap = line_shadow_width / 2.0
        for cx2, cy2 in ((sx0, sy0), (sx1, sy1)):
            draw.ellipse(
                (cx2 - cap, cy2 - cap, cx2 + cap, cy2 + cap), fill=colors["line_shadow"]
            )
        # White line.
        wx0, wy0 = r2(ax), r2(ay)
        wx1, wy1 = r2(tx), r2(ty)
        draw.line((wx0, wy0, wx1, wy1), fill=colors["line"], width=line_white_width)
        cap_w = line_white_width / 2.0
        for cx2, cy2 in ((wx0, wy0), (wx1, wy1)):
            draw.ellipse(
                (cx2 - cap_w, cy2 - cap_w, cx2 + cap_w, cy2 + cap_w),
                fill=colors["line"],
            )

    # Target markers.
    outline_w = stroke(float(F1["target_outline_width"]))
    for g in callout_geom:
        tx, ty = g["target"]
        # Soft shadow dot.
        sxp, syp = tx + float(sh_dx), ty + float(sh_dy)
        sr = target_r + 0.9
        draw.ellipse(
            (r2(sxp - sr), r2(syp - sr), r2(sxp + sr), r2(syp + sr)),
            fill=colors["line_shadow"],
        )
        cx2, cy2 = tx * SS, ty * SS
        rpx = target_r * SS
        draw.ellipse(
            (cx2 - rpx, cy2 - rpx, cx2 + rpx, cy2 + rpx),
            fill=colors["target_fill"],
            outline=colors["target_outline"],
            width=outline_w,
        )
        inner_r = target_r * 0.42 * SS
        draw.ellipse(
            (cx2 - inner_r, cy2 - inner_r, cx2 + inner_r, cy2 + inner_r),
            fill=colors["pill_fill"],
        )

    # Pill shadows, fills, and labels (ink-centered text).
    pill_shadow = float(F1["pill_shadow_offset"])
    pill_radius = r2(float(F1["pill_radius"]))
    for g in callout_geom:
        x0, y0, x1, y1 = g["pill_rect"]
        draw.rounded_rectangle(
            (
                r2(x0 + pill_shadow),
                r2(y0 + pill_shadow),
                r2(x1 + pill_shadow),
                r2(y1 + pill_shadow),
            ),
            radius=pill_radius,
            fill=colors["pill_shadow"],
        )
        draw.rounded_rectangle(
            (r2(x0), r2(y0), r2(x1), r2(y1)),
            radius=pill_radius,
            fill=colors["pill_fill"],
        )
        bbox = g["bbox"]
        tw2 = float(bbox[2] - bbox[0])
        th2 = float(bbox[3] - bbox[1])
        center_x, center_y = g["pill_center"]
        tx2 = center_x * SS - tw2 / 2.0 - float(bbox[0])
        ty2 = center_y * SS - th2 / 2.0 - float(bbox[1])
        draw.text((tx2, ty2), g["label"], font=f_pill, fill=colors["pill_text"])

    # Figure 1 right panel label.
    rx, ry, rpw, rph = lay["fig1_right_panel"]
    label_center_x, label_y = lay["fig1_label_origin"]
    draw.text(
        (r2(label_center_x), r2(label_y)),
        copy["rock_label"],
        font=f_label,
        fill=colors["label"],
        anchor="ma",
    )
    if width_1x(copy["rock_label"], f_label) > rpw - 16:
        problems.append("Figure 1 rock-impact label is wider than the right panel")
    notes.append(
        "Figure 1 right label width {:.1f} px of {:.1f} px panel".format(
            width_1x(copy["rock_label"], f_label), rpw
        )
    )

    # Figure 2: four modal columns.
    c2x, c2y, c2w, c2h = lay["fig2_card"]
    hairline_inset = int(F2["hairline_inset"])
    for hx in lay["fig2_hairlines"]:
        draw.line(
            (r2(hx), r2(c2y + hairline_inset), r2(hx), r2(c2y + c2h - hairline_inset)),
            fill=colors["column_hairline"],
            width=stroke(1.0),
        )
    columns = lay["fig2_columns"]
    for mode, col in zip(F2["modes"], columns):
        col_x, col_y, col_w, col_h = col
        center = col_x + col_w / 2.0
        draw.text(
            (r2(center), r2(c2y + int(F2["title_y_offset"]))),
            mode["title"],
            font=f_mode_title,
            fill=colors["label"],
            anchor="ma",
        )
        draw.text(
            (r2(center), r2(c2y + int(F2["subtitle_y_offset"]))),
            mode["subtitle"],
            font=f_mode_sub,
            fill=colors["mode_subtitle"],
            anchor="ma",
        )
        if width_1x(mode["title"], f_mode_title) > col_w - 10:
            problems.append(
                "Mode title '{}' is wider than its column".format(mode["title"])
            )
        if width_1x(mode["subtitle"], f_mode_sub) > col_w - 10:
            problems.append(
                "Mode subtitle '{}' is wider than its column".format(mode["subtitle"])
            )

    # Figure 3: centered full static FEA plot, Lanczos, zero aspect distortion.
    slot3 = lay["fig3_image_slot"]
    with Image.open(image_paths[config["figure3"]["image_key"]]) as plot_raw:
        plot = plot_raw.convert("RGB")
    plot_fit = fit_rect(plot.width, plot.height, slot3, even=False)
    if not rect_contains(
        (slot3[0], slot3[1], slot3[0] + slot3[2], slot3[1] + slot3[3]),
        (
            plot_fit[0],
            plot_fit[1],
            plot_fit[0] + plot_fit[2],
            plot_fit[1] + plot_fit[3],
        ),
    ):
        problems.append(
            "Figure 3 static plot fit {} exceeds its slot {}".format(plot_fit, slot3)
        )
    plot_resized = plot.resize(
        (r2(plot_fit[2]), r2(plot_fit[3])), Image.Resampling.LANCZOS
    )
    img.paste(plot_resized, (r2(plot_fit[0]), r2(plot_fit[1])))
    notes.append(
        "Figure 3 static plot scaled from {}x{} to {}x{} at ({},{}) (slot {}x{})".format(
            plot.width,
            plot.height,
            plot_fit[2],
            plot_fit[3],
            plot_fit[0],
            plot_fit[1],
            slot3[2],
            slot3[3],
        )
    )

    # Optional preview frame-0 paste into exact slots on the 2x canvas.
    fit_summary: List[str] = []
    if preview_frames is not None:
        slots = video_slots(lay)
        for key, frame in preview_frames.items():
            if key not in slots:
                problems.append("Preview frame '{}' has no target slot".format(key))
                continue
            slot = slots[key]
            fit = fit_rect(frame.width, frame.height, slot, even=True)
            if not rect_contains(
                (slot[0], slot[1], slot[0] + slot[2], slot[1] + slot[3]),
                (fit[0], fit[1], fit[0] + fit[2], fit[1] + fit[3]),
            ):
                problems.append(
                    "Preview video '{}' fit {} exceeds slot {}".format(key, fit, slot)
                )
            resized = frame.resize((r2(fit[2]), r2(fit[3])), Image.Resampling.LANCZOS)
            img.paste(resized, (r2(fit[0]), r2(fit[1])))
            fit_summary.append(
                "{} -> {}x{} at ({},{}) in slot {}".format(
                    key, fit[2], fit[3], fit[0], fit[1], slot
                )
            )
    for line in fit_summary:
        notes.append("video fit: " + line)

    # Vertical geometry sanity checks.
    for key in ("fig1_card", "fig2_card", "fig3_card"):
        cx, cy, cw_card, ch_card = lay[key]
        if cx < 0 or cy < 0 or cx + cw_card > W1 or cy + ch_card > H1:
            problems.append("Card '{}' extends outside the canvas".format(key))
    if lay["fig3_card"][1] + lay["fig3_card"][3] > H1 - 20:
        problems.append("Bottom card leaves less than 20 px bottom margin")

    out = img.resize((W1, H1), Image.Resampling.LANCZOS)
    return out, problems, notes, callout_geom


# =========================================================================
# Single-pass FFmpeg composite, output verification, QA frames
# =========================================================================


def ffmpeg_lutrgb_clamp() -> str:
    clamp = CONFIG["video"].get("near_white_clamp")
    if not clamp:
        return ""
    c = int(clamp)
    expr = "if(gte(val,{}),255,val)".format(c)
    return "lutrgb=r='{}':g='{}':b='{}'".format(expr, expr, expr)


def build_composite_command(
    lay: Dict[str, object],
    preps: Sequence[VideoPrep],
    canvas_path: Path,
    out_path: Path,
) -> Tuple[List[str], List[str]]:
    video_cfg = CONFIG["video"]
    enc = CONFIG["encode"]
    fps = int(enc["fps"])
    total_duration = float(video_cfg["target_duration"])
    total_frames = int(round(total_duration * fps))
    slots = video_slots(lay)
    clamp_filter = ffmpeg_lutrgb_clamp()

    filter_lines: List[str] = []
    overlay_lines: List[str] = []
    chain_labels: List[str] = []
    overlay_positions = []

    for idx, prep in enumerate(preps):
        slot = slots.get(prep.key)
        if slot is None:
            raise RuntimeError(
                "No target slot configured for video '{}'".format(prep.key)
            )
        crop = prep.crop
        fit = fit_rect(crop[2], crop[3], slot, even=True)
        chain = [
            "crop={}:{}:{}:{}".format(crop[2], crop[3], crop[0], crop[1]),
        ]
        if clamp_filter:
            chain.append(clamp_filter)
        chain.append(
            "loop=loop={}:size={}:start=0".format(prep.cycles - 1, prep.nb_frames)
        )
        chain.append("setpts=PTS*{:.9f}".format(prep.setpts))
        chain.append("fps={}".format(fps))
        chain.append("trim=end_frame={}".format(total_frames))
        chain.append("setpts=PTS-STARTPTS")
        chain.append(
            "scale={}:{}:flags={}".format(fit[2], fit[3], video_cfg["scale_flags"])
        )
        chain.append("setsar=1")
        chain.append("format=rgb24")
        label = "v{}".format(idx)
        chain_labels.append(label)
        filter_lines.append("[{}:v]{}[{}]".format(idx + 1, ",".join(chain), label))
        overlay_positions.append(
            (
                prep.key,
                slot,
                fit,
                (fit[0] + (slot[2] - fit[2]) // 2, fit[1] + (slot[3] - fit[3]) // 2),
            )
        )

    filter_lines.append("[0:v]format=rgb24[base]")
    current = "base"
    for idx, (prep, (key, slot, fit, _pos)) in enumerate(zip(preps, overlay_positions)):
        out_label = "ov{}".format(idx)
        # fit_rect already centers inside the slot with even alignment; use fit origin directly.
        overlay_x, overlay_y = fit[0], fit[1]
        filter_lines.append(
            "[{}][v{}]overlay={}:{}:shortest=1:format=rgb[{}]".format(
                current, idx, overlay_x, overlay_y, out_label
            )
        )
        overlay_lines.append(
            "{}: crop {}x{} at ({},{}) -> scale {}x{} -> overlay at ({}, {}) inside slot {}".format(
                key,
                crop[2],
                crop[3],
                crop[0],
                crop[1],
                fit[2],
                fit[3],
                overlay_x,
                overlay_y,
                slot,
            )
        )
        current = out_label

    cmd: List[str] = [
        "ffmpeg",
        "-hide_banner",
        "-loglevel",
        "warning",
        "-y",
        "-loop",
        "1",
        "-framerate",
        str(fps),
        "-i",
        str(canvas_path),
    ]
    for prep in preps:
        cmd.extend(["-i", str(prep.path)])
    cmd.extend(
        [
            "-filter_complex",
            ";".join(filter_lines),
            "-map",
            "[{}]".format(current),
            "-c:v",
            str(enc["codec"]),
            "-profile:v",
            str(enc["profile"]),
            "-level:v",
            str(enc["level"]),
            "-crf",
            str(enc["crf"]),
            "-preset",
            str(enc["preset"]),
            "-pix_fmt",
            str(enc["pix_fmt"]),
            "-r",
            str(enc["fps"]),
            "-t",
            str(enc["duration"]),
            "-movflags",
            str(enc["movflags"]),
        ]
    )
    if not enc.get("audio", False):
        cmd.append("-an")
    cmd.append(str(out_path))
    return cmd, filter_lines + overlay_lines


def run_composite(
    lay: Dict[str, object], preps: Sequence[VideoPrep], canvas_path: Path
) -> None:
    out_path = Path(CONFIG["outputs"]["video_mp4"])
    cmd, summary = build_composite_command(lay, preps, canvas_path, out_path)
    print()
    print(
        "Single-pass FFmpeg filter_complex composite (canvas + {} video inputs):".format(
            len(preps)
        )
    )
    for line in summary:
        print("   " + line)
    t0 = time.perf_counter()
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    elapsed = time.perf_counter() - t0
    stderr_text = proc.stderr.decode("utf-8", errors="replace").strip()
    if proc.returncode != 0:
        print("FFmpeg failed with exit code {}".format(proc.returncode))
        if stderr_text:
            print(stderr_text)
        raise SystemExit(1)
    if stderr_text:
        print("FFmpeg warnings:")
        print(stderr_text)
    print("FFmpeg composite finished in {:.2f} s -> {}".format(elapsed, out_path))


def verify_output_video() -> bool:
    path = Path(CONFIG["outputs"]["video_mp4"])
    ver = CONFIG["verification"]
    print()
    print("Validating final MP4 with ffprobe: {}".format(path))
    args = [
        "ffprobe",
        "-v",
        "error",
        "-show_entries",
        "stream=index,codec_type,codec_name,profile,level,width,height,pix_fmt,r_frame_rate,avg_frame_rate,nb_frames,duration:format=duration",
        "-of",
        "json",
        str(path),
    ]
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0:
        print(
            "ffprobe failed: {}".format(proc.stderr.decode("utf-8", errors="replace"))
        )
        return False
    data = json.loads(proc.stdout.decode("utf-8"))
    streams = data.get("streams", [])
    video_streams = [s for s in streams if s.get("codec_type") == "video"]
    audio_streams = [s for s in streams if s.get("codec_type") == "audio"]
    if not video_streams:
        print("[FAIL] no video stream found")
        return False
    v = video_streams[0]
    duration = float(data.get("format", {}).get("duration") or v.get("duration") or 0.0)
    nb_frames = (
        int(v.get("nb_frames", 0)) if str(v.get("nb_frames", "")).isdigit() else None
    )
    profile = str(v.get("profile", ""))
    level = v.get("level")

    checks: List[Tuple[str, bool, str]] = []
    checks.append(
        (
            "resolution == {}x{}".format(ver["expected_width"], ver["expected_height"]),
            int(v.get("width", 0)) == int(ver["expected_width"])
            and int(v.get("height", 0)) == int(ver["expected_height"]),
            "observed {}x{}".format(v.get("width"), v.get("height")),
        )
    )
    checks.append(
        (
            "codec == {}".format(ver["expected_codec"]),
            str(v.get("codec_name")) == str(ver["expected_codec"]),
            "observed {}".format(v.get("codec_name")),
        )
    )
    checks.append(
        (
            "profile == {} and level == {}".format(
                ver["expected_profile"], ver["expected_level"]
            ),
            profile.lower() == str(ver["expected_profile"]).lower()
            and int(level) == int(ver["expected_level"]),
            "observed profile={} level={}".format(profile, level),
        )
    )
    checks.append(
        (
            "pix_fmt == {}".format(ver["expected_pix_fmt"]),
            str(v.get("pix_fmt")) == str(ver["expected_pix_fmt"]),
            "observed {}".format(v.get("pix_fmt")),
        )
    )
    checks.append(
        (
            "frame rate == {}".format(ver["expected_fps"]),
            str(v.get("r_frame_rate")) == str(ver["expected_fps"])
            and str(v.get("avg_frame_rate")) == str(ver["expected_fps"]),
            "observed r={} avg={}".format(
                v.get("r_frame_rate"), v.get("avg_frame_rate")
            ),
        )
    )
    tol = float(ver["duration_tolerance"])
    expected_duration = float(ver["expected_duration"])
    checks.append(
        (
            "duration == {:.3f} s +/- {:.2f} s".format(expected_duration, tol),
            abs(duration - expected_duration) <= tol,
            "observed {:.6f} s".format(duration),
        )
    )
    checks.append(
        (
            "frame count == {}".format(ver["expected_frames"]),
            nb_frames == int(ver["expected_frames"]),
            "observed {}".format(nb_frames),
        )
    )
    checks.append(
        (
            "audio streams == {}".format(ver["expected_audio_streams"]),
            len(audio_streams) == int(ver["expected_audio_streams"]),
            "observed {}".format(len(audio_streams)),
        )
    )
    checks.append(
        (
            "video streams == 1",
            len(video_streams) == 1,
            "observed {}".format(len(video_streams)),
        )
    )

    all_ok = True
    for name, ok, detail in checks:
        print("   [{}] {} ({})".format("PASS" if ok else "FAIL", name, detail))
        if not ok:
            all_ok = False
    return all_ok


def extract_qa_frames() -> bool:
    video_path = Path(CONFIG["outputs"]["video_mp4"])
    print()
    print("Extracting QA verification frames:")
    all_ok = True
    for item in CONFIG["outputs"]["qa_frames"]:
        t = float(item["time"])
        out_path = Path(item["path"])
        args = [
            "ffmpeg",
            "-hide_banner",
            "-v",
            "error",
            "-y",
            "-ss",
            "{:.3f}".format(t),
            "-i",
            str(video_path),
            "-frames:v",
            "1",
            str(out_path),
        ]
        proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if proc.returncode != 0 or not out_path.is_file():
            print(
                "   [FAIL] t={:.1f}s: {}".format(
                    t, proc.stderr.decode("utf-8", errors="replace")
                )
            )
            all_ok = False
            continue
        with Image.open(out_path) as frame:
            size = frame.size
        ok = size == (
            int(CONFIG["verification"]["expected_width"]),
            int(CONFIG["verification"]["expected_height"]),
        )
        print(
            "   [{}] t={:.1f}s -> {} ({}x{})".format(
                "PASS" if ok else "FAIL", t, out_path, size[0], size[1]
            )
        )
        if not ok:
            all_ok = False
    return all_ok


# =========================================================================
# Entry point
# =========================================================================


def print_environment_summary() -> None:
    print("Fonts:")
    for key in (
        "serif_bold",
        "serif_regular",
        "serif_italic",
        "sans_bold",
        "sans_regular",
    ):
        print("   {:<13} -> {}".format(key, resolve_font_path(key)))


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Build the 1440x1800 LinkedIn infographic MP4 for the Mars Rover Titanium C-Spring Wheel."
    )
    parser.add_argument(
        "mode",
        nargs="?",
        default="build",
        choices=["preview", "build"],
        help="'preview' writes rover_wheel_preview.png only; default 'build' writes the canvas, MP4, and QA frames.",
    )
    args = parser.parse_args(argv)
    mode = args.mode
    start_time = time.perf_counter()

    print("=" * 86)
    print(
        "Mars Rover Titanium C-Spring Wheel - LinkedIn Infographic Builder ({} mode)".format(
            mode
        )
    )
    print("=" * 86)

    if not check_dependencies():
        return 1
    print()
    if not check_required_inputs():
        return 1
    print()
    print_environment_summary()

    print()
    print(
        "Probing simulation videos, detecting bottom black bars, and computing loop schedules..."
    )
    try:
        preps = prepare_videos(need_frames=(mode == "preview"))
    except Exception as exc:
        print("ERROR while preparing videos: {}".format(exc))
        return 1
    print_verification_table(preps)

    if mode == "preview":
        for p in preps:
            if p.ring_min < 250:
                print(
                    "WARNING: {} frame-0 border ring minimum is {} (below 250); check for a visible box edge".format(
                        p.key, p.ring_min
                    )
                )

    print()
    print(
        "4. Rendering layout at {}x{} ({}x supersample) and downsampling to {}x{}...".format(
            int(CONFIG["canvas"]["width"]),
            int(CONFIG["canvas"]["height"]),
            SS,
            int(CONFIG["canvas"]["width"]),
            int(CONFIG["canvas"]["height"]),
        )
    )
    lay = compute_layout(CONFIG)
    if mode == "preview":
        preview_frames = {p.key: p.frame0 for p in preps if p.frame0 is not None}
        poster, problems, notes, callout_geom = render_poster(
            CONFIG, lay, preview_frames=preview_frames
        )
        out_path = Path(CONFIG["outputs"]["preview_png"])
        out_path.parent.mkdir(parents=True, exist_ok=True)
        poster.save(out_path, format="PNG")
        print(
            "   Saved preview: {} ({}x{})".format(out_path, poster.width, poster.height)
        )
        print("   Callout geometry (1x panel coordinates):")
        for g in callout_geom:
            rect = g["pill_rect"]
            print(
                "     {:<28} target=({:.1f},{:.1f}) pill=({:.1f},{:.1f})-({:.1f},{:.1f}) attach=({:.1f},{:.1f})".format(
                    g["label"],
                    g["target"][0],
                    g["target"][1],
                    rect[0],
                    rect[1],
                    rect[2],
                    rect[3],
                    g["attach"][0],
                    g["attach"][1],
                )
            )
    else:
        poster, problems, notes, callout_geom = render_poster(
            CONFIG, lay, preview_frames=None
        )
        out_path = Path(CONFIG["outputs"]["canvas_png"])
        out_path.parent.mkdir(parents=True, exist_ok=True)
        poster.save(out_path, format="PNG")
        print(
            "   Saved static canvas: {} ({}x{})".format(
                out_path, poster.width, poster.height
            )
        )

    for note in notes:
        print("   note: " + note)

    if problems:
        print()
        print("LAYOUT CHECKS: FAILED ({} problem(s))".format(len(problems)))
        for problem in problems:
            print("   - " + problem)
        return 1
    print(
        "   Layout checks: OK (text fits, callout pills and inset clear, leader lines valid)"
    )

    if mode == "preview":
        print()
        print(
            "Preview build finished in {:.2f} s (layout + frame-0 paste only).".format(
                time.perf_counter() - start_time
            )
        )
        return 0

    print()
    run_composite(lay, preps, out_path)
    ok_verify = verify_output_video()
    ok_qa = extract_qa_frames()
    print()
    if not ok_verify or not ok_qa:
        print("VERIFICATION: FAILED")
        return 1
    print("VERIFICATION: PASSED")
    print("Final MP4: {}".format(CONFIG["outputs"]["video_mp4"]))
    print("Total build time: {:.2f} s".format(time.perf_counter() - start_time))
    return 0


if __name__ == "__main__":
    sys.exit(main())
