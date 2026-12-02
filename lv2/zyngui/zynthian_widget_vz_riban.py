# -*- coding: utf-8 -*-
# ******************************************************************************
# ZYNTHIAN PROJECT: Zynthian widget for "VZ-riban"
#
# Plugin: <urn:riban:vz-riban>
# Declared as a zyngui:widget LV2 UI (see the bundle's manifest.ttl).
#
# The voice as it sounds, from the plugin's outputs (SPEC.md "Outputs"), so it follows presets, the controls and
# a SysEx voice dump alike:
#
#   IPD GRAND                                          3 notes
#   A  PHASE       B  MIX         C  RING        D  MIX
#   [M1] > [M2] →  [M3] + [M4]    [M5] × [M6]    [M7] + [M8]
#
# Each module's box is lit by its envelope now (the loudest note's), and drawn dim when the module is off. An arrow
# between two lines: EXT PHASE, the first line's output modulates the next one's.
#
# Copyright (C) 2026 riban
# License: GPL-3.0-only
# ******************************************************************************

import math
import tkinter

from zyngui import zynthian_gui_config
from zyngui import zynthian_widget_base

MODES = (("MIX", "+"), ("PHASE", ">"), ("RING", "×"))
STEPS = 24          # brightness steps of a lit module (fill colours are made once)
FLOOR_DB = -48.0    # an envelope this low (or lower) draws as unlit


def name_from(monitors):
    """The voice name from name_1 .. name_4: 3 characters each, 7 bits a character, the first in the top bits."""
    chars = []
    for k in range(1, 5):
        x = int(monitors.get(f"name_{k}", 0) or 0)
        for shift in (14, 7, 0):
            c = (x >> shift) & 0x7F
            chars.append(chr(c) if 32 <= c < 127 else " ")
    return "".join(chars).strip()


def env_step(env):
    """An envelope (linear 0..1) as a brightness step 0..STEPS, in dB so quiet modules still show."""
    if not env or env <= 0.0:
        return 0
    db = 20.0 * math.log10(min(1.0, env))
    return max(0, min(STEPS, int(round(STEPS * (1.0 - db / FLOOR_DB)))))


class zynthian_widget_vz_riban(zynthian_widget_base.zynthian_widget_base):

    def __init__(self, parent):
        super().__init__(parent)
        # Half-height widget: the list of pages stays visible above it
        self.rows = max(1, self.rows // 2)
        self.widget_canvas = tkinter.Canvas(self, highlightthickness=0, relief='flat',
                                            bg=zynthian_gui_config.color_bg)
        self.widget_canvas.grid(sticky='news')
        cv = self.widget_canvas
        tx = zynthian_gui_config.color_panel_tx

        # the lit colours: the panel colour to color_on, in STEPS steps
        self.fills = [self.blend(zynthian_gui_config.color_panel_bg, zynthian_gui_config.color_on, i / STEPS)
                      for i in range(STEPS + 1)]
        self.off_fill = zynthian_gui_config.color_bg
        self.off_tx = zynthian_gui_config.color_off

        # all canvas items, once
        self.name = cv.create_text(0, 0, anchor=tkinter.W, text="", fill=tx)
        self.notes = cv.create_text(0, 0, anchor=tkinter.E, text="", fill=zynthian_gui_config.color_tx_off)
        self.line_label = []
        self.mode_sym = []
        self.box = []
        self.box_tx = []
        self.ext = []
        for l in range(4):
            self.line_label.append(cv.create_text(0, 0, anchor=tkinter.W, text="", fill=tx))
            self.mode_sym.append(cv.create_text(0, 0, anchor=tkinter.CENTER, text="", fill=tx))
            for m in (2 * l, 2 * l + 1):
                self.box.append(cv.create_rectangle(0, 0, 0, 0, fill=self.fills[0], outline=tx, width=1))
                self.box_tx.append(cv.create_text(0, 0, anchor=tkinter.CENTER, text=f"M{m + 1}", fill=tx))
            if l < 3:
                self.ext.append(cv.create_line(0, 0, 0, 0, fill=zynthian_gui_config.color_hl, width=2,
                                               arrow=tkinter.LAST, state=tkinter.HIDDEN))
        self.last = {}

    @staticmethod
    def blend(c0, c1, t):
        def rgb(c):
            c = c.lstrip("#")
            if len(c) == 3:
                c = "".join(ch * 2 for ch in c)
            return [int(c[i:i + 2], 16) for i in (0, 2, 4)]
        try:
            a, b = rgb(c0), rgb(c1)
        except ValueError:
            return c1 if t > 0.5 else c0
        return "#%02x%02x%02x" % tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

    def on_size(self, event):
        if not super().on_size(event):
            return
        cv = self.widget_canvas
        w, h = self.width, self.height
        pad = max(4, int(w * 0.012))
        top_h = h * 0.26
        label_h = h * 0.2
        col_w = (w - pad) / 4
        gap = col_w * 0.18                      # room for the EXT arrow at the right of a column
        box_w = (col_w - gap - pad) * 0.36
        sym_w = (col_w - gap - pad) - 2 * box_w
        y_label = top_h + label_h / 2
        y0, y1 = top_h + label_h + pad / 2, h - pad
        ff = zynthian_gui_config.font_family
        font_name = (ff, max(9, int(min(top_h * 0.5, w * 0.035))))
        font_label = (ff, max(7, int(min(label_h * 0.55, col_w * 0.075))))
        font_box = (ff, max(7, int(min(box_w * 0.26, (y1 - y0) * 0.35))))
        font_sym = (ff, max(8, int(min(sym_w * 0.55, (y1 - y0) * 0.45))))
        cv.coords(self.name, pad, top_h / 2)
        cv.itemconfigure(self.name, font=font_name)
        cv.coords(self.notes, w - pad, top_h / 2)
        cv.itemconfigure(self.notes, font=font_label)
        for l in range(4):
            x = pad + l * col_w
            cv.coords(self.line_label[l], x, y_label)
            cv.itemconfigure(self.line_label[l], font=font_label)
            for k, m in enumerate((2 * l, 2 * l + 1)):
                bx = x + k * (box_w + sym_w)
                cv.coords(self.box[m], bx, y0, bx + box_w, y1)
                cv.coords(self.box_tx[m], bx + box_w / 2, (y0 + y1) / 2)
                cv.itemconfigure(self.box_tx[m], font=font_box)
            cv.coords(self.mode_sym[l], x + box_w + sym_w / 2, (y0 + y1) / 2)
            cv.itemconfigure(self.mode_sym[l], font=font_sym)
            if l < 3:
                ax = x + 2 * box_w + sym_w
                cv.coords(self.ext[l], ax + gap * 0.12, (y0 + y1) / 2, ax + gap + pad * 0.6, (y0 + y1) / 2)
                cv.itemconfigure(self.ext[l], width=max(2, int(h * 0.02)))
        self.last = {}                          # redraw everything with the new geometry

    def refresh_gui(self):
        mon = self.monitors or {}
        cv = self.widget_canvas

        name = name_from(mon)
        if self.last.get("name") != name:
            self.last["name"] = name
            cv.itemconfigure(self.name, text=name)

        notes = int(mon.get("notes", 0) or 0)
        if self.last.get("notes") != notes:
            self.last["notes"] = notes
            cv.itemconfigure(self.notes, text=f"{notes} note{'' if notes == 1 else 's'}" if notes else "")

        layout = int(mon.get("layout", 0) or 0)
        if self.last.get("layout") != layout:
            self.last["layout"] = layout
            for l in range(4):
                mode = min(2, (layout >> (2 * l)) & 3)
                cv.itemconfigure(self.line_label[l], text=f"{'ABCD'[l]}  {MODES[mode][0]}")
                cv.itemconfigure(self.mode_sym[l], text=MODES[mode][1])
                if l < 3:
                    cv.itemconfigure(self.ext[l], state=tkinter.NORMAL if layout >> (8 + l) & 1 else tkinter.HIDDEN)
            for m in range(8):
                self.last.pop(f"m{m}", None)    # on/off may have changed: redraw the boxes

        for m in range(8):
            on = bool(layout >> (11 + m) & 1)
            step = env_step(mon.get(f"m{m + 1}_env", 0.0)) if on else -1
            if self.last.get(f"m{m}") == step:
                continue
            self.last[f"m{m}"] = step
            if on:
                cv.itemconfigure(self.box[m], fill=self.fills[step], outline=zynthian_gui_config.color_panel_tx, dash=())
                cv.itemconfigure(self.box_tx[m], fill=zynthian_gui_config.color_panel_tx)
            else:
                cv.itemconfigure(self.box[m], fill=self.off_fill, outline=self.off_tx, dash=(2, 2))
                cv.itemconfigure(self.box_tx[m], fill=self.off_tx)
