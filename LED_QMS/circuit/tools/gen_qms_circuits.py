#!/usr/bin/env python3
"""Bold-colour circuit diagrams for the Queue_M_System repo.

Usage:  python3 gen_qms_circuits.py <repo_root>
Writes wired_qms_sysyem/circuit/*.svg and LED_QMS/circuit/*.svg.
Pins come from the sketches (and wired_qms_sysyem/README.md).
"""
import os, sys

# ======================================================================
# renderers
# ======================================================================
NET = {"pwr": "#e53935", "gnd": "#111111", "uart": "#ff6d00", "i2c": "#00a83a", "pps": "#9c27b0",
       "lora": "#1e5bff", "tft": "#00a5a5", "led": "#d50000", "sig": "#455a64", "hw": "#6a1b9a"}
CLS = {"mcu": "#0d47a1", "gps": "#9c27b0", "lora": "#1e5bff", "tft": "#00a5a5", "conn": "#6a1b9a",
       "shield": "#00838f", "passive": "#455a64"}
TINT = {"mcu": "#e3f2fd", "gps": "#f3e5f5", "lora": "#e8eeff", "tft": "#e0f7f7", "conn": "#f3e5f5",
        "shield": "#e0f7fa", "passive": "#eceff1"}


def esc(s): return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


class Base:
    W, H = 1600, 1131

    def __init__(self):
        self.o = []

    def a(self, s): self.o.append(s)

    def t(self, x, y, s, size, anchor="start", weight="normal", c="#000", font=None, italic=False):
        f = f' font-family="{font}"' if font else ""
        it = ' font-style="italic"' if italic else ""
        self.a(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{c}"{f}{it}>{esc(s)}</text>')

    def done(self):
        head = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.W}" height="{self.H}" '
                f'viewBox="0 0 {self.W} {self.H}" font-family="{self.FONT}">')
        return "\n".join([head] + self.o + ["</svg>"])


class KiCad(Base):
    """KiCad 7-like look."""
    FONT = "'DejaVu Sans', Arial, sans-serif"
    WIRE = "#008400"; BODY = "#840000"; FILL = "#ffffc2"; PIN = "#840000"; TXT = "#006464"
    NUM = "#a90000"; NOTE = "#0000c2"; FRAME = "#840000"

    def frame(self, title, sub, sheet, of, fname):
        self.a(f'<rect width="{self.W}" height="{self.H}" fill="#f5f4ef"/>')
        self.a(f'<rect x="20" y="20" width="{self.W-40}" height="{self.H-40}" fill="#ffffff" stroke="{self.FRAME}" stroke-width="1.5"/>')
        self.a(f'<rect x="34" y="34" width="{self.W-68}" height="{self.H-68}" fill="none" stroke="{self.FRAME}" stroke-width="1"/>')
        for i in range(6):   # zone markers
            x = 34 + (self.W-68)*(i+0.5)/6
            self.t(x, 31, str(i+1), 11, "middle", c=self.FRAME); self.t(x, self.H-23, str(i+1), 11, "middle", c=self.FRAME)
            if i: xs = 34 + (self.W-68)*i/6; self.a(f'<line x1="{xs}" y1="20" x2="{xs}" y2="34" stroke="{self.FRAME}"/><line x1="{xs}" y1="{self.H-34}" x2="{xs}" y2="{self.H-20}" stroke="{self.FRAME}"/>')
        for j, L in enumerate("ABCD"):
            y = 34 + (self.H-68)*(j+0.5)/4
            self.t(27, y+4, L, 11, "middle", c=self.FRAME); self.t(self.W-27, y+4, L, 11, "middle", c=self.FRAME)
        # title block
        x1, y1, x2, y2 = self.W-34-560, self.H-34-130, self.W-34, self.H-34
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" fill="#ffffff" stroke="{self.FRAME}" stroke-width="1.5"/>')
        for yy in (y1+26, y1+56, y1+100):
            self.a(f'<line x1="{x1}" y1="{yy}" x2="{x2}" y2="{yy}" stroke="{self.FRAME}"/>')
        self.a(f'<line x1="{x1+280}" y1="{y1+100}" x2="{x1+280}" y2="{y2}" stroke="{self.FRAME}"/>')
        self.t(x1+8, y1+18, "Infra DigiTech Pvt Ltd", 13, weight="bold", c=self.FRAME)
        self.t(x2-8, y1+18, f"Sheet {sheet} / {of}", 12, "end", c=self.FRAME)
        self.t(x1+8, y1+46, f"File: {fname}", 12, c=self.FRAME)
        self.t(x1+8, y1+74, "Title:", 11, c=self.FRAME); self.t(x1+52, y1+76, title, 15, weight="bold", c="#000")
        self.t(x1+52, y1+93, sub, 11, c="#333")
        self.t(x1+8, y1+120, "Size: A4    Date: 2026-12-07", 12, c=self.FRAME)
        self.t(x1+288, y1+120, "Rev: 1.0    master-slave-clock", 12, c=self.FRAME)

    # --- primitives
    def wire(self, pts, net="sig"):
        p = " ".join(f"{x},{y}" for x, y in pts)
        self.a(f'<polyline points="{p}" fill="none" stroke="{self.WIRE}" stroke-width="2"/>')

    def junction(self, x, y, net="sig"): self.a(f'<circle cx="{x}" cy="{y}" r="4" fill="{self.WIRE}"/>')

    def nc(self, x, y):
        c = "#0000c8"
        self.a(f'<path d="M{x-5},{y-5} L{x+5},{y+5} M{x-5},{y+5} L{x+5},{y-5}" stroke="{c}" stroke-width="1.8"/>')

    def glabel(self, x, y, text, d, net="sig"):
        w = 7.2*len(text) + 18
        if d == "right":   # label starts at x and extends right
            pts = f"{x},{y} {x+8},{y-9} {x+w},{y-9} {x+w},{y+9} {x+8},{y+9}"; tx, ta = x+12, "start"
        else:
            pts = f"{x},{y} {x-8},{y-9} {x-w},{y-9} {x-w},{y+9} {x-8},{y+9}"; tx, ta = x-12, "end"
        self.a(f'<polygon points="{pts}" fill="#ffffff" stroke="{self.BODY}" stroke-width="1.5"/>')
        self.t(tx, y+4, text, 11, ta, c="#840000")

    def llabel(self, x, y, text, d, net="sig"):
        self.t(x + (4 if d == "right" else -4), y-4, text, 11, "start" if d == "right" else "end", c="#000")

    def power(self, x, y, kind, net=None):
        c = self.BODY
        if kind == "GND":
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+10}" stroke="{c}" stroke-width="1.8"/>')
            self.a(f'<polygon points="{x-9},{y+10} {x+9},{y+10} {x},{y+20}" fill="none" stroke="{c}" stroke-width="1.8"/>')
            self.t(x, y+33, "GND", 10, "middle", c=self.TXT)
        else:
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-12}" stroke="{c}" stroke-width="1.8"/>')
            self.a(f'<polyline points="{x-6},{y-8} {x},{y-16} {x+6},{y-8}" fill="none" stroke="{c}" stroke-width="1.8"/>')
            self.t(x, y-21, kind, 11, "middle", c=self.TXT)

    def sym(self, x, y, w, ref, val, left, right, cls="mcu", pitch=30, nums=True, extra=None):
        n = max(len(left), len(right))
        h = (n+1)*pitch
        self.a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{self.FILL}" stroke="{self.BODY}" stroke-width="2"/>')
        self.t(x, y-8, ref, 13, c=self.TXT); self.t(x, y+h+17, val, 13, c=self.TXT)
        if extra: self.t(x, y+h+33, extra, 11, c=self.TXT, italic=True)
        pins = {}
        for side, lst in (("L", left), ("R", right)):
            for i, p in enumerate(lst):
                if p is None: continue
                num, name = p
                py = y + (i+1)*pitch
                if side == "L":
                    self.a(f'<line x1="{x-30}" y1="{py}" x2="{x}" y2="{py}" stroke="{self.PIN}" stroke-width="1.8"/>')
                    if nums and num: self.t(x-14, py-4, num, 10, "middle", c=self.NUM)
                    self.t(x+7, py+4, name, 12, c=self.TXT); pins[name] = (x-30, py)
                else:
                    self.a(f'<line x1="{x+w}" y1="{py}" x2="{x+w+30}" y2="{py}" stroke="{self.PIN}" stroke-width="1.8"/>')
                    if nums and num: self.t(x+w+14, py-4, num, 10, "middle", c=self.NUM)
                    self.t(x+w-7, py+4, name, 12, "end", c=self.TXT); pins[name] = (x+w+30, py)
        return pins

    def res(self, x, y, ref, val):      # horizontal, x..x+60
        c = self.BODY
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+15}" y2="{y}" stroke="{c}" stroke-width="1.8"/><line x1="{x+45}" y1="{y}" x2="{x+60}" y2="{y}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<rect x="{x+15}" y="{y-6}" width="30" height="12" fill="none" stroke="{c}" stroke-width="1.8"/>')
        self.t(x+30, y-11, ref, 11, "middle", c=self.TXT); self.t(x+30, y+21, val, 11, "middle", c=self.TXT)

    def led(self, x, y, ref, val):      # x..x+30, anode right (current flows right->left)
        c = self.BODY
        self.a(f'<polygon points="{x+24},{y-8} {x+24},{y+8} {x+8},{y}" fill="none" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<line x1="{x+8}" y1="{y-8}" x2="{x+8}" y2="{y+8}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+8}" y2="{y}" stroke="{c}" stroke-width="1.8"/><line x1="{x+24}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<path d="M{x+12},{y-11} l-5,-7 M{x+18},{y-11} l-5,-7" stroke="{c}" stroke-width="1.4"/>')
        self.t(x+15, y-21, ref, 11, "middle", c=self.TXT); self.t(x+15, y+22, val, 11, "middle", c=self.TXT)

    def ant(self, x, y, ref="AE1"):
        c = self.BODY
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{self.WIRE}" stroke-width="2"/>')
        self.a(f'<line x1="{x+30}" y1="{y}" x2="{x+30}" y2="{y-30}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<polyline points="{x+18},{y-46} {x+30},{y-30} {x+42},{y-46}" fill="none" stroke="{c}" stroke-width="1.8"/><line x1="{x+30}" y1="{y-46}" x2="{x+30}" y2="{y-30}" stroke="{c}" stroke-width="1.8"/>')
        self.t(x+48, y-34, ref, 11, c=self.TXT); self.t(x+48, y-20, "SMA antenna", 11, c=self.TXT)

    def group(self, x1, y1, x2, y2, title):
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" fill="none" stroke="{self.NOTE}" stroke-width="1.2" stroke-dasharray="8 5"/>')
        self.t(x1+10, y1+20, title, 14, weight="bold", c=self.NOTE)

    def note(self, x, y, lines, size=12):
        for k, s in enumerate(lines): self.t(x, y + k*(size+6), s, size, c=self.NOTE)

    def notes_block(self, x, y, lines):
        self.note(x, y, lines)


class Bold(Base):
    """Bold colour look (same layout)."""
    FONT = "Arial, Helvetica, sans-serif"

    def frame(self, title, sub, sheet, of, fname):
        self.a(f'<rect width="{self.W}" height="{self.H}" fill="#ffffff"/>')
        self.a(f'<rect x="0" y="0" width="{self.W}" height="80" fill="#0d47a1"/>')
        self.t(self.W/2, 37, title, 25, "middle", "bold", "#fff"); self.t(self.W/2, 63, sub, 14, "middle", c="#bbdefb")

    def wire(self, pts, net="sig"):
        p = " ".join(f"{x},{y}" for x, y in pts)
        self.a(f'<polyline points="{p}" fill="none" stroke="{NET[net]}" stroke-width="3.4" stroke-linejoin="round" stroke-linecap="round"/>')

    def junction(self, x, y, net="sig"): self.a(f'<circle cx="{x}" cy="{y}" r="5.5" fill="{NET[net]}"/>')

    def nc(self, x, y):
        self.a(f'<path d="M{x-5},{y-5} L{x+5},{y+5} M{x-5},{y+5} L{x+5},{y-5}" stroke="#90a4ae" stroke-width="2.4"/>')

    def glabel(self, x, y, text, d, net="sig"):
        c = NET[net]; w = 7.6*len(text) + 18
        if d == "right":
            pts = f"{x},{y} {x+9},{y-12} {x+w},{y-12} {x+w},{y+12} {x+9},{y+12}"; tx, ta = x+12, "start"
        else:
            pts = f"{x},{y} {x-9},{y-12} {x-w},{y-12} {x-w},{y+12} {x-9},{y+12}"; tx, ta = x-12, "end"
        self.a(f'<polygon points="{pts}" fill="{c}" stroke="{c}"/>')
        self.t(tx, y+5, text, 12, ta, "bold", "#fff")

    llabel = glabel

    def power(self, x, y, kind, net=None):
        if kind == "GND":
            c = NET["gnd"]
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+10}" stroke="{c}" stroke-width="3.4"/>')
            for k, hw in enumerate((12, 8, 4)):
                self.a(f'<line x1="{x-hw}" y1="{y+10+k*6}" x2="{x+hw}" y2="{y+10+k*6}" stroke="{c}" stroke-width="3.4"/>')
        else:
            c = NET["pwr"]
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-11}" stroke="{c}" stroke-width="3.4"/><line x1="{x-11}" y1="{y-11}" x2="{x+11}" y2="{y-11}" stroke="{c}" stroke-width="3.4"/>')
            self.t(x, y-18, kind, 13, "middle", "bold", c)

    def sym(self, x, y, w, ref, val, left, right, cls="mcu", pitch=30, nums=True, extra=None):
        c, f = CLS[cls], TINT[cls]
        n = max(len(left), len(right)); h = (n+1)*pitch
        self.a(f'<rect x="{x}" y="{y-26}" width="{w}" height="{h+26}" rx="10" fill="{f}" stroke="{c}" stroke-width="3.5"/>')
        self.a(f'<path d="M{x+1.75},{y+6} V{y-16} Q{x+1.75},{y-24.25} {x+10},{y-24.25} H{x+w-10} Q{x+w-1.75},{y-24.25} {x+w-1.75},{y-16} V{y+6} Z" fill="{c}"/>')
        self.t(x+w/2, y-5, f"{val}", 14, "middle", "bold", "#fff")
        self.t(x+w, y+h+18, ref, 12, "end", "bold", c)
        if extra: self.t(x, y+h+18, extra, 12, c="#455a64", italic=True)
        pins = {}
        for side, lst in (("L", left), ("R", right)):
            for i, p in enumerate(lst):
                if p is None: continue
                num, name = p
                py = y + (i+1)*pitch
                if side == "L":
                    self.a(f'<line x1="{x-30}" y1="{py}" x2="{x}" y2="{py}" stroke="#263238" stroke-width="3"/>')
                    if nums and num: self.t(x-15, py-6, num, 10, "middle", "bold", c)
                    self.t(x+9, py+5, name, 13, "start", "bold"); pins[name] = (x-30, py)
                else:
                    self.a(f'<line x1="{x+w}" y1="{py}" x2="{x+w+30}" y2="{py}" stroke="#263238" stroke-width="3"/>')
                    if nums and num: self.t(x+w+15, py-6, num, 10, "middle", "bold", c)
                    self.t(x+w-9, py+5, name, 13, "end", "bold"); pins[name] = (x+w+30, py)
        return pins

    def res(self, x, y, ref, val):
        c = NET["led"]
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+60}" y2="{y}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<rect x="{x+12}" y="{y-8}" width="36" height="16" rx="2" fill="#fff" stroke="{c}" stroke-width="3"/>')
        self.t(x+30, y-13, f"{ref} {val}", 12, "middle", "bold")

    def led(self, x, y, ref, val):
        c = NET["led"]
        self.a(f'<polygon points="{x+24},{y-10} {x+24},{y+10} {x+6},{y}" fill="{c}" stroke="{c}" stroke-width="2"/>')
        self.a(f'<line x1="{x+6}" y1="{y-10}" x2="{x+6}" y2="{y+10}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+6}" y2="{y}" stroke="{c}" stroke-width="3.4"/><line x1="{x+24}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<path d="M{x+12},{y-13} l-6,-9 M{x+19},{y-13} l-6,-9" stroke="{c}" stroke-width="2"/>')
        self.t(x+15, y+26, f"{ref} {val}", 12, "middle", "bold", c)

    def ant(self, x, y, ref="AE1"):
        c = "#455a64"
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+32}" y2="{y}" stroke="{c}" stroke-width="3.4"/><line x1="{x+32}" y1="{y}" x2="{x+32}" y2="{y-32}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<polyline points="{x+16},{y-52} {x+32},{y-32} {x+48},{y-52}" fill="none" stroke="{c}" stroke-width="3.4"/><line x1="{x+32}" y1="{y-52}" x2="{x+32}" y2="{y-32}" stroke="{c}" stroke-width="3.4"/>')
        self.t(x+54, y-36, "antenna", 12, "start", "bold", c)
        self.t(x+54, y-21, "fit before power", 11, "start", "bold", "#c62828")

    def group(self, x1, y1, x2, y2, title):
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" rx="12" fill="none" stroke="#ff8f00" stroke-width="3" stroke-dasharray="12 7"/>')
        w = 8.4*len(title) + 24
        self.a(f'<rect x="{x1+16}" y="{y1-14}" width="{w}" height="28" rx="6" fill="#ff8f00"/>')
        self.t(x1+28, y1+5, title, 14, "start", "bold", "#fff")

    def note(self, x, y, lines, size=13):
        for k, s in enumerate(lines): self.t(x, y + k*(size+7), s, size, "start", "bold" if k == 0 and s.isupper() else "normal", "#263238")

    def notes_block(self, x, y, lines):
        w, h = max(700, 6.6*max(len(l) for l in lines) + 40), 26 + len(lines)*20
        self.a(f'<rect x="{x-14}" y="{y-26}" width="{w}" height="{h}" rx="8" fill="#fafafa" stroke="#37474f" stroke-width="2.5"/>')
        for k, s in enumerate(lines): self.t(x, y + k*20, s, 13, c="#263238")

    def legend(self, x, y, items):
        for n, c in items:
            self.a(f'<line x1="{x}" y1="{y}" x2="{x+26}" y2="{y}" stroke="{NET[c]}" stroke-width="5"/>')
            self.t(x+32, y+5, n, 12, "start", "bold"); x += 32 + 7*len(n) + 24




# ======================================================================
# QMS circuit diagrams (bold only)
# ======================================================================
CLS.update({"lcd": "#00897b"}); TINT.update({"lcd": "#e0f2f1"})
NET.update({"eth": "#1e5bff", "lcd": "#00897b", "key": "#ef6c00", "seg": "#d81b60", "dig": "#1565c0",
            "ser": "#6a1b9a", "i2c": "#00a83a"})
LQ = {"PA0": "10", "PA2": "12", "PA3": "13", "PA4": "14", "PA5": "15", "PA6": "16", "PA7": "17", "PB0": "18", "PB1": "19",
      "PB10": "21", "PB11": "22", "PB12": "25", "PB13": "26", "PB14": "27", "PB15": "28", "PA8": "29", "PA9": "30",
      "PA10": "31", "PA11": "32", "PA12": "33", "PA15": "38", "PB3": "39", "PB4": "40", "PB6": "42", "PB7": "43",
      "PB8": "45", "PB9": "46", "PC13": "2", "PC14": "3", "PC15": "4", "3V3": "24", "GND": "23"}


def P(pin, label=None):
    return (LQ.get(pin, ""), f"{pin} · {label}" if label else pin)


def pw(r, pins, name, kind, dx=-30):
    x, y = pins[name]
    r.wire([(x, y), (x+dx, y)], "gnd" if kind == "GND" else "pwr")
    r.power(x+dx, y, kind)


def con(r, a, b, net, pa, pb):
    r.wire([pa[a], pb[b]], net)


def stm(r, x, y, left, right, ref="U1", extra="LQFP48 pin numbers · ST-Link (SWD)"):
    return r.sym(x, y, 270, ref, "STM32F103C8T6 (Blue Pill)", left, right, "mcu", extra=extra)


def keypad(r, x, y, ref="K1", key_net="key"):
    k = r.sym(x, y, 190, ref, "4×3 keypad", [("", "ROW 1"), ("", "ROW 2"), ("", "ROW 3"), ("", "ROW 4"),
                                            ("", "COL 1"), ("", "COL 2"), ("", "COL 3")], [], "conn", nums=False)
    keys = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"]
    for i, kk in enumerate(keys):
        cx, cy = x + 100 + (i % 3) * 28, y + 30 + (i // 3) * 40
        r.a(f'<rect x="{cx}" y="{cy}" width="24" height="30" rx="4" fill="#fff" stroke="{NET[key_net]}" stroke-width="2"/>')
        r.t(cx+12, cy+20, kk, 14, "middle", "bold", NET[key_net])
    return k


def lcd(r, x, y, ref="U2"):
    l = r.sym(x, y, 190, ref, "16×2 LCD (HD44780)",
              [("2", "VDD"), ("1", "VSS"), ("3", "V0"), ("15", "A (LED+)"), ("16", "K (LED−)")],
              [("4", "RS"), ("5", "RW"), ("6", "E"), None, ("11", "D4"), ("12", "D5"), ("13", "D6"), ("14", "D7")], "lcd")
    pw(r, l, "VSS", "GND"); pw(r, l, "VDD", "+5V"); pw(r, l, "K (LED−)", "GND")
    x0, y0 = l["V0"]; r.wire([(x0, y0), (x0-25, y0)], "sig"); r.glabel(x0-25, y0, "10k POT", "left", "sig")
    x1, y1 = l["A (LED+)"]; r.wire([(x1, y1), (x1-25, y1)], "pwr"); r.glabel(x1-25, y1, "+5V via 220R", "left", "pwr")
    return l


def w5500(r, x, y, ref="U3", order=("SCK", "MISO", "MOSI", "CS", "RST"), gaps=()):
    left = []
    for n in order:
        left.append(None if n is None else ("", n))
    w = r.sym(x, y, 170, ref, "W5500 Ethernet module", left, [("", "3V3"), ("", "GND"), ("", "INT")], "lora", nums=False,
              extra="RJ45 → LAN switch")
    pw(r, w, "3V3", "+3V3", 30); pw(r, w, "GND", "GND", 30); r.nc(*w["INT"])
    return w


def legend_notes(r, notes, legend, y=None):
    y = y or r.H - 220
    r.notes_block(70, y, notes)
    r.legend(70, r.H - 30, legend)


# ----------------------------------------------------------------------
# WIRED QMS
# ----------------------------------------------------------------------
def wired_calling_unit(r):
    r.frame("WIRED QMS — CALLING UNIT (STM32 + W5500 + LCD + KEYPAD)",
            "stm32_calling_unit  ·  stm32_callingunt2_code (improved)  —  same wiring", 0, 0, "")
    L = [P("PA15", "LCD RS"), P("PB3", "LCD RW"), P("PB4", "LCD EN"), None, P("PB6", "LCD D4"), P("PB7", "LCD D5"),
         P("PB8", "LCD D6"), P("PB9", "LCD D7"), None, ("24", "3V3"), ("23", "GND")]
    R = [P("PA5", "SPI1 SCK"), P("PA6", "SPI1 MISO"), P("PA7", "SPI1 MOSI"), P("PA4", "W5500 CS"), P("PB0", "W5500 RST"),
         None, None, P("PB12", "ROW 1"), P("PB13", "ROW 2"), P("PB14", "ROW 3"), P("PB15", "ROW 4"),
         P("PA8", "COL 1"), P("PA11", "COL 2"), P("PA12", "COL 3")]
    s = stm(r, 640, 180, L, R)
    l = lcd(r, 300, 180)
    for a, b in (("PA15 · LCD RS", "RS"), ("PB3 · LCD RW", "RW"), ("PB4 · LCD EN", "E"), ("PB6 · LCD D4", "D4"),
                 ("PB7 · LCD D5", "D5"), ("PB8 · LCD D6", "D6"), ("PB9 · LCD D7", "D7")):
        con(r, b, a, "lcd", l, s)
    pw(r, s, "3V3", "+3V3"); pw(r, s, "GND", "GND")
    w = w5500(r, 1180, 180)
    for a, b in (("PA5 · SPI1 SCK", "SCK"), ("PA6 · SPI1 MISO", "MISO"), ("PA7 · SPI1 MOSI", "MOSI"), ("PA4 · W5500 CS", "CS"),
                 ("PB0 · W5500 RST", "RST")):
        con(r, a, b, "eth", s, w)
    k = keypad(r, 1180, 390)
    for a, b in (("PB12 · ROW 1", "ROW 1"), ("PB13 · ROW 2", "ROW 2"), ("PB14 · ROW 3", "ROW 3"), ("PB15 · ROW 4", "ROW 4"),
                 ("PA8 · COL 1", "COL 1"), ("PA11 · COL 2", "COL 2"), ("PA12 · COL 3", "COL 3")):
        con(r, a, b, "key", s, k)
    legend_notes(r, [
        "Keys:  *  next token  ·  1234 #  call that token  ·  #  repeat last  ·  000 #  refresh TV display",
        "LCD:  Token:A12 / Pending:7  + C (cable connected) or D (disconnected). Pending count every 3 s.",
        "Network: server 192.168.0.180:8001 · calling unit 192.168.0.201, MAC DE:AD:BE:EF:FE:01 (change per counter).",
        "Set DEVICE_NAME (cu1, cu2 …) per counter, with its own IP and MAC.",
        "LCD runs at 5 V; RW is held LOW by PB3, so the LCD never drives the 3.3 V pins. V0 to a 10k contrast pot.",
        "Improved version adds: Awaiting Connection / Server Disconnected / Printer Offline screens. Power supply not shown.",
    ], [("Power", "pwr"), ("GND", "gnd"), ("LCD", "lcd"), ("Ethernet SPI", "eth"), ("Keypad", "key")], y=740)


def seg_display(r, x, y, ndig, ref="DS1", title="7-segment display board", extra=None, pitch=30):
    left = []
    right = [("", f"SEG {c}") for c in "ABCDEFG"] + [("", f"DIGIT {i}") for i in range(1, ndig+1)]
    d = r.sym(x, y, 200, ref, title, left, right, "conn", nums=False, pitch=pitch,
              extra=extra or "segment + digit drivers on this board")
    # little 8-segment glyphs
    for i in range(min(ndig, 4)):
        gx, gy = x + 18 + i * 26, y + 30
        c = NET["seg"]
        for (x1, y1, x2, y2) in ((4, 0, 16, 0), (18, 2, 18, 16), (18, 20, 18, 34), (4, 36, 16, 36), (2, 20, 2, 34),
                                 (2, 2, 2, 16), (4, 18, 16, 18)):
            r.a(f'<line x1="{gx+x1}" y1="{gy+y1}" x2="{gx+x2}" y2="{gy+y2}" stroke="{c}" stroke-width="3.5" stroke-linecap="round"/>')
    return d


def wired_led_display(r):
    r.W, r.H = 1780, 1520
    r.frame("WIRED QMS — 4-DIGIT LED TOKEN DISPLAY (STM32 + W5500 → drivers → 4 digits)",
            "wire_led_display  ·  shows previous_token of its DEVICE_NAME", 0, 0, "")
    L = [P("PB12", "SEG A"), P("PB13", "SEG B"), P("PB14", "SEG C"), P("PB15", "SEG D"), P("PA8", "SEG E"),
         P("PA11", "SEG F"), P("PA12", "SEG G"), P("PA0", "DIGIT 1"), P("PA15", "DIGIT 2"), P("PB3", "DIGIT 3"),
         P("PB4", "DIGIT 4"), None, ("24", "3V3"), ("23", "GND")]
    R = [P("PA5", "SPI1 SCK"), P("PA6", "SPI1 MISO"), P("PA7", "SPI1 MOSI"), P("PA4", "W5500 CS"), P("PB0", "W5500 RST")]
    s = r.sym(1030, 160, 270, "U1", "STM32F103C8T6 (Blue Pill)", L, R, "mcu", pitch=80,
              extra="LQFP48 pin numbers · ST-Link (SWD)")
    pw(r, s, "3V3", "+3V3"); pw(r, s, "GND", "GND")
    segK = [f"{p} · SEG {c}" for p, c in zip(("PB12", "PB13", "PB14", "PB15", "PA8", "PA11", "PA12"), "ABCDEFG")]
    digK = [f"{p} · DIGIT {i+1}" for i, p in enumerate(("PA0", "PA15", "PB3", "PB4"))]
    seg_dig_drivers(r, s, segK, digK, "7-segment display (4 digits)", "digit HIGH = on")
    w = r.sym(1480, 160, 170, "U3", "W5500 Ethernet module", [("", "SCK"), ("", "MISO"), ("", "MOSI"), ("", "CS"), ("", "RST")],
              [("", "3V3"), ("", "GND"), ("", "INT")], "lora", nums=False, pitch=80, extra="RJ45 → LAN switch")
    for a_, b_ in (("PA5 · SPI1 SCK", "SCK"), ("PA6 · SPI1 MISO", "MISO"), ("PA7 · SPI1 MOSI", "MOSI"), ("PA4 · W5500 CS", "CS"),
                   ("PB0 · W5500 RST", "RST")):
        con(r, a_, b_, "eth", s, w)
    pw(r, w, "3V3", "+3V3", 30); pw(r, w, "GND", "GND", 30); r.nc(*w["INT"])
    legend_notes(r, [
        "Every 3 s: GET /calling_units, finds its DEVICE_NAME, shows that counter's previous_token (leading zeros hidden).",
        "Power-up shows 0000; the first token read is the starting point; the display changes only on a NEW call.",
        "Network: server 192.168.0.180:8001 · display 192.168.0.230, MAC DE:AD:BE:EF:70:01 (unique per display).",
        "Segments ×7: pin → 4.7k pull-up to 3.3 V → 10k → BC547, collector → 1k → segment (pin HIGH = on).",
        "Digits ×4: pin → ULN2803 → 4.7k → BC557, emitter +12 V, collector → digit anode (pin HIGH = on).",
        "ULN2803 COM → +12 V; IN5–IN8 unused. Join 12 V GND with the Blue Pill GND. Supplies not drawn.",
    ], [("Power", "pwr"), ("GND", "gnd"), ("Segments", "seg"), ("Digits", "dig"), ("Ethernet SPI", "eth")], y=r.H-230)


UNO_R = [("D0", "D0/RX"), ("D1", "D1/TX"), ("D2", "D2"), ("D3", "D3"), ("D4", "D4"), ("D5", "D5"), ("D6", "D6"),
         ("D7", "D7"), ("D8", "D8"), ("D9", "D9"), ("D10", "D10/SS"), ("D11", "D11/MOSI"), ("D12", "D12/MISO"), ("D13", "D13/SCK")]
UNO_L = [("5V", "+5V"), ("GND", "GND")]


def wired_door_display(r):
    r.frame("WIRED QMS — DOOR DISPLAY (UNO + W5500 → display UNO)", "door_display_w550_network  ·  network side only", 0, 0, "")
    u = r.sym(640, 200, 230, "A1", "Arduino UNO (network)", UNO_L, UNO_R, "mcu", extra="ATmega328P")
    a2 = r.sym(1150, 200+30, 190, "A2", "Display UNO (door panel)", [("", "RX / D0"), ("", "GND")], [], "conn", nums=False)
    r.wire([u["D1/TX"], a2["RX / D0"]], "ser")
    r.t((u["D1/TX"][0]+a2["RX / D0"][0])/2, u["D1/TX"][1]-6, "token + newline · 9600 →", 11, "middle", "bold", NET["ser"])
    pw(r, a2, "GND", "GND")
    y5 = u["D5"][1]
    w = r.sym(1150, y5-30, 170, "U1", "W5500 Ethernet module",
              [("", "RST"), None, None, None, None, ("", "CS"), ("", "MOSI"), ("", "MISO"), ("", "SCK")],
              [("", "3V3"), ("", "GND"), ("", "INT")], "lora", nums=False, extra="RJ45 → LAN")
    for a, b in (("D5", "RST"), ("D10/SS", "CS"), ("D11/MOSI", "MOSI"), ("D12/MISO", "MISO"), ("D13/SCK", "SCK")):
        con(r, a, b, "eth", u, w)
    pw(r, w, "3V3", "+3V3", 30); pw(r, w, "GND", "GND", 30); r.nc(*w["INT"])
    for n in ("D0/RX", "D2", "D3", "D4", "D6", "D7", "D8", "D9"): r.nc(*u[n])
    pw(r, u, "+5V", "+5V"); pw(r, u, "GND", "GND")
    legend_notes(r, [
        "Every 2 s: GET /calling_units; when its counter's token changes, sends it as one text line on TX (D1), 9600.",
        "At start-up it sends 00. The second UNO reads the token on RX (D0) and drives the door panel.",
        "Network: server 192.168.0.180:8001 · door display 192.168.0.220, MAC DE:AD:BE:EF:DD:01.",
        "The display UNO's sketch is not in this repo. W5500 I/O is 5 V tolerant, so it wires straight to the UNO.",
        "Join GND of both UNOs. Unplug D1 → display UNO while uploading. Power supply not shown.",
    ], [("Power", "pwr"), ("GND", "gnd"), ("Ethernet SPI", "eth"), ("Serial to display UNO", "ser")], y=800)


def block(r, x, y, w, h, title, cls, lines, small=None):
    c, f = CLS[cls], TINT[cls]
    r.a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="12" fill="{f}" stroke="{c}" stroke-width="3.5"/>')
    r.a(f'<rect x="{x}" y="{y}" width="{w}" height="34" rx="12" fill="{c}"/><rect x="{x}" y="{y+20}" width="{w}" height="14" fill="{c}"/>')
    r.t(x+w/2, y+23, title, 15, "middle", "bold", "#fff")
    for k, s in enumerate(lines):
        r.a(f'<rect x="{x+16}" y="{y+48+k*44}" width="{w-32}" height="36" rx="6" fill="#fff" stroke="{c}" stroke-width="2.5"/>')
        r.t(x+w/2, y+71+k*44, s, 13, "middle", "bold", c)
    if small: r.t(x+w/2, y+h+20, small, 12, "middle", c="#455a64", italic=True)


def arrow(r, pts, net, both=False):
    r.wire(pts, net)
    def head(p1, p2):
        (x1, y1), (x2, y2) = p1, p2; c = NET[net]
        if x2 > x1: tri = f"{x2},{y2} {x2-12},{y2-7} {x2-12},{y2+7}"
        elif x2 < x1: tri = f"{x2},{y2} {x2+12},{y2-7} {x2+12},{y2+7}"
        elif y2 > y1: tri = f"{x2},{y2} {x2-7},{y2-12} {x2+7},{y2-12}"
        else: tri = f"{x2},{y2} {x2-7},{y2+12} {x2+7},{y2+12}"
        r.a(f'<polygon points="{tri}" fill="{c}"/>')
    head(pts[-2], pts[-1])
    if both: head(pts[1], pts[0])


def wired_overview(r):
    r.W, r.H = 1600, 1000
    r.frame("WIRED QMS (Ethernet / W5500) — system overview",
            "Calling units and displays talk HTTP to the QMS server · static IPs · one DEVICE_NAME per counter", 0, 0, "")
    block(r, 620, 120, 360, 200, "QMS SERVER", "gps", ["Raspberry Pi · 192.168.0.180:8001", "token printer · TV display"])
    block(r, 650, 400, 300, 110, "ETHERNET SWITCH", "passive", ["gateway / DNS 192.168.0.1"])
    arrow(r, [(800, 400), (800, 320)], "eth", both=True)
    block(r, 70, 620, 420, 250, "CALLING UNIT · cu1 · .201", "mcu", ["STM32 + W5500", "4×3 keypad + 16×2 LCD", "POST nextCall / randomCall / repeatCall"],
          "01-calling-unit")
    block(r, 590, 620, 420, 250, "LED DISPLAY · cu1 · .230", "conn", ["STM32 + W5500", "4-digit 7-segment", "GET /calling_units every 3 s"],
          "02-led-display")
    block(r, 1110, 620, 420, 250, "DOOR DISPLAY · cu1 · .220", "shield", ["UNO + W5500 → display UNO", "token on serial 9600", "GET /calling_units every 2 s"],
          "03-door-display")
    for x in (280, 800, 1320):
        arrow(r, [(800, 510), (800, 560), (x, 560), (x, 620)], "eth", both=False)
    r.t(900, 548, "Ethernet (RJ45)", 13, "middle", "bold", NET["eth"])
    r.notes_block(70, 945, ["For every extra counter: copy the three units, set DEVICE_NAME = cu2, cu3 …, and give each device its own IP and MAC."])
    return r.done()


# ----------------------------------------------------------------------
# LED QMS (Wi-Fi)
# ----------------------------------------------------------------------
def led_calling_unit(r):
    r.frame("LED QMS — CALLING UNIT (STM32 keypad + LCD  ⇄  ESP8266 Wi-Fi)",
            "4_Calling_Unit_STM/caller  +  3_Calling_Unit_ESP/wifi-keypad-transmitter-parallel  —  both LED QMS variants", 0, 0, "")
    L = [P("PA15", "LCD RS"), P("PB3", "LCD RW"), P("PB4", "LCD EN"), None, P("PB6", "LCD D4"), P("PB7", "LCD D5"),
         P("PB8", "LCD D6"), P("PB9", "LCD D7"), None, ("24", "3V3"), ("23", "GND")]
    R = [P("PA9", "USART1 TX"), P("PA10", "USART1 RX"), None, None, None, None, None,
         P("PB12", "ROW 1"), P("PB13", "ROW 2"), P("PB14", "ROW 3"), P("PB15", "ROW 4"),
         P("PA8", "COL 1"), P("PA11", "COL 2"), P("PA12", "COL 3")]
    s = stm(r, 640, 180, L, R)
    l = lcd(r, 300, 180)
    for a, b in (("PA15 · LCD RS", "RS"), ("PB3 · LCD RW", "RW"), ("PB4 · LCD EN", "E"), ("PB6 · LCD D4", "D4"),
                 ("PB7 · LCD D5", "D5"), ("PB8 · LCD D6", "D6"), ("PB9 · LCD D7", "D7")):
        con(r, b, a, "lcd", l, s)
    pw(r, s, "3V3", "+3V3"); pw(r, s, "GND", "GND")
    e = r.sym(1180, 180, 210, "U3", "ESP8266 (ESP-01 / NodeMCU)", [("", "RX0 / GPIO3"), ("", "TX0 / GPIO1")],
              [("", "3V3"), ("", "EN"), ("", "GND")], "gps", nums=False, extra="Wi-Fi client (DHCP)")
    con(r, "PA9 · USART1 TX", "RX0 / GPIO3", "ser", s, e); con(r, "PA10 · USART1 RX", "TX0 / GPIO1", "ser", s, e)
    mid = (s["PA9 · USART1 TX"][0] + e["RX0 / GPIO3"][0]) / 2
    r.t(mid, s["PA9 · USART1 TX"][1]-6, "(token) (****) (####) →", 11, "middle", "bold", NET["ser"])
    r.t(mid, s["PA10 · USART1 RX"][1]+18, "← (P C pend prev) (CONT) (DISC)", 11, "middle", "bold", NET["ser"])
    x3, y3 = e["3V3"]; xe, ye = e["EN"]
    r.wire([(x3, y3), (x3+20, y3), (x3+20, ye), (xe, ye)], "pwr"); r.junction(x3+20, y3, "pwr")
    r.wire([(x3+20, y3), (x3+45, y3)], "pwr"); r.power(x3+45, y3, "+3V3")
    pw(r, e, "GND", "GND", 30)
    k = keypad(r, 1180, 390)
    for a, b in (("PB12 · ROW 1", "ROW 1"), ("PB13 · ROW 2", "ROW 2"), ("PB14 · ROW 3", "ROW 3"), ("PB15 · ROW 4", "ROW 4"),
                 ("PA8 · COL 1", "COL 1"), ("PA11 · COL 2", "COL 2"), ("PA12 · COL 3", "COL 3")):
        con(r, a, b, "key", s, k)
    legend_notes(r, [
        "STM32 ⇄ ESP8266 on USART1, 2400 baud, frames in ( ). STM sends (token) / (****) next / (####) repeat.",
        "ESP sends the key to the main display 192.168.0.200 and the parallel display 192.168.0.201 over Wi-Fi.",
        "ESP replies with pending / previous token and CONT / DISC (Wi-Fi state) for the LCD.",
        "Set ssid / password in the ESP sketch. Both MCUs are 3.3 V: wire TX/RX directly, join GND.",
        "LCD runs at 5 V with RW held LOW by PB3; V0 to a 10k contrast pot. Power supply not shown.",
    ], [("Power", "pwr"), ("GND", "gnd"), ("LCD", "lcd"), ("STM ⇄ ESP serial", "ser"), ("Keypad", "key")], y=760)


def bjt_l(r, cx, cy, ref, val, pnp=False):
    """Transistor with the base on the RIGHT. Leads end at (cx-8, cy-22) top and (cx-8, cy+22) bottom.
    NPN: collector top, emitter bottom.  PNP: emitter top, collector bottom."""
    k = "#263238"
    r.a(f'<circle cx="{cx}" cy="{cy}" r="17" fill="#fff" stroke="{k}" stroke-width="2.6"/>')
    r.a(f'<line x1="{cx+6}" y1="{cy-11}" x2="{cx+6}" y2="{cy+11}" stroke="{k}" stroke-width="3.6"/>')
    r.a(f'<line x1="{cx+6}" y1="{cy}" x2="{cx+22}" y2="{cy}" stroke="{k}" stroke-width="2.6"/>')
    r.a(f'<polyline points="{cx+6},{cy-5} {cx-8},{cy-14} {cx-8},{cy-22}" fill="none" stroke="{k}" stroke-width="2.6"/>')
    r.a(f'<polyline points="{cx+6},{cy+5} {cx-8},{cy+14} {cx-8},{cy+22}" fill="none" stroke="{k}" stroke-width="2.6"/>')
    if pnp:   # arrow on the top (emitter) lead, pointing in
        r.a(f'<polygon points="{cx+6},{cy-5} {cx-3},{cy-6} {cx+1},{cy-12}" fill="{k}"/>')
    else:     # arrow on the bottom (emitter) lead, pointing out
        r.a(f'<polygon points="{cx-8},{cy+14} {cx+1},{cy+13} {cx-3},{cy+7}" fill="{k}"/>')
    r.t(cx-26, cy-1, ref, 12, "end", "bold", "#263238")
    r.t(cx-26, cy+13, val, 11, "end", c="#455a64")


def res_v(r, x, y1, y2, ref, val, net="pwr"):
    c = NET[net]
    r.a(f'<line x1="{x}" y1="{y1}" x2="{x}" y2="{y2}" stroke="{c}" stroke-width="3"/>')
    m = (y1 + y2) / 2
    r.a(f'<rect x="{x-7}" y="{m-13}" width="14" height="26" rx="2" fill="#fff" stroke="{c}" stroke-width="2.6"/>')
    r.t(x+12, m+5, f"{ref} {val}", 11, "start", "bold")


def rail(r, x, y, label):        # small power bar with the label on its right
    c = NET["pwr"]
    r.a(f'<line x1="{x-10}" y1="{y}" x2="{x+10}" y2="{y}" stroke="{c}" stroke-width="3.4"/>')
    r.t(x+14, y+5, label, 12, "start", "bold", c)


def gnd_s(r, x, y):              # compact ground
    c = NET["gnd"]
    r.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+6}" stroke="{c}" stroke-width="3"/>')
    for k, hw in enumerate((10, 6, 2)):
        r.a(f'<line x1="{x-hw}" y1="{y+6+k*5}" x2="{x+hw}" y2="{y+6+k*5}" stroke="{c}" stroke-width="3"/>')


def seg_dig_drivers(r, s, segK, digK, title, sub):
    """Common-anode 12 V display on the left; BC547 segment drivers and ULN2803 → BC557 digit drivers
    between it and the STM32 (STM32 at x=1030, left pins end at x=1000, pitch 80)."""
    segY = [s[k][1] for k in segK]
    digY = [s[k][1] for k in digK]
    # ---------------- display (common anode, 12 V digits) ----------------
    DX1, DX2 = 40, 280
    DY1, DY2 = segY[0] - 30 - 70, digY[-1] + 30 + 50
    c, f = CLS["conn"], TINT["conn"]
    r.a(f'<rect x="{DX1}" y="{DY1-26}" width="{DX2-DX1}" height="{DY2-DY1+26}" rx="10" fill="{f}" stroke="{c}" stroke-width="3.5"/>')
    r.a(f'<path d="M{DX1+1.75},{DY1+6} V{DY1-16} Q{DX1+1.75},{DY1-24.25} {DX1+10},{DY1-24.25} H{DX2-10} '
        f'Q{DX2-1.75},{DY1-24.25} {DX2-1.75},{DY1-16} V{DY1+6} Z" fill="{c}"/>')
    r.t((DX1+DX2)/2, DY1-5, title, 14, "middle", "bold", "#fff")
    r.t(DX1+14, DY1+26, "common anode · 12 V digits", 12, c="#455a64", italic=True)
    r.t(DX2, DY2+18, "DS1", 12, "end", "bold", c)
    r.t(DX1, DY2+18, sub, 12, c="#455a64", italic=True)
    for i in range(min(4, len(digK))):
        gx, gy = DX1 + 22 + i * 26, DY1 + 44
        for (x1, y1, x2, y2) in ((4, 0, 16, 0), (18, 2, 18, 16), (18, 20, 18, 34), (4, 36, 16, 36), (2, 20, 2, 34),
                                 (2, 2, 2, 16), (4, 18, 16, 18)):
            r.a(f'<line x1="{gx+x1}" y1="{gy+y1}" x2="{gx+x2}" y2="{gy+y2}" stroke="{NET["seg"]}" stroke-width="3.5" stroke-linecap="round"/>')

    def dpin(y, name):
        r.a(f'<line x1="{DX2}" y1="{y}" x2="{DX2+30}" y2="{y}" stroke="#263238" stroke-width="3"/>')
        r.t(DX2-9, y+5, name, 13, "end", "bold")

    # ---------------- segment drivers: pin → 4.7k pull-up → 10k → BC547 → 1k → segment ----------------
    for i, (y, ch) in enumerate(zip(segY, "ABCDEFG")):
        xs = s[segK[i]][0]
        r.wire([(xs, y), (930, y)], "seg")
        r.junction(965, y, "seg")
        res_v(r, 965, y, y - 46, f"R{1+i}", "4.7k")
        rail(r, 965, y - 46, "+3V3")
        r.res(870, y, f"R{8+i}", "10k")
        bjt_l(r, 830, y, f"Q{1+i}", "BC547")
        r.wire([(852, y), (870, y)], "seg")
        gnd_s(r, 822, y + 22)
        yd = y - 30
        r.wire([(822, y - 22), (822, yd), (700, yd)], "seg")
        r.res(640, yd, f"R{15+i}", "1k")
        r.wire([(640, yd), (DX2 + 30, yd)], "seg")
        dpin(yd, f"SEG {ch}")

    # ---------------- digit drivers: pin → ULN2803 → 4.7k → BC557 (emitter +12 V) → digit anode ----------------
    UX1, UX2 = 864, 976
    UY1, UY2 = digY[0] - 40, digY[-1] + 40
    r.a(f'<rect x="{UX1}" y="{UY1}" width="{UX2-UX1}" height="{UY2-UY1}" rx="8" fill="#fffde7" stroke="#455a64" stroke-width="3"/>')
    mx, my = (UX1+UX2)/2, (UY1+UY2)/2
    r.a(f'<text x="{mx}" y="{my}" font-size="16" font-weight="bold" text-anchor="middle" fill="#263238" '
        f'transform="rotate(-90 {mx} {my})">ULN2803  (U4)</text>')
    # COM (pin 10) → +12 V,  GND (pin 9)
    r.wire([(UX1+70, UY1), (UX1+70, UY1-16)], "pwr"); rail(r, UX1+70, UY1-16, "+12V")
    r.t(UX1+70, UY1+15, "COM 10", 10, "middle", "bold", "#c62828")
    r.t(UX1+40, UY2-7, "GND 9", 10, "middle", "bold", "#111")
    r.wire([(UX1+40, UY2), (UX1+40, UY2+8)], "gnd"); gnd_s(r, UX1+40, UY2+8)
    for i, y in enumerate(digY):
        n = i + 1
        xs = s[digK[i]][0]
        r.wire([(xs, y), (UX2, y)], "dig")
        r.t(UX2-6, y+4, f"IN{n}", 10, "end", "bold", NET["dig"]); r.t(UX2+6, y-6, str(n), 9, "start", "bold", "#78909c")
        r.t(UX1+6, y+4, f"OUT{n}", 10, "start", "bold", NET["dig"]); r.t(UX1-6, y-6, str(19-n), 9, "end", "bold", "#78909c")
        r.wire([(UX1, y), (850, y)], "dig")
        r.res(790, y, f"R{22+i}", "4.7k")
        bjt_l(r, 740, y, f"Q{8+i}", "BC557", pnp=True)
        r.wire([(762, y), (790, y)], "dig")
        r.wire([(732, y - 22), (732, y - 30)], "pwr"); rail(r, 732, y - 30, "+12V")
        yd = y + 30
        r.wire([(732, y + 22), (732, yd), (DX2 + 30, yd)], "dig")
        dpin(yd, f"DIGIT {n}")



def led_display_unit(r):
    r.W, r.H = 1960, 1960
    r.frame("LED QMS — TOKEN DISPLAY (ESP8266 Wi-Fi  ⇄  STM32 central_wifi → drivers → 8 digits)",
            "1_Main_Display_ESP (.200) or 2_Parallel_Display_ESP (.201)  +  New Dis STM 18-12-25/central_wifi", 0, 0, "")
    PT = 80
    L = [P("PB12", "SEG A"), P("PB13", "SEG B"), P("PB14", "SEG C"), P("PB15", "SEG D"), P("PA8", "SEG E"),
         P("PA11", "SEG F"), P("PA12", "SEG G"), P("PA0", "DIGIT 1"), P("PA15", "DIGIT 2"), P("PB3", "DIGIT 3"),
         P("PB4", "DIGIT 4"), P("PB6", "DIGIT 5"), P("PB7", "DIGIT 6"), P("PB1", "DIGIT 7"), P("PC13", "DIGIT 8"),
         None, ("24", "3V3"), ("23", "GND")]
    R = [P("PC14", "SoftSerial RX"), P("PC15", "SoftSerial TX"), None, P("PA9", "USART1 TX"), P("PA10", "USART1 RX")]
    s = r.sym(1030, 160, 270, "U1", "STM32F103C8T6 (Blue Pill)", L, R, "mcu", pitch=PT,
              extra="TIM2 1 kHz multiplex · LQFP48 pin numbers")
    pw(r, s, "3V3", "+3V3"); pw(r, s, "GND", "GND")

    segK = [f"{p} · SEG {c}" for p, c in zip(("PB12", "PB13", "PB14", "PB15", "PA8", "PA11", "PA12"), "ABCDEFG")]
    digK = [f"{p} · DIGIT {i+1}" for i, p in enumerate(("PA0", "PA15", "PB3", "PB4", "PB6", "PB7", "PB1", "PC13"))]
    seg_dig_drivers(r, s, segK, digK, "7-segment display (2 × 4)", "2 lines: counter + 3-digit token")

    # ---------------- ESP8266 ----------------
    e = r.sym(1580, 160, 210, "U2", "ESP8266 display (Wi-Fi)", [("", "TX0 / GPIO1"), ("", "RX0 / GPIO3")],
              [("", "3V3"), ("", "EN"), ("", "GND")], "gps", nums=False, pitch=PT, extra="static IP .200 main / .201 parallel")
    con(r, "PC14 · SoftSerial RX", "TX0 / GPIO1", "ser", s, e); con(r, "PC15 · SoftSerial TX", "RX0 / GPIO3", "ser", s, e)
    mid = (s["PC14 · SoftSerial RX"][0] + e["TX0 / GPIO1"][0]) / 2
    r.t(mid, s["PC14 · SoftSerial RX"][1]-8, "← (DISPtoken|counter) (SETDATE…) (RESET)", 10, "middle", "bold", NET["ser"])
    r.t(mid, s["PC15 · SoftSerial TX"][1]+20, "(DATE…) →   9600", 10, "middle", "bold", NET["ser"])
    x3, y3 = e["3V3"]; xe, ye = e["EN"]
    r.wire([(x3, y3), (x3+20, y3), (x3+20, ye), (xe, ye)], "pwr"); r.junction(x3+20, y3, "pwr")
    r.wire([(x3+20, y3), (x3+45, y3)], "pwr"); r.power(x3+45, y3, "+3V3")
    pw(r, e, "GND", "GND", 30)
    x, y = s["PA9 · USART1 TX"]; r.wire([(x, y), (x+40, y)], "ser"); r.glabel(x+40, y, "AUX TX (AN… out)", "right", "ser")
    x, y = s["PA10 · USART1 RX"]; r.wire([(x, y), (x+40, y)], "ser"); r.glabel(x+40, y, "AUX RX (DISP… in)", "right", "ser")

    # ---------------- DS1307 ----------------
    rt = r.sym(1580, 760, 170, "U3", "DS1307 RTC", [("", "VCC"), ("", "GND"), ("", "SCL"), ("", "SDA")], [], "passive",
               nums=False, pitch=40, extra="I²C 0x68 (Wire)")
    for n, lab_ in (("SCL", "PB6 · I2C1 SCL"), ("SDA", "PB7 · I2C1 SDA")):
        x, y = rt[n]; r.wire([(x, y), (x-40, y)], "i2c"); r.glabel(x-40, y, lab_, "left", "i2c")
    pw(r, rt, "VCC", "+5V"); pw(r, rt, "GND", "GND")
    # warning
    wx, wy = 1490, 1020
    r.a(f'<rect x="{wx}" y="{wy}" width="400" height="104" rx="10" fill="#ffebee" stroke="#c62828" stroke-width="3"/>')
    for k, t in enumerate(["CHECK: Wire (DS1307) uses PB6 / PB7 by", "default on the Blue Pill, but the display",
                           "also drives DIGIT 5 / 6 on PB6 / PB7.", "Move the RTC to I2C2 (PB10/PB11) or the digits."]):
        r.t(wx+16, wy+26+k*21, t, 13, "start", "bold" if k == 0 else "normal", "#b71c1c")
    # driver summary
    bx, by = 1490, 1180
    r.a(f'<rect x="{bx}" y="{by}" width="400" height="230" rx="10" fill="#f5f5f5" stroke="#455a64" stroke-width="2.5"/>')
    for k, t in enumerate(["DRIVERS (same as the countdown timer)",
                           "Segments ×7: pin → 4.7k pull-up to 3.3 V",
                           "  → 10k → BC547 base, emitter GND,",
                           "  collector → 1k → segment cathode.",
                           "Digits ×8: pin → ULN2803 IN → OUT",
                           "  → 4.7k → BC557 base, emitter +12 V,",
                           "  collector → digit common anode.",
                           "ULN2803 COM (10) → +12 V, GND (9) → GND.",
                           "Pin HIGH = segment on, pin HIGH = digit on",
                           "(firmware unchanged)."]):
        r.t(bx+16, by+26+k*21, t, 13, "start", "bold" if k == 0 else "normal", "#263238")

    legend_notes(r, [
        "ESP8266 runs the Wi-Fi server (callers connect to it) and sends (DISPtoken|counter) to the STM32 on PC14, 9600.",
        "STM32 shows the last 2 calls: 2 lines × (1 counter digit + 3 token digits) = DIGIT 1–8, multiplexed at 1 kHz.",
        "USART1 (PA9/PA10): extra port — sends AN… announcement lines out, also accepts DISP… in.",
        "POS printer variant: main display ESP prints tickets to 192.168.0.100:9100; parallel display mirrors (.201).",
        "+12 V = display supply (BC557 emitters, ULN2803 COM); join its GND with the Blue Pill GND. Supplies not drawn.",
    ], [("Power", "pwr"), ("GND", "gnd"), ("Segments", "seg"), ("Digits", "dig"), ("Serial", "ser"), ("I²C RTC", "i2c")], y=r.H-210)


def led_overview(r):
    r.W, r.H = 1600, 1040
    r.frame("LED QMS (Wi-Fi) — system overview",
            "POS_PRINTER_PARALLEL_FAST_LED and Parallel_display_QMS_printerless_LED", 0, 0, "")
    block(r, 620, 110, 360, 110, "Wi-Fi ROUTER", "passive", ["gateway 192.168.0.1"])
    block(r, 70, 300, 420, 250, "CALLING UNITS (up to 9)", "mcu", ["STM32 keypad + LCD", "⇄ serial 2400 ⇄", "ESP8266 Wi-Fi (DHCP)"], "01-calling-unit")
    block(r, 590, 300, 420, 250, "MAIN DISPLAY · 192.168.0.200", "conn", ["ESP8266 server", "⇄ serial 9600 ⇄", "STM32 + 8 digits + DS1307"], "02-display-unit")
    block(r, 1110, 300, 420, 250, "PARALLEL DISPLAY · .201", "conn", ["ESP8266 (mirror)", "⇄ serial 9600 ⇄", "STM32 + 8 digits"], "02-display-unit")
    for x in (280, 800, 1320):
        arrow(r, [(800, 220), (800, 260), (x, 260), (x, 300)], "eth", both=True) if x != 800 else arrow(r, [(800, 220), (800, 300)], "eth", both=True)
    r.t(990, 252, "Wi-Fi", 13, "middle", "bold", NET["eth"])
    arrow(r, [(490, 425), (590, 425)], "ser"); arrow(r, [(1010, 425), (1110, 425)], "ser")
    r.t(540, 412, "call", 12, "middle", "bold", NET["ser"]); r.t(1060, 412, "mirror", 12, "middle", "bold", NET["ser"])
    r.t(1060, 448, "(printerless)", 11, "middle", c="#455a64")
    block(r, 590, 650, 420, 120, "POS PRINTER · 192.168.0.100:9100", "shield", ["POS variant only: main display prints tickets"])
    arrow(r, [(800, 578), (800, 650)], "eth")
    # variant table
    x, y = 70, 830
    r.a(f'<rect x="{x}" y="{y}" width="1460" height="170" rx="12" fill="#fff3e0" stroke="#e65100" stroke-width="3.5"/>')
    r.a(f'<rect x="{x}" y="{y}" width="1460" height="34" rx="12" fill="#e65100"/><rect x="{x}" y="{y+20}" width="1460" height="14" fill="#e65100"/>')
    r.t(x+730, y+23, "TWO VARIANTS — same hardware", 15, "middle", "bold", "#fff")
    rows = [("POS_PRINTER_PARALLEL_FAST_LED", "tokens issued by the POS printer buttons; main display prints tickets; parallel display does not print"),
            ("Parallel_display_QMS_printerless_LED", "USE_PRINTER 0: tokens START…END set in the app, called in order with NEXT; main forwards to parallel"),
            ("New Dis STM 18-12-25 / central_wifi", "STM32 display firmware (8 digits + DS1307) used behind the display ESP8266")]
    for k, (a_, b_) in enumerate(rows):
        r.t(x+24, y+70+k*36, a_, 14, "start", "bold", "#bf360c"); r.t(x+420, y+70+k*36, b_, 13, "start", "normal", "#263238")
    return r.done()


def render(fn):
    r = Bold(); fn(r); return r.done()


def write_pdf(path, svgs):
    """One page per diagram (needs: pip install cairosvg pypdf)."""
    import io, cairosvg
    from pypdf import PdfWriter, PdfReader
    w = PdfWriter()
    for svg in svgs:
        for pg in PdfReader(io.BytesIO(cairosvg.svg2pdf(bytestring=svg.replace("⇄", "↔").encode("utf-8")))).pages:
            w.add_page(pg)
    with open(path, "wb") as f:
        w.write(f)


if __name__ == "__main__":
    out = sys.argv[1]
    wired = [("00-system-overview", wired_overview), ("01-calling-unit", wired_calling_unit),
             ("02-led-display", wired_led_display), ("03-door-display", wired_door_display)]
    d = os.path.join(out, "wired_qms_sysyem/circuit"); os.makedirs(d, exist_ok=True)
    for name, fn in wired:
        open(os.path.join(d, name + ".svg"), "w").write(fn(Bold()) if fn is wired_overview else render(fn))
    # LED QMS: one PDF, a page per diagram (overview, calling unit, token display)
    d = os.path.join(out, "LED_QMS/circuit"); os.makedirs(d, exist_ok=True)
    write_pdf(os.path.join(d, "LED_QMS_Circuit_Diagram.pdf"),
              [led_overview(Bold()), render(led_calling_unit), render(led_display_unit)])
    print("ok")
