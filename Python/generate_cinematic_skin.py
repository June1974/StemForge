"""
Generate cinematic VST3 background and logo images for the Obsidian plugin.
"""

import random
from PIL import Image, ImageDraw, ImageFont, ImageFilter

# ── Paths ──────────────────────────────────────────────────────────────
BG_PATH   = r"C:\Users\Hp Zenbook\Forge\Resources\cinematic_background.png"
LOGO_PATH = r"C:\Users\Hp Zenbook\Forge\Resources\cinematic_logo.png"

# ── Colours ────────────────────────────────────────────────────────────
BASE_TOP    = (10, 14, 23)     # #0a0e17
BASE_BOTTOM = (4, 6, 10)      # near-black
GOLD        = (201, 149, 60)   # #c9953c
GRID_COLOR  = (20, 26, 40)    # very faint blue-grey for grid lines

# ── Background (900 x 600) ────────────────────────────────────────────
WIDTH, HEIGHT = 900, 600

img = Image.new("RGB", (WIDTH, HEIGHT))
draw = ImageDraw.Draw(img)

# 1. Vertical gradient  (top → bottom)
for y in range(HEIGHT):
    t = y / (HEIGHT - 1)
    r = int(BASE_TOP[0] + (BASE_BOTTOM[0] - BASE_TOP[0]) * t)
    g = int(BASE_TOP[1] + (BASE_BOTTOM[1] - BASE_TOP[1]) * t)
    b = int(BASE_TOP[2] + (BASE_BOTTOM[2] - BASE_TOP[2]) * t)
    draw.line([(0, y), (WIDTH - 1, y)], fill=(r, g, b))

# 2. Subtle geometric grid lines
for x in range(0, WIDTH, 60):
    draw.line([(x, 0), (x, HEIGHT)], fill=GRID_COLOR, width=1)
for y in range(0, HEIGHT, 60):
    draw.line([(0, y), (WIDTH, y)], fill=GRID_COLOR, width=1)

# 3. Film-grain noise overlay (low opacity)
random.seed(42)
noise = Image.new("RGB", (WIDTH, HEIGHT))
noise_pixels = noise.load()
for y in range(HEIGHT):
    for x in range(WIDTH):
        v = random.randint(-8, 8)
        noise_pixels[x, y] = (128 + v, 128 + v, 128 + v)

# Blend noise at ~6 % opacity  (overlay via lerp toward 128-grey noise)
bg_pixels = img.load()
for y in range(HEIGHT):
    for x in range(WIDTH):
        br, bg_, bb = bg_pixels[x, y]
        nr, ng, nb = noise_pixels[x, y]
        alpha = 0.06
        br = int(br * (1 - alpha) + nr * alpha)
        bg_ = int(bg_ * (1 - alpha) + ng * alpha)
        bb = int(bb * (1 - alpha) + nb * alpha)
        bg_pixels[x, y] = (br, bg_, bb)

# 4. Subtle radial vignette (darken corners)
vignette = Image.new("L", (WIDTH, HEIGHT), 0)
vign_draw = ImageDraw.Draw(vignette)
cx, cy = WIDTH // 2, HEIGHT // 2
max_r = ((cx ** 2 + cy ** 2) ** 0.5)
for y in range(HEIGHT):
    for x in range(WIDTH):
        dist = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5
        factor = min(dist / max_r, 1.0)
        # darken edges by up to 40 brightness units
        vignette.putpixel((x, y), int(255 - factor * 100))

# Apply vignette
from PIL import ImageChops
img = ImageChops.multiply(img, Image.merge("RGB", [vignette, vignette, vignette]))

# Re-acquire draw after composite
draw = ImageDraw.Draw(img)

# 5. Gold header separator line
draw.line([(0, 58), (WIDTH, 58)], fill=GOLD, width=2)

# 6. Very subtle secondary gold line at lower opacity (decorative)
faint_gold = (GOLD[0] // 4, GOLD[1] // 4, GOLD[2] // 4)
draw.line([(0, 60), (WIDTH, 60)], fill=faint_gold, width=1)

img.save(BG_PATH)
print(f"Background saved to {BG_PATH}  ({img.size[0]}x{img.size[1]})")


# ── Logo (120 x 40, transparent) ──────────────────────────────────────
LOGO_W, LOGO_H = 120, 40
logo = Image.new("RGBA", (LOGO_W, LOGO_H), (0, 0, 0, 0))
logo_draw = ImageDraw.Draw(logo)

# Try to use a clean sans-serif font; fall back to default
font = None
FONT_SIZE = 22
for path in [
    "C:/Windows/Fonts/calibrib.ttf",   # Calibri Bold
    "C:/Windows/Fonts/arialbd.ttf",     # Arial Bold
    "C:/Windows/Fonts/segoeui.ttf",     # Segoe UI
]:
    try:
        font = ImageFont.truetype(path, FONT_SIZE)
        break
    except OSError:
        continue

if font is None:
    font = ImageFont.load_default()

text = "OBSIDIAN"
bbox = logo_draw.textbbox((0, 0), text, font=font)
tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
tx = (LOGO_W - tw) // 2
ty = (LOGO_H - th) // 2 - bbox[1]  # compensate for ascender offset
logo_draw.text((tx, ty), text, fill=(*GOLD, 255), font=font)

logo.save(LOGO_PATH)
print(f"Logo saved to {LOGO_PATH}  ({logo.size[0]}x{logo.size[1]})")
