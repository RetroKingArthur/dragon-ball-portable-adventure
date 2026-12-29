#!/usr/bin/env python3
"""Draws the icon and the background that the menu of the PSP shows: our own drawing, nothing from the game.

    python3 Tools/PSP/pictures.py

Writes src/Platform/PSP/Pictures/icon.png (144 x 80) and background.png (480 x 272); both are in git. Needs Pillow.
"""
import pathlib

from PIL import Image, ImageDraw, ImageFont

OUT = pathlib.Path(__file__).resolve().parents[2] / "src/Platform/PSP/Pictures"
FINE = 4  # drawn larger, then made smaller: smooth edges
SKY, LOW_SKY = (24, 78, 168), (150, 206, 244)
CLOUD, SHADE = (255, 206, 72), (236, 160, 36)


def sky(width, height):
    image = Image.new("RGB", (width, height))
    draw = ImageDraw.Draw(image)
    for y in range(height):
        part = y / (height - 1)
        draw.line([(0, y), (width, y)], tuple(round(a + (b - a) * part) for a, b in zip(SKY, LOW_SKY)))
    return image


def cloud(draw, x, y, size):
    """A golden cloud with a tail, `x` and `y`: its middle"""
    puffs = [(-0.62, 0.10, 0.30), (-0.25, -0.12, 0.38), (0.20, -0.18, 0.42), (0.60, 0.06, 0.32), (0.0, 0.16, 0.36), (-1.0, 0.22, 0.16), (-1.24, 0.29, 0.09)]
    for colour, down in ((SHADE, 0.07), (CLOUD, 0.0)):
        for at_x, at_y, radius in puffs:
            r = radius * size
            draw.ellipse([x + at_x * size - r, y + (at_y + down) * size - r, x + at_x * size + r, y + (at_y + down) * size + r], colour)


def make(name, width, height, middle, size, text, text_size, text_y):
    image = sky(width * FINE, height * FINE)
    draw = ImageDraw.Draw(image)
    cloud(draw, middle[0] * FINE, middle[1] * FINE, size * FINE)
    if text:
        font = ImageFont.load_default(text_size * FINE)
        draw.multiline_text((width * FINE / 2, text_y * FINE), text, "white", font, anchor="mm", align="center", stroke_width=FINE, stroke_fill=(16, 40, 96))
    image.resize((width, height), Image.LANCZOS).save(OUT / name, optimize=True)


OUT.mkdir(parents=True, exist_ok=True)
make("icon.png", 144, 80, (74, 30), 27, "ADVANCED\nADVENTURE", 14, 59)
make("background.png", 480, 272, (330, 120), 90, "", 0, 0)
