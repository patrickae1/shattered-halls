#!/usr/bin/env python3
"""
Deterministic procedural asset generator for Shattered Halls (Nightwood Manor).
Creates original, zero-copyright 512x512 seamless Victorian PBR textures (PNG)
and 22050Hz 16-bit mono atmospheric horror audio (WAV).
Uses only Python stdlib + Pillow (PIL).
"""

import math
import os
import random
import struct
import wave
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TEX_DIR = os.path.join(ROOT, "Content", "Textures", "Raw")
AUD_DIR = os.path.join(ROOT, "Content", "Audio", "Raw")


def clamp_byte(v):
    return max(0, min(255, int(v)))


def value_noise_2d(x, y, period, seed):
    xi = int(math.floor(x)) % period
    yi = int(math.floor(y)) % period
    xf = x - math.floor(x)
    yf = y - math.floor(y)
    u = xf * xf * (3.0 - 2.0 * xf)
    v = yf * yf * (3.0 - 2.0 * yf)

    def h(ix, iy):
        n = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
        n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
        return ((n ^ (n >> 16)) & 0xFFFF) / 65535.0

    x1 = (xi + 1) % period
    y1 = (yi + 1) % period
    aa = h(xi, yi)
    ba = h(x1, yi)
    ab = h(xi, y1)
    bb = h(x1, y1)
    return (aa * (1 - u) + ba * u) * (1 - v) + (ab * (1 - u) + bb * u) * v


def fbm_periodic(x, y, base_period=8, octaves=4, seed=1):
    total = 0.0
    amp = 0.5
    freq = 1
    norm = 0.0
    for o in range(octaves):
        total += value_noise_2d(x * freq, y * freq, base_period * freq, seed + o * 17) * amp
        norm += amp
        amp *= 0.5
        freq *= 2
    return total / norm


def height_to_normal(height, size, strength=2.5):
    img = Image.new("RGB", (size, size))
    px = img.load()
    for y in range(size):
        ym = (y - 1) % size
        yp = (y + 1) % size
        for x in range(size):
            xm = (x - 1) % size
            xp = (x + 1) % size
            dx = (height[y * size + xp] - height[y * size + xm]) * strength
            dy = (height[yp * size + x] - height[ym * size + x]) * strength
            dz = 1.0
            inv = 1.0 / math.sqrt(dx * dx + dy * dy + dz * dz)
            nx = (-dx * inv * 0.5 + 0.5) * 255.0
            ny = (-dy * inv * 0.5 + 0.5) * 255.0
            nz = (dz * inv * 0.5 + 0.5) * 255.0
            px[x, y] = (clamp_byte(nx), clamp_byte(ny), clamp_byte(nz))
    return img


def generate_oak_planks(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    height = [0.0] * (size * size)
    plank_h = size // 8
    for y in range(size):
        plank_idx = y // plank_h
        ly = (y % plank_h) / float(plank_h)
        seam_y = 1.0 if (y % plank_h in (0, 1, plank_h - 1)) else 0.0
        joint_x = ((plank_idx * 173 + 91) % size)
        for x in range(size):
            seam_x = 1.0 if abs((x - joint_x) % size) <= 1 else 0.0
            u = x / float(size)
            v = y / float(size)
            grain = math.sin((v * 48.0 + fbm_periodic(u * 4.0, v * 12.0, 16, 3, seed=11 + plank_idx) * 6.5) * math.pi)
            grain = 0.5 + 0.5 * grain
            base_var = ((plank_idx * 37) % 19 - 9) * 1.4
            damp = fbm_periodic(u * 6.0, v * 6.0, 6, 3, seed=44)
            seam = max(seam_y, seam_x)
            # Subtle iron nails near plank joints
            nail = 0.0
            if (abs((x - (joint_x + 12)) % size) <= 2 or abs((x - (joint_x - 12)) % size) <= 2) and (abs(ly - 0.25) < 0.045 or abs(ly - 0.75) < 0.045):
                nail = 1.0

            tone = 0.55 + 0.35 * grain - 0.22 * damp - 0.45 * seam
            r = (82 + base_var) * tone
            g = (54 + base_var * 0.7) * tone
            b = (36 + base_var * 0.4) * tone
            if nail > 0.5:
                r, g, b = 30, 28, 28
            px[x, y] = (clamp_byte(r), clamp_byte(g), clamp_byte(b))
            height[y * size + x] = max(0.0, 0.7 + 0.22 * grain - 0.55 * seam - 0.25 * nail)

    diff.save(os.path.join(TEX_DIR, "T_OakPlanks_D.png"))
    height_to_normal(height, size, 3.0).save(os.path.join(TEX_DIR, "T_OakPlanks_N.png"))


def generate_damask_wallpaper(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    height = [0.0] * (size * size)
    for y in range(size):
        v = y / float(size)
        for x in range(size):
            u = x / float(size)
            # Repeating Victorian diamond-floral motif
            sx = math.cos(u * math.pi * 8.0)
            sy = math.cos(v * math.pi * 8.0)
            diamond = math.exp(-3.5 * abs(abs(sx) + abs(sy) - 0.9))
            medallion = max(0.0, math.sin(u * math.pi * 16.0) * math.sin(v * math.pi * 16.0))
            motif = max(diamond * 0.85, medallion * 0.65)
            decay = fbm_periodic(u * 5.0, v * 5.0, 5, 4, seed=77)
            stain = max(0.0, decay - 0.56) * 2.1

            # Faded deep slate-burgundy Victorian palette
            r = 58 + motif * 28 - stain * 26
            g = 36 + motif * 16 - stain * 12
            b = 42 + motif * 18 - stain * 16
            px[x, y] = (clamp_byte(r), clamp_byte(g), clamp_byte(b))
            height[y * size + x] = 0.5 + motif * 0.35 - stain * 0.25

    diff.save(os.path.join(TEX_DIR, "T_DamaskWallpaper_D.png"))
    height_to_normal(height, size, 2.2).save(os.path.join(TEX_DIR, "T_DamaskWallpaper_N.png"))


def generate_wainscot_wood(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    panel_w = size // 4
    for y in range(size):
        v = y / float(size)
        for x in range(size):
            lx = (x % panel_w) / float(panel_w)
            u = x / float(size)
            frame_x = min(lx, 1.0 - lx)
            frame_y = min(v, 1.0 - v)
            bevel = 0.0
            if frame_x < 0.08 or frame_y < 0.08:
                bevel = -0.18
            elif 0.13 < frame_x < 0.18 or 0.13 < frame_y < 0.18:
                bevel = 0.20
            grain = fbm_periodic(u * 8.0, v * 3.0, 8, 3, seed=93)
            tone = 0.72 + 0.35 * grain + bevel
            px[x, y] = (clamp_byte(66 * tone), clamp_byte(42 * tone), clamp_byte(28 * tone))
    diff.save(os.path.join(TEX_DIR, "T_WainscotWood_D.png"))


def generate_basement_stone(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    height = [0.0] * (size * size)
    rows = 8
    cols = 4
    row_h = size // rows
    col_w = size // cols
    for y in range(size):
        row = y // row_h
        ly = y % row_h
        offset = (col_w // 2) if (row % 2 == 1) else 0
        mortar_y = 1.0 if ly < 5 else 0.0
        for x in range(size):
            sx = (x + offset) % size
            lx = sx % col_w
            mortar_x = 1.0 if lx < 5 else 0.0
            mortar = max(mortar_x, mortar_y)
            u = x / float(size)
            v = y / float(size)
            n = fbm_periodic(u * 8.0, v * 8.0, 8, 4, seed=123)
            moss = max(0.0, fbm_periodic(u * 6.0, v * 6.0, 6, 3, seed=211) - 0.58) * 2.2
            tone = 0.55 + 0.45 * n - 0.42 * mortar
            r = 88 * tone - moss * 14
            g = 94 * tone + moss * 18
            b = 102 * tone - moss * 10
            px[x, y] = (clamp_byte(r), clamp_byte(g), clamp_byte(b))
            height[y * size + x] = max(0.0, 0.72 + 0.25 * n - 0.6 * mortar)

    diff.save(os.path.join(TEX_DIR, "T_BasementStone_D.png"))
    height_to_normal(height, size, 3.6).save(os.path.join(TEX_DIR, "T_BasementStone_N.png"))


def generate_persian_rug(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    for y in range(size):
        v = y / float(size)
        for x in range(size):
            u = x / float(size)
            edge = min(u, 1.0 - u, v, 1.0 - v)
            weave = 0.92 + 0.12 * math.sin(x * 1.6) * math.sin(y * 1.6)
            wear = fbm_periodic(u * 6.0, v * 6.0, 6, 3, seed=303)
            dx = abs(u - 0.5)
            dy = abs(v - 0.5)
            center_diamond = (dx * 1.6 + dy * 1.2) < 0.34
            border = (edge > 0.04 and edge < 0.11) or (0.14 < edge < 0.17)
            gold_trim = (0.105 < edge < 0.12) or (0.165 < edge < 0.18) or abs((dx * 1.6 + dy * 1.2) - 0.34) < 0.015

            if gold_trim:
                r, g, b = 152, 118, 62
            elif border:
                r, g, b = 34, 42, 54
            elif center_diamond:
                r, g, b = 48, 32, 36
            else:
                r, g, b = 104, 28, 30

            fade = weave * (0.72 + 0.32 * wear)
            px[x, y] = (clamp_byte(r * fade), clamp_byte(g * fade), clamp_byte(b * fade))
    diff.save(os.path.join(TEX_DIR, "T_PersianRug_D.png"))


def generate_plaster_ceiling(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    for y in range(size):
        v = y / float(size)
        for x in range(size):
            u = x / float(size)
            n = fbm_periodic(u * 7.0, v * 7.0, 7, 4, seed=409)
            crack_field = abs(fbm_periodic(u * 12.0, v * 12.0, 12, 3, seed=501) - 0.5)
            crack = 1.0 if crack_field < 0.008 else 0.0
            tone = 0.65 + 0.25 * n - 0.45 * crack
            px[x, y] = (clamp_byte(116 * tone), clamp_byte(110 * tone), clamp_byte(100 * tone))
    diff.save(os.path.join(TEX_DIR, "T_PlasterCeiling_D.png"))


def generate_brass_metal(size=512):
    diff = Image.new("RGB", (size, size))
    px = diff.load()
    for y in range(size):
        v = y / float(size)
        for x in range(size):
            u = x / float(size)
            streak = fbm_periodic(u * 16.0, v * 4.0, 16, 3, seed=607)
            tarnish = max(0.0, fbm_periodic(u * 5.0, v * 5.0, 5, 3, seed=619) - 0.55) * 1.8
            tone = 0.72 + 0.3 * streak - 0.38 * tarnish
            px[x, y] = (clamp_byte(168 * tone), clamp_byte(134 * tone), clamp_byte(68 * tone))
    diff.save(os.path.join(TEX_DIR, "T_BrassMetal_D.png"))


def write_wav(filename, samples, sample_rate=22050):
    path = os.path.join(AUD_DIR, filename)
    with wave.open(path, "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        frames = bytearray()
        for s in samples:
            val = max(-32767, min(32767, int(s * 32767.0)))
            frames += struct.pack("<h", val)
        wf.writeframes(bytes(frames))


def generate_audio(sr=22050):
    rng = random.Random(1912)

    # 1. Floor creak
    n = int(sr * 0.85)
    s = []
    phase = 0.0
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n))) ** 0.7
        freq = 165.0 + 75.0 * math.sin(t * 7.5) + 45.0 * t
        phase += 2.0 * math.pi * freq / sr
        creak = math.sin(phase) + 0.45 * math.sin(phase * 2.13) + 0.12 * rng.uniform(-1, 1)
        s.append(0.35 * env * creak)
    write_wav("SFX_FloorCreak.wav", s, sr)

    # 2. Wood footstep
    n = int(sr * 0.28)
    s = []
    for i in range(n):
        t = i / float(sr)
        env = math.exp(-26.0 * t)
        thud = math.sin(2.0 * math.pi * (95.0 - 45.0 * t) * t)
        click = math.sin(2.0 * math.pi * 410.0 * t) * math.exp(-60.0 * t)
        s.append(0.55 * env * (thud + 0.4 * click + 0.18 * rng.uniform(-1, 1)))
    write_wav("SFX_FootstepWood.wav", s, sr)

    # 3. Grandfather clock tick-tock
    n = int(sr * 1.2)
    s = []
    for i in range(n):
        t = i / float(sr)
        val = 0.0
        if t < 0.09:
            val += math.exp(-75.0 * t) * (math.sin(2 * math.pi * 1180 * t) + 0.5 * math.sin(2 * math.pi * 420 * t))
        elif 0.6 <= t < 0.69:
            dt = t - 0.6
            val += math.exp(-75.0 * dt) * (math.sin(2 * math.pi * 920 * dt) + 0.5 * math.sin(2 * math.pi * 360 * dt))
        s.append(0.45 * val)
    write_wav("SFX_ClockTick.wav", s, sr)

    # 4. Distant three knocks on oak door
    n = int(sr * 1.5)
    s = []
    knocks = [0.05, 0.42, 0.80]
    for i in range(n):
        t = i / float(sr)
        val = 0.0
        for kt in knocks:
            dt = t - kt
            if 0.0 <= dt < 0.25:
                val += math.exp(-28.0 * dt) * (math.sin(2 * math.pi * 125 * dt) + 0.35 * math.sin(2 * math.pi * 245 * dt))
        s.append(0.55 * val)
    write_wav("SFX_DistantKnock.wav", s, sr)

    # 5. Whisper bed
    n = int(sr * 2.2)
    s = []
    lp = 0.0
    prev = 0.0
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n))) * (0.65 + 0.35 * math.sin(t * 9.0))
        raw = rng.uniform(-1.0, 1.0)
        lp = 0.85 * lp + 0.15 * raw
        bp = lp - 0.8 * prev
        prev = lp
        s.append(0.32 * env * bp)
    write_wav("SFX_WhisperBed.wav", s, sr)

    # 6. Dismantle wood
    n = int(sr * 0.65)
    s = []
    for i in range(n):
        t = i / float(sr)
        burst = math.exp(-10.0 * t) * (1.0 + 0.5 * math.sin(t * 60.0))
        crack = math.sin(2 * math.pi * (220 - 110 * t) * t)
        s.append(0.42 * burst * (0.45 * crack + 0.55 * rng.uniform(-1, 1)))
    write_wav("SFX_DismantleWood.wav", s, sr)

    # 7. Craft / build chime & mallet
    n = int(sr * 0.5)
    s = []
    for i in range(n):
        t = i / float(sr)
        mallet = math.exp(-32.0 * t) * math.sin(2 * math.pi * 140 * t)
        clink = math.exp(-14.0 * max(0.0, t - 0.08)) * math.sin(2 * math.pi * 880 * t) if t > 0.08 else 0.0
        s.append(0.45 * (mallet + 0.5 * clink))
    write_wav("SFX_CraftBuild.wav", s, sr)

    # 8. Door creak
    n = int(sr * 1.1)
    s = []
    phase = 0.0
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n))) ** 0.6
        freq = 92.0 + 38.0 * math.sin(t * 4.5) - 20.0 * t
        phase += 2.0 * math.pi * freq / sr
        s.append(0.32 * env * (math.sin(phase) + 0.6 * math.sin(phase * 2.7)))
    write_wav("SFX_DoorCreak.wav", s, sr)

    # 9. Hollow rasp
    n = int(sr * 1.6)
    s = []
    lp = 0.0
    for i in range(n):
        t = i / float(sr)
        env = math.sin(math.pi * (i / float(n)))
        growl = math.sin(2 * math.pi * (58.0 + 6.0 * math.sin(t * 3.1)) * t)
        noise = rng.uniform(-1.0, 1.0)
        lp = 0.90 * lp + 0.10 * noise
        s.append(0.45 * env * (0.45 * growl + 0.85 * lp))
    write_wav("SFX_HollowRasp.wav", s, sr)

    # 10. Marionette wooden joint clack
    n = int(sr * 0.45)
    s = []
    hits = [0.0, 0.11, 0.23, 0.31]
    for i in range(n):
        t = i / float(sr)
        val = 0.0
        for h in hits:
            dt = t - h
            if 0.0 <= dt < 0.08:
                val += math.exp(-75.0 * dt) * (math.sin(2 * math.pi * 680 * dt) + 0.6 * math.sin(2 * math.pi * 1240 * dt))
        s.append(0.42 * val)
    write_wav("SFX_MarionetteClack.wav", s, sr)

    # 11. Loopable night wind & window rain (6s)
    dur = 6.0
    n = int(sr * dur)
    s = []
    lp1 = 0.0
    lp2 = 0.0
    for i in range(n):
        t = i / float(sr)
        wind_mod = 0.55 + 0.35 * math.sin(2 * math.pi * t / dur) + 0.18 * math.sin(2 * math.pi * 2 * t / dur)
        raw = rng.uniform(-1.0, 1.0)
        lp1 = 0.985 * lp1 + 0.015 * raw  # low wind howl
        lp2 = 0.72 * lp2 + 0.28 * raw    # rain hiss
        s.append(0.28 * (lp1 * 4.5 * wind_mod + 0.24 * lp2))
    write_wav("AMB_NightWindRain.wav", s, sr)

    # 12. Loopable haunting D-minor sparse piano/cello motif (8s)
    dur = 8.0
    n = int(sr * dur)
    # D2 cello drone + sparse piano notes (D4, F4, E4, C#4, A3)
    notes = [
        (0.2, 293.66, 2.2),
        (2.0, 349.23, 2.0),
        (3.8, 329.63, 2.1),
        (5.5, 277.18, 2.3),
        (6.8, 220.00, 1.8),
    ]
    s = []
    for i in range(n):
        t = i / float(sr)
        cello = (0.14 * math.sin(2 * math.pi * 73.42 * t) + 0.07 * math.sin(2 * math.pi * 110.0 * t)) * (0.75 + 0.25 * math.sin(2 * math.pi * t / dur))
        piano = 0.0
        for start, freq, length in notes:
            dt = t - start
            if 0.0 <= dt < length:
                env = (1.0 - math.exp(-40.0 * dt)) * math.exp(-2.1 * dt)
                piano += 0.20 * env * (math.sin(2 * math.pi * freq * dt) + 0.25 * math.sin(2 * math.pi * freq * 2.0 * dt))
        # Fade gently across loop seam
        seam = min(1.0, i / 1100.0, (n - 1 - i) / 1100.0)
        s.append(seam * (cello + piano))
    write_wav("MUS_ManorTheme_Loop.wav", s, sr)


def main():
    os.makedirs(TEX_DIR, exist_ok=True)
    os.makedirs(AUD_DIR, exist_ok=True)
    generate_oak_planks()
    generate_damask_wallpaper()
    generate_wainscot_wood()
    generate_basement_stone()
    generate_persian_rug()
    generate_plaster_ceiling()
    generate_brass_metal()
    generate_audio()
    print(f"Generated textures in {TEX_DIR}: {sorted(os.listdir(TEX_DIR))}")
    print(f"Generated audio in {AUD_DIR}: {sorted(os.listdir(AUD_DIR))}")


if __name__ == "__main__":
    main()
