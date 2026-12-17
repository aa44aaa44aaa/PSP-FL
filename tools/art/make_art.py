#!/usr/bin/env python3
"""PSP-FL XMB art in the look of a desktop DAW splash, demade for the PSP: dark slate UI, orange accent,
our own citrus fruit, a step-sequencer strip and playlist clips. ICON0 (144x80), PIC1 (480x272), splash."""
import math, sys, cairocffi as cairo
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
H = lambda h, a=1: (int(h[1:3], 16) / 255, int(h[3:5], 16) / 255, int(h[5:7], 16) / 255, a)
ORANGE, TEXT = '#F7941D', '#E6EBEE'

def rrect(c, x, y, w, h, r):
    c.new_sub_path(); c.arc(x + w - r, y + r, r, -math.pi / 2, 0); c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    c.arc(x + r, y + h - r, r, math.pi / 2, math.pi); c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi); c.close_path()

def sparkle(c, x, y, r, a=1.0, col='#FFFFFF'):
    g = cairo.RadialGradient(x, y, 0, x, y, r * 1.5); g.add_color_stop_rgba(0, *H(col, 0.45 * a)); g.add_color_stop_rgba(1, *H(col, 0))
    c.set_source(g); c.arc(x, y, r * 1.5, 0, 2 * math.pi); c.fill()
    c.set_source_rgba(*H(col, a)); c.move_to(x, y - r)
    for k in range(4):
        a0 = k * math.pi / 2
        c.curve_to(x + math.sin(a0) * r * .1, y - math.cos(a0) * r * .1, x + math.sin(a0 + math.pi / 2) * r * .1, y - math.cos(a0 + math.pi / 2) * r * .1,
                   x + math.sin(a0 + math.pi / 2) * r, y - math.cos(a0 + math.pi / 2) * r)
    c.close_path(); c.fill()

def bubble(c, x, y, r, tint='#9FE8FF'):
    g = cairo.RadialGradient(x, y, r * 0.2, x, y, r)
    g.add_color_stop_rgba(0, *H(tint, 0.04)); g.add_color_stop_rgba(0.75, *H(tint, 0.12)); g.add_color_stop_rgba(1, *H('#FFFFFF', 0.55))
    c.set_source(g); c.arc(x, y, r, 0, 2 * math.pi); c.fill()
    c.save(); c.translate(x - r * 0.32, y - r * 0.42); c.rotate(-0.5); c.scale(r * 0.34, r * 0.18); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore()
    c.set_source_rgba(1, 1, 1, 0.8); c.fill()
    c.set_source_rgba(1, 1, 1, 0.5); c.arc(x + r * 0.45, y + r * 0.45, r * 0.08, 0, 2 * math.pi); c.fill()

def hexa(c, x, y, r, tint):
    """soft hexagonal lens bokeh"""
    c.new_path()
    for k in range(6):
        a = math.pi / 6 + k * math.pi / 3
        (c.move_to if k == 0 else c.line_to)(x + r * math.cos(a), y + r * math.sin(a))
    c.close_path(); p = c.copy_path()
    g = cairo.RadialGradient(x, y, 0, x, y, r); g.add_color_stop_rgba(0, *H(tint, 0.05)); g.add_color_stop_rgba(0.8, *H(tint, 0.14)); g.add_color_stop_rgba(1, *H(tint, 0.22))
    c.set_source(g); c.fill(); c.append_path(p); c.set_line_width(0.8); c.set_source_rgba(*H(tint, 0.35)); c.stroke()

def aero_corner(c, x, y, sx, sy, scale=1.0):
    """frutiger-aero corner: soft aqua glow, light beams, glossy bubbles"""
    R = 120 * scale
    g = cairo.RadialGradient(x, y, 2, x, y, R); g.add_color_stop_rgba(0, *H('#8FF0FF', 0.30)); g.add_color_stop_rgba(0.5, *H('#5FD0FF', 0.10)); g.add_color_stop_rgba(1, *H('#5FD0FF', 0))
    c.set_source(g); c.arc(x, y, R, 0, 2 * math.pi); c.fill()
    for k, (a0, a1) in enumerate(((0.05, 0.12), (0.2, 0.26), (0.36, 0.45), (0.55, 0.6), (0.7, 0.8))):
        c.move_to(x, y)
        for a in (a0, a1):
            ang = a * math.pi / 2
            c.line_to(x + sx * math.cos(ang) * R * 1.6, y + sy * math.sin(ang) * R * 1.6)
        c.close_path()
        g = cairo.RadialGradient(x, y, 0, x, y, R * 1.6); g.add_color_stop_rgba(0, 1, 1, 1, 0.085); g.add_color_stop_rgba(1, 1, 1, 1, 0)
        c.set_source(g); c.fill()
    for dx, dy, r, tint in ((30, 34, 12, '#9FE8FF'), (64, 18, 7, '#FFFFFF'), (16, 70, 8, '#FFD9A8'), (84, 52, 5, '#9FE8FF'), (46, 96, 6, '#FFFFFF'), (110, 26, 4, '#FFD9A8')):
        hexa(c, x + sx * dx * scale, y + sy * dy * scale, r * scale, tint)

def meters(c, x, y, h, n=5):
    lv = [0.9, 0.7, 0.8, 0.55, 0.62]
    for i in range(n):
        bx = x + i * 7
        c.set_source_rgba(*H('#0B0E10', 0.8)); c.rectangle(bx, y, 5, h); c.fill()
        segs = int(h // 4)
        for j in range(segs):
            if j / segs > lv[i % 5]: break
            col = '#FF5A3D' if j / segs > 0.82 else '#FFC43D' if j / segs > 0.62 else '#8FE35A'
            c.set_source_rgb(*H(col)[:3]); c.rectangle(bx + 1, y + h - 3 - j * 4, 3, 2.5); c.fill()

def knob(c, x, y, r, val):
    g = cairo.RadialGradient(x - r * 0.3, y - r * 0.4, 0.5, x, y, r); g.add_color_stop_rgb(0, *H('#9AA6AE')[:3]); g.add_color_stop_rgb(1, *H('#2A3237')[:3])
    c.set_source(g); c.arc(x, y, r, 0, 2 * math.pi); c.fill()
    c.set_line_width(1.6); c.set_source_rgb(*H('#F7941D')[:3]); a0 = 0.75 * math.pi; c.arc(x, y, r + 2.2, a0, a0 + 1.5 * math.pi * val); c.stroke()
    a = a0 + 1.5 * math.pi * val; c.set_line_width(1.4); c.set_source_rgb(1, 1, 1); c.move_to(x, y); c.line_to(x + math.cos(a) * r * 0.8, y + math.sin(a) * r * 0.8); c.stroke()

def slate(c, W, Hh, grid=True, ribbons=True):
    g = cairo.LinearGradient(0, 0, 0, Hh); g.add_color_stop_rgb(0, *H('#3A444C')[:3]); g.add_color_stop_rgb(1, *H('#15191C')[:3])
    c.set_source(g); c.paint()
    g = cairo.RadialGradient(W * 0.68, Hh * 0.22, 5, W * 0.68, Hh * 0.22, W * 0.75); g.add_color_stop_rgba(0, *H('#F7941D', 0.16)); g.add_color_stop_rgba(1, *H('#F7941D', 0))
    c.set_source(g); c.paint()
    if grid:   # chrome-era perspective floor
        hy = Hh * 0.62
        for i in range(-16, 17):
            c.set_line_width(1); c.set_source_rgba(*H('#F7B66A', 0.10)); c.move_to(W / 2 + i * 7, hy); c.line_to(W / 2 + i * 70, Hh); c.stroke()
        for k in range(1, 9):
            y = hy + (Hh - hy) * (k / 8) ** 1.9
            c.set_source_rgba(*H('#F7B66A', 0.05 + 0.08 * k / 8)); c.move_to(0, y); c.line_to(W, y); c.stroke()
    if ribbons:   # XMB waves, orange + silver
        for k, (col, base, amp, ph) in enumerate((('#F7941D', 0.50, 0.07, 0.3), ('#FFFFFF', 0.54, 0.05, 1.9), ('#FFC27A', 0.58, 0.06, 3.1), ('#FFFFFF', 0.47, 0.04, 4.4))):
            for wdt, al in ((9, 0.05), (2.5, 0.10), (1.0, 0.45)):
                c.set_line_width(wdt * W / 480); c.set_source_rgba(*H(col, al))
                for x in range(0, W + 3, 3):
                    y = Hh * base + Hh * amp * math.sin(x / W * 2.3 * math.pi + ph) + Hh * amp * 0.35 * math.sin(x / W * 6.1 + ph * 1.7)
                    (c.move_to if x == 0 else c.line_to)(x, y)
                c.stroke()
    import random
    random.seed(7)
    for _ in range(int(W * Hh / 2600)):
        c.set_source_rgba(1, 1, 1, 0.2 + 0.5 * random.random()); c.arc(random.random() * W, random.random() * Hh * 0.55, 0.5 + 0.8 * random.random(), 0, 2 * math.pi); c.fill()

def fruit(c, x, y, r):
    """our own citrus: orange sphere, soft shading, a leaf - not anyone's logo"""
    c.set_source_rgba(0, 0, 0, 0.35); c.arc(x + r * 0.08, y + r * 0.12, r, 0, 2 * math.pi); c.fill()
    g = cairo.RadialGradient(x - r * 0.35, y - r * 0.4, r * 0.1, x, y, r * 1.05)
    g.add_color_stop_rgb(0, *H('#FFD08A')[:3]); g.add_color_stop_rgb(0.45, *H('#F7941D')[:3]); g.add_color_stop_rgb(1, *H('#B95A0C')[:3])
    c.set_source(g); c.arc(x, y, r, 0, 2 * math.pi); c.fill()
    c.save(); c.translate(x - r * 0.05, y - r * 0.48); c.scale(r * 0.62, r * 0.38); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore()
    g = cairo.LinearGradient(0, y - r * 0.86, 0, y - r * 0.1); g.add_color_stop_rgba(0, 1, 1, 1, 0.75); g.add_color_stop_rgba(1, 1, 1, 1, 0); c.set_source(g); c.fill()
    c.set_line_width(max(1, r * 0.07)); c.set_source_rgba(*H('#FFE2B0', 0.55)); c.arc(x, y, r * 0.93, 0.15 * math.pi, 0.75 * math.pi); c.stroke()
    c.save(); c.translate(x + r * 0.28, y - r * 1.02); c.rotate(-0.45)
    g = cairo.LinearGradient(0, -r * 0.2, 0, r * 0.2); g.add_color_stop_rgb(0, *H('#A6E36A')[:3]); g.add_color_stop_rgb(1, *H('#4E9A2E')[:3])
    c.scale(r * 0.5, r * 0.2); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore(); c.set_source(g); c.fill()
    c.set_source_rgb(*H('#5B3A12')[:3]); c.set_line_width(max(1, r * 0.08)); c.move_to(x + r * 0.02, y - r * 0.95); c.line_to(x - r * 0.06, y - r * 1.18); c.stroke()

def wordmark(c, x, y, size, anchor='l'):
    c.select_font_face('Inter', cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_BOLD); c.set_font_size(size)
    a, b = 'PSP-', 'FL'
    wa = c.text_extents(a)[4]; wb = c.text_extents(b)[4]
    if anchor == 'c': x -= (wa + wb) / 2
    top, bot = y - size * 0.74, y
    def part(txt, px, stops, glow):
        c.move_to(px, y); c.text_path(txt); p = c.copy_path(); c.new_path()
        c.append_path(p); c.set_line_join(cairo.LINE_JOIN_ROUND); c.set_line_width(size * 0.2); c.set_source_rgba(*H(glow, 0.18)); c.stroke()
        c.append_path(p); c.set_line_width(size * 0.09); c.set_source_rgba(*H('#14191D', 0.9)); c.stroke()
        g = cairo.LinearGradient(0, top, 0, bot)
        for st, col in stops: g.add_color_stop_rgb(st, *H(col)[:3])
        c.append_path(p); c.set_source(g); c.fill()
        c.save(); c.append_path(p); c.clip()
        g = cairo.LinearGradient(0, top, 0, top + (bot - top) * 0.48); g.add_color_stop_rgba(0, 1, 1, 1, 0.45); g.add_color_stop_rgba(1, 1, 1, 1, 0.0)
        c.set_source(g); c.rectangle(px - 4, top - 4, size * 4, (bot - top) * 0.5 + 4); c.fill(); c.restore()
    part(a, x, ((0, '#FFFFFF'), (0.5, '#DDE4EA'), (0.55, '#B7C2CB'), (1, '#E8EEF2')), '#FFFFFF')
    part(b, x + wa, ((0, '#FFD39A'), (0.5, '#FFA03A'), (0.55, '#F48C1E'), (1, '#FFAE4A')), '#F7941D')
    return x, wa + wb

STEPS = [1,0,0,0, 1,0,0,1, 0,0,1,0, 1,0,0,0]
def step_row(c, x, y, cw, ch, gap, steps=STEPS):
    for i, on in enumerate(steps):
        grp = (i // 4) % 2
        base = ('#E6EBEE' if on else ('#5A666D' if grp == 0 else '#7A5B63'))
        g = cairo.LinearGradient(0, y, 0, y + ch)
        g.add_color_stop_rgb(0, *H(base)[:3]); g.add_color_stop_rgb(1, *[v * 0.78 for v in H(base)[:3]])
        bx = x + i * (cw + gap)
        rrect(c, bx, y, cw, ch, 2.5); c.set_source(g); c.fill()
        rrect(c, bx + cw * 0.15, y + 1, cw * 0.7, ch * 0.4, 1.5); c.set_source_rgba(1, 1, 1, 0.55 if on else 0.18); c.fill()
        if on:
            g = cairo.RadialGradient(bx + cw / 2, y + ch / 2, 1, bx + cw / 2, y + ch / 2, cw * 1.2); g.add_color_stop_rgba(0, 1, 1, 1, 0.25); g.add_color_stop_rgba(1, 1, 1, 1, 0)
            c.set_source(g); c.arc(bx + cw / 2, y + ch / 2, cw * 1.2, 0, 2 * math.pi); c.fill()

def channel(c, x, y, name, steps, w, cw=11):
    rrect(c, x, y, w, 20, 3); c.set_source_rgba(*H('#2A3237', 0.9)); c.fill()
    c.set_source_rgb(*H('#8FD16A')[:3]); c.arc(x + 9, y + 10, 3, 0, 2 * math.pi); c.fill()
    rrect(c, x + 16, y + 3, 54, 14, 2); c.set_source_rgb(*H('#4A555C')[:3]); c.fill()
    c.select_font_face('Inter', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); c.set_font_size(8.5)
    c.set_source_rgb(*H(TEXT)[:3]); c.move_to(x + 21, y + 13.2); c.show_text(name)
    step_row(c, x + 76, y + 3, cw, 14, 2, steps)

def playlist(c, x, y, w):
    cols = ['#5F8F3E', '#8C4FA3', '#3E7FA8', '#B3693A']
    lay = [[(0, 4), (4, 4), (8, 4)], [(2, 2), (6, 6)], [(0, 8), (8, 4)], [(4, 8)]]
    u = w / 12
    for r, row in enumerate(lay):
        for b0, n in row:
            rrect(c, x + b0 * u + 0.5, y + r * 11, n * u - 1, 10, 2); c.set_source_rgb(*H(cols[r])[:3]); c.fill()
            c.set_source_rgba(0, 0, 0, 0.35)
            for k in range(int(n * 2)): c.rectangle(x + b0 * u + 3 + k * u / 2, y + r * 11 + 3 + (k % 3), 2, 3); c.fill()

CLIPS = ['#F7941D', '#E8574A', '#B06BE0', '#4DA8F0', '#5CCB7A', '#F2C94C']

def note_highway(c, W, Hh, hy):
    """piano roll seen in perspective: note bars racing to a warm horizon"""
    import random
    random.seed(11)
    vx = W * 0.62
    def proj(u, z):
        f = 1 / (0.25 + z)
        return vx + (u - 0.5) * W * 1.9 * f * 0.25, hy + (Hh - hy) * 0.25 * f
    for i in range(-12, 13):
        x0, y0 = proj(0.5 + i / 24, 3.0); x1, y1 = proj(0.5 + i / 24, 0.0)
        c.set_line_width(1 if i % 4 else 1.4)
        c.set_source_rgba(*H('#F7B66A', 0.10 if i % 4 else 0.20)); c.move_to(x0, y0); c.line_to(x1, y1); c.stroke()
    for k in range(13):
        z = (k / 12) ** 1.6 * 3.0
        xa, y = proj(0.0, z); xb, _ = proj(1.0, z)
        c.set_source_rgba(*H('#F7B66A', 0.04 + 0.12 * (1 - z / 3))); c.set_line_width(1); c.move_to(xa, y); c.line_to(xb, y); c.stroke()
    voicings = [[(57, 60, 64), (53, 57, 60), (55, 59, 62), (52, 55, 59)],
                [(60, 64, 69), (60, 65, 69), (62, 67, 71), (59, 64, 67)]]
    mel = [69, 67, 64, 67, 71, 69, 67, 64]
    notes = []
    z, k = 0.12, 0
    while z < 2.9:
        ch = voicings[(k // 4) % 2][k % 4]
        for pitch in ch:
            notes.append((pitch - 62, z, 0.16, CLIPS[k % len(CLIPS)]))
        if k % 2 == 0:
            notes.append((mel[k % 8] - 62, z + 0.22, 0.08, CLIPS[(k + 3) % len(CLIPS)]))
        z += 0.36; k += 1
    notes.sort(key=lambda n: -n[1])
    for lane, z, ln, col in notes:
        u0, u1 = 0.5 + lane / 24 + 0.004, 0.5 + (lane + 1) / 24 - 0.004
        zf, zb = max(z, 0.0), z + ln
        if zb > 2.95: continue
        a, ya = proj(u0, zb); b, _ = proj(u1, zb); d, yd = proj(u0, zf); e, _ = proj(u1, zf)
        fade = max(0.0, 1 - zb / 3.0)
        c.move_to(a, ya); c.line_to(b, ya); c.line_to(e, yd); c.line_to(d, yd); c.close_path(); p = c.copy_path()
        c.set_source_rgba(*H(col, 0.22 * fade)); c.set_line_width(4); c.stroke()
        c.append_path(p); g = cairo.LinearGradient(0, ya, 0, yd)
        g.add_color_stop_rgba(0, *H(col, 0.55 * fade)); g.add_color_stop_rgba(1, *H(col, 0.95 * fade)); c.set_source(g); c.fill()
        c.append_path(p); c.set_line_width(0.8); c.set_source_rgba(1, 1, 1, 0.35 * fade); c.stroke()
    g = cairo.LinearGradient(0, hy, 0, hy + 14); g.add_color_stop_rgba(0, *H('#0B0D10', 0.9)); g.add_color_stop_rgba(1, *H('#0B0D10', 0))
    c.set_source(g); c.rectangle(0, hy, W, 14); c.fill()
    for wdt, al in ((10, 0.06), (4, 0.12), (1.2, 0.7)):
        g = cairo.LinearGradient(0, 0, W, 0); g.add_color_stop_rgba(0, *H('#FFB25A', 0)); g.add_color_stop_rgba(0.62, *H('#FFC27A', al)); g.add_color_stop_rgba(1, *H('#FFB25A', 0))
        c.set_source(g); c.set_line_width(wdt); c.move_to(0, hy); c.line_to(W, hy); c.stroke()

def piano_floor(c, W, Hh, hy):
    """a real piano roll laid on the floor: time runs left to right, chords stack up the keys"""
    lo, hi = 50, 74
    rows = hi - lo
    def P(t, pitch):
        v = (pitch - lo) / rows
        depth = v ** 1.35
        y = Hh - 4 - (Hh - 4 - hy - 6) * depth
        sc = 1 - 0.42 * depth
        return W * 0.55 + (t - 0.5) * W * 1.25 * sc, y
    def quad(t0, t1, p0, p1):
        a = P(t0, p1); b = P(t1, p1); d = P(t1, p0); e = P(t0, p0)
        c.move_to(*a); c.line_to(*b); c.line_to(*d); c.line_to(*e); c.close_path()
    for pitch in range(lo, hi):
        quad(-0.1, 1.1, pitch, pitch + 1)
        black = pitch % 12 in (1, 3, 6, 8, 10)
        c.set_source_rgba(*H('#1A1E22' if black else '#262C31', 0.85)); c.fill()
        a = P(-0.1, pitch); b = P(1.1, pitch)
        c.set_line_width(0.6); c.set_source_rgba(*H('#F7B66A', 0.10 if pitch % 12 else 0.22)); c.move_to(*a); c.line_to(*b); c.stroke()
    for i in range(0, 33):
        t = i / 32
        a = P(t, lo); b = P(t, hi)
        c.set_line_width(1.2 if i % 8 == 0 else 0.6); c.set_source_rgba(*H('#F7B66A', 0.28 if i % 8 == 0 else 0.09)); c.move_to(*a); c.line_to(*b); c.stroke()
    prog = [(57, 60, 64, 67), (53, 57, 60, 64), (55, 59, 62, 67), (52, 55, 59, 64)]
    mel = [(0.03, 0.05, 71), (0.09, 0.03, 69), (0.13, 0.05, 72), (0.28, 0.06, 69), (0.35, 0.04, 67),
           (0.53, 0.05, 71), (0.6, 0.03, 72), (0.65, 0.07, 71), (0.78, 0.05, 67), (0.86, 0.06, 69)]
    notes = []
    for k, ch in enumerate(prog):
        t = k / 4
        for dt, ln in ((0.0, 0.11), (0.1875, 0.05)):
            for pitch in ch: notes.append((t + dt + 0.002, ln - 0.004, pitch, '#F7941D'))
    for t, ln, pitch in mel: notes.append((t, ln, pitch, '#FFC27A'))
    notes.sort(key=lambda n: -n[2])
    for t, ln, pitch, col in notes:
        quad(t, t + ln, pitch + 0.08, pitch + 0.92); pth = c.copy_path()
        c.set_source_rgba(*H(col, 0.25)); c.set_line_width(3); c.stroke()
        c.append_path(pth); _, ya = P(t, pitch + 0.92); _, yb = P(t, pitch + 0.08)
        g = cairo.LinearGradient(0, ya, 0, yb); g.add_color_stop_rgb(0, *H('#FFE0B0')[:3]); g.add_color_stop_rgb(0.35, *H(col)[:3]); g.add_color_stop_rgb(1, *H('#C8700F')[:3])
        c.set_source(g); c.fill()
        c.append_path(pth); c.set_line_width(0.6); c.set_source_rgba(0, 0, 0, 0.45); c.stroke()
    g = cairo.LinearGradient(0, hy, 0, hy + 30); g.add_color_stop_rgba(0, *H('#0B0D10', 1)); g.add_color_stop_rgba(1, *H('#0B0D10', 0))
    c.set_source(g); c.rectangle(0, hy, W, 30); c.fill()
    g = cairo.LinearGradient(0, 0, 70, 0); g.add_color_stop_rgba(0, *H('#0B0D10', 0.9)); g.add_color_stop_rgba(1, *H('#0B0D10', 0))
    c.set_source(g); c.rectangle(0, hy, 70, Hh - hy); c.fill()
    g = cairo.LinearGradient(W - 50, 0, W, 0); g.add_color_stop_rgba(0, *H('#0B0D10', 0)); g.add_color_stop_rgba(1, *H('#0B0D10', 0.9))
    c.set_source(g); c.rectangle(W - 50, hy, 50, Hh - hy); c.fill()

def pic1_v2(path):
    W, Hh = 480, 272
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, Hh); c = cairo.Context(s)
    g = cairo.LinearGradient(0, 0, 0, Hh)
    for st, col in ((0, '#1B2025'), (0.55, '#0E1114'), (1, '#090B0D')): g.add_color_stop_rgb(st, *H(col)[:3])
    c.set_source(g); c.paint()
    hy = 168
    g = cairo.RadialGradient(W * 0.62, hy, 4, W * 0.62, hy, W * 0.62)
    g.add_color_stop_rgba(0, *H('#FF9A2E', 0.55)); g.add_color_stop_rgba(0.25, *H('#F7941D', 0.20)); g.add_color_stop_rgba(1, *H('#F7941D', 0))
    c.set_source(g); c.paint()
    g = cairo.RadialGradient(W * 0.82, 40, 2, W * 0.82, 40, 230)
    g.add_color_stop_rgba(0, *H('#6E7F8C', 0.22)); g.add_color_stop_rgba(1, *H('#6E7F8C', 0)); c.set_source(g); c.paint()
    import random
    random.seed(3)
    for _ in range(70):
        y = random.random() * hy * 0.95
        c.set_source_rgba(1, 1, 1, 0.08 + 0.4 * random.random() * (1 - y / hy)); c.arc(random.random() * W, y, 0.4 + 0.7 * random.random(), 0, 2 * math.pi); c.fill()
    for k, (col, base, amp, ph) in enumerate((('#F7941D', 0.60, 0.035, 0.6), ('#FFFFFF', 0.58, 0.025, 2.4))):
        for wdt, al in ((7, 0.05), (2, 0.10), (0.9, 0.40)):
            c.set_line_width(wdt); c.set_source_rgba(*H(col, al))
            for x in range(0, W + 3, 3):
                y = Hh * base + Hh * amp * math.sin(x / W * 2.1 * math.pi + ph)
                (c.move_to if x == 0 else c.line_to)(x, y)
            c.stroke()
    note_highway(c, W, Hh, hy)
    g = cairo.LinearGradient(0, 0, W * 0.5, 0); g.add_color_stop_rgba(0, 0, 0, 0, 0.35); g.add_color_stop_rgba(1, 0, 0, 0, 0)
    c.set_source(g); c.rectangle(0, 0, W * 0.5, Hh); c.fill()
    fruit(c, 300, 52, 21)
    x0, ww = wordmark(c, 330, 64, 33)
    by, handle = 'by ', '@y2krazy'
    c.select_font_face('Inter', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL); c.set_font_size(10); wb = c.text_extents(by)[4]
    c.select_font_face('Inter', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); wh = c.text_extents(handle)[4]
    tx, ty = x0 + ww - wb - wh - 2, 84
    for txt, px, wt, col in ((by, tx, cairo.FONT_WEIGHT_NORMAL, '#AEB8C0'), (handle, tx + wb, cairo.FONT_WEIGHT_BOLD, '#FFB25A')):
        c.select_font_face('Inter', cairo.FONT_SLANT_NORMAL, wt)
        c.set_source_rgba(0, 0, 0, 0.5); c.move_to(px, ty + 1); c.show_text(txt)
        c.set_source_rgba(*H(col)); c.move_to(px, ty); c.show_text(txt)
    s.write_to_png(path)

def pic1(path, splash=False):
    W, Hh = 480, 272
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, Hh); c = cairo.Context(s)
    slate(c, W, Hh)
    aero_corner(c, 0, 0, 1, 1); aero_corner(c, W, Hh, -1, -1, 0.9)
    if splash: fruit(c, 168, 92, 30); wordmark(c, 208, 108, 44)
    else: fruit(c, 290, 46, 22); wordmark(c, 320, 58, 31)   # top right: the XMB puts the title mid-left
    sx, sy = (212, 116) if splash else (323, 66)
    c.select_font_face('Inter', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); c.set_font_size(8)
    sub = 'POCKET STUDIO \u00b7 PSP EDITION'
    tw = c.text_extents(sub)[4]; bw, bh = tw + 16, 13
    rrect(c, sx, sy + 1, bw, bh, 6.5); c.set_source_rgba(0, 0, 0, 0.35); c.fill()                 # drop shadow
    g = cairo.LinearGradient(0, sy, 0, sy + bh)                                                   # web 2.0 silver pill
    for st, col in ((0, '#FDFEFF'), (0.5, '#E3E9EE'), (0.51, '#CCD5DC'), (1, '#E9EEF2')): g.add_color_stop_rgb(st, *H(col)[:3])
    rrect(c, sx, sy, bw, bh, 6.5); c.set_source(g); c.fill_preserve()
    c.set_line_width(0.8); c.set_source_rgba(*H('#7D8A94')); c.stroke()
    c.set_source_rgba(*H('#F7941D')); c.arc(sx + 7, sy + bh / 2, 2.2, 0, 2 * math.pi); c.fill()
    c.set_source_rgba(1, 1, 1, 0.9); c.move_to(sx + 12, sy + 9.9); c.show_text(sub)
    c.set_source_rgba(*H('#2B343A')); c.move_to(sx + 12, sy + 9.4); c.show_text(sub)
    if splash: sparkle(c, 402, 66, 10); sparkle(c, 140, 120, 6, 0.8, '#FFD9A8'); sparkle(c, 380, 140, 4, 0.7)
    else: sparkle(c, 454, 26, 8); sparkle(c, 278, 70, 5, 0.8, '#FFD9A8'); sparkle(c, 468, 150, 4, 0.7)
    rx, ry, rw = (96, 150, 288) if splash else (180, 166, 250)   # clear of the XMB's game icon
    rrect(c, rx - 7, ry - 7, rw + 14, 4 * 23 + 10, 8); c.set_source_rgba(*H('#12161A', 0.72)); c.fill_preserve()
    c.set_line_width(1.2); c.set_source_rgba(*H('#DDE6EC', 0.35)); c.stroke()
    g = cairo.LinearGradient(0, ry - 7, 0, ry + 30); g.add_color_stop_rgba(0, 1, 1, 1, 0.13); g.add_color_stop_rgba(1, 1, 1, 1, 0)
    rrect(c, rx - 5, ry - 5, rw + 10, 30, 6); c.set_source(g); c.fill()
    for i, (nm, st) in enumerate([('Kick', [1,0,0,0, 0,0,1,0, 1,0,0,0, 0,0,0,0]), ('Clap', [0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,0]),
                                  ('Hat', [1,0,1,0, 1,0,1,0, 1,0,1,0, 1,0,1,0]), ('808', [1,0,0,0, 0,0,0,0, 1,0,0,0, 0,0,0,0])]):
        channel(c, rx, ry + i * 23, nm, st, rw, 11 if splash else 8.6)
    s.write_to_png(path)

def icon0(path):
    W, Hh = 144, 80
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, Hh); c = cairo.Context(s)
    rrect(c, 1, 1, W - 2, Hh - 2, 10); c.clip(); slate(c, W, Hh, grid=False); aero_corner(c, 0, 0, 1, 1, 0.45)
    rrect(c, 1.5, 1.5, W - 3, Hh - 3, 9.5); c.set_line_width(1); c.set_source_rgba(1, 1, 1, 0.18); c.stroke()
    fruit(c, 25, 36, 15)
    wordmark(c, 46, 43, 24)
    step_row(c, 12, 62, 6.6, 9, 1.5)
    sparkle(c, 132, 14, 6)
    g = cairo.LinearGradient(0, 1, 0, 30); g.add_color_stop_rgba(0, 1, 1, 1, 0.16); g.add_color_stop_rgba(1, 1, 1, 1, 0)
    rrect(c, 4, 3, W - 8, 26, 8); c.set_source(g); c.fill()
    s.write_to_png(path)

pic1_v2(OUT + '/PIC1.PNG'); icon0(OUT + '/ICON0.PNG'); pic1(OUT + '/splash.png', splash=True)
