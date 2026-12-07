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
#   IPD GRAND             Module levels: ■ heard ■ modulating          3 notes
#   A  PHASE       B  MIX         C  RING        D  MIX
#   [M1] > [M2] →  [M3] + [M4]    [M5] × [M6]    [M7] + [M8]
#
# Each module's box has a level bar: its envelope now (the loudest note's), in dB. Orange: the module is heard.
# Blue: it only shapes another module's sound (a modulator: the first of a PHASE or RING line, or both modules of a
# line that EXT PHASE sends on to the next). A dashed box: the module is off. An arrow between two lines: EXT PHASE.
#
# The module editor: the module the Module control selects has a highlighted box (PITCH: none). Its knobs keep
# their names; their ranges and values are the plugin's (zynthian_engine_jalv: dynamic range).
#
# Graphs: on a page of the module editor that edits a curve, the widget draws that curve for the module selected
# instead of the diagram, as the VZ-1's DISPLAY (firmware/src/vz_ui.h draw_env_graph, draw_kf_graph,
# draw_vel_graph): the envelope (Envelope, Env 1-2 .. 7-8), the key follow (Key follow 1-2 .. 5-6), the velocity
# curves (Velocity) and the rate key follow (Rate key follow 1-2 .. 5-6). The steps or points the page's knobs edit
# are highlighted. The values are the knobs' outputs (<sym>_val), so the graph follows the knobs, presets and
# SysEx dumps alike; it is drawn again only when one changes.
# The envelope graph has playheads: a dot on the line for each note sounding, where it is in the envelope
# (env_target, env_pos_1..8), moved (not drawn again) only when its note's position changes.
#
# Dragging a graph's nodes (mouse or touch): an envelope's step (across: its rate, the step's width; up / down: its
# level) or a key follow's point (across: its key, kept between its neighbours'; up / down: its level or rate). The
# knobs are set as turning them would (zctrl.set_value: the engine sends <sym>_set); the graph shows the value set
# until the knob's output catches up, and an envelope keeps its scale while a step is dragged.
#
# Light on the UI: the canvas items are made once; a bar's rectangle moves only when its height in pixels changes
# (the plugin updates its levels ~15 times a second, in 3 dB steps), and nothing is touched while no note sounds
# and every bar is already empty.
#
# Copyright (C) 2026 riban
# License: GPL-3.0-only
# ******************************************************************************

import math
import tkinter
from time import monotonic

from zyngui import zynthian_gui_config
from zyngui import zynthian_widget_base

MODES = (("MIX", "+"), ("PHASE", ">"), ("RING", "×"))
PLAY_MODES = ("", "COMBI", "OP MEM", "MULTI")   # the Mode control, short (NORMAL: not shown)
FLOOR_DB = -48.0    # an envelope this low (or lower) draws as an empty bar
HEARD = "#f99e33"   # a heard module's bar (as the native GUI)
MODULATING = "#40adf2"  # a modulator's bar
PLAYHEAD = "#ff45c8"    # the envelope's playheads (as the native GUI and VZ Editor): no other mark is magenta

TARGETS = ("M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "PITCH")
GRAPH_TITLES = {"env": "ENVELOPE", "kf": "KEY FOLLOW", "vel": "VELOCITY", "kfr": "RATE KEY FOLLOW (all envelopes)"}
NOTE_NAMES = ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")


def vel_curve(c, v):
    """Velocity curve c (1..8) at velocity v (0..127) -> 0..1, as the firmware's VZ_VELCURVE (tools/gen_vz_tables.py)"""
    x = v / 127
    c -= 1
    if c == 0:
        return x
    if c in (1, 2, 3):
        return 1 - (1 - x) ** (1 + c)
    if c in (4, 5, 6):
        return x ** (c - 2)
    return 0.5 - 0.5 * math.cos(math.pi * x)


def graph_page(zctrls):
    """The graph a page of controllers edits ("env", "kf", "vel", "kfr" or None), and the steps / points (1-based)
    its knobs edit"""
    kind, marks = None, set()
    for z in zctrls or ():
        sym = getattr(z, "symbol", "") or ""
        for prefix, k in (("kfr_", "kfr"), ("kf_", "kf"), ("vel_", "vel"), ("env_", "env")):
            if sym.startswith(prefix):
                kind = kind or k
                tail = sym.rsplit("_", 1)[-1]
                if k == kind and tail.isdigit():
                    marks.add(int(tail))
                break
    return kind, frozenset(marks)


def name_from(monitors):
    """The voice name from name_1 .. name_4: 3 characters each, 7 bits a character, the first in the top bits."""
    chars = []
    for k in range(1, 5):
        x = int(monitors.get(f"name_{k}", 0) or 0)
        for shift in (14, 7, 0):
            c = (x >> shift) & 0x7F
            chars.append(chr(c) if 32 <= c < 127 else " ")
    return "".join(chars).strip()


def level_frac(env):
    """An envelope (linear 0..1) as a bar height 0..1, in dB so quiet modules still show."""
    try:
        env = float(env)
    except (TypeError, ValueError):
        return 0.0
    if env <= 0.0:
        return 0.0
    db = 20.0 * math.log10(min(1.0, env))
    return max(0.0, min(1.0, 1.0 - db / FLOOR_DB))


def heard(layout, m):
    """Module m (0..7) is heard, else it only modulates: its line is not sent on by EXT PHASE, and it is the line's
    second module or the line mixes the two."""
    line = m // 2
    if line < 3 and layout >> (8 + line) & 1:
        return False
    return bool(m & 1) or (layout >> (2 * line) & 3) == 0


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

        self.on_fill = zynthian_gui_config.color_panel_bg
        self.off_fill = zynthian_gui_config.color_bg
        self.off_tx = zynthian_gui_config.color_off
        self.track_fill = zynthian_gui_config.color_bg

        # all canvas items, once
        self.name = cv.create_text(0, 0, anchor=tkinter.W, text="", fill=tx)
        self.notes = cv.create_text(0, 0, anchor=tkinter.E, text="", fill=zynthian_gui_config.color_tx_off)
        self.legend = [cv.create_text(0, 0, anchor=tkinter.E, text="Level:", fill=tx),
                       cv.create_rectangle(0, 0, 0, 0, fill=HEARD, width=0),
                       cv.create_text(0, 0, anchor=tkinter.W, text="heard", fill=tx),
                       cv.create_rectangle(0, 0, 0, 0, fill=MODULATING, width=0),
                       cv.create_text(0, 0, anchor=tkinter.W, text="modulating", fill=tx)]
        self.line_label = []
        self.mode_sym = []
        self.box = []
        self.box_tx = []
        self.track = []
        self.bar = []
        self.ext = []
        for l in range(4):
            self.line_label.append(cv.create_text(0, 0, anchor=tkinter.W, text="", fill=tx))
            self.mode_sym.append(cv.create_text(0, 0, anchor=tkinter.CENTER, text="", fill=tx))
            for m in (2 * l, 2 * l + 1):
                self.box.append(cv.create_rectangle(0, 0, 0, 0, fill=self.on_fill, outline=tx, width=1))
                self.box_tx.append(cv.create_text(0, 0, anchor=tkinter.CENTER, text=f"M{m + 1}", fill=tx))
                self.track.append(cv.create_rectangle(0, 0, 0, 0, fill=self.track_fill, width=0))
                self.bar.append(cv.create_rectangle(0, 0, 0, 0, fill=HEARD, width=0, state=tkinter.HIDDEN))
            if l < 3:
                self.ext.append(cv.create_line(0, 0, 0, 0, fill=zynthian_gui_config.color_hl, width=2,
                                               arrow=tkinter.LAST, state=tkinter.HIDDEN))
        self.track_box = [(0, 0, 0, 0)] * 8     # each bar's track: x0, y0, x1, y1
        self.box_rect = [(0, 0, 0, 0)] * 8      # each module's box: x0, y0, x1, y1
        self.edit_box = cv.create_rectangle(0, 0, 0, 0, outline=zynthian_gui_config.color_hl, width=3,
                                            state=tkinter.HIDDEN)
        # the diagram's items (hidden while a graph shows), and the graph's title (in the top row)
        self.diagram_items = self.legend + self.line_label + self.mode_sym + self.box + self.box_tx + self.track + \
            self.bar + self.ext + [self.edit_box]
        self.graph_title = cv.create_text(0, 0, anchor=tkinter.CENTER, text="", fill=zynthian_gui_config.color_hl,
                                          state=tkinter.HIDDEN)
        # the envelope's playheads (env_pos_1..8): a dot per voice, made once, moved only when its position changes
        self.env_geo = None                     # the envelope as drawn: segments, sustain, end (draw_env)
        self.pos_dots = [cv.create_oval(0, 0, 0, 0, fill=PLAYHEAD, outline=zynthian_gui_config.color_bg, width=1,
                                        state=tkinter.HIDDEN, tags="envpos") for _ in range(16)]
        self.graph = None                       # the graph showing ("env", "kf", "vel", "kfr"), or None: the diagram
        self.last = {}
        self.nodes = []                         # the graph's nodes as drawn: (x, y, info) (see on_press)
        self.drag = None                        # the node dragged: {"i", "kind", "units", ...}
        self.pending = {}                       # values set by a drag, shown until the outputs say so: {<sym>_val: v}
        self.pending_until = 0
        self.last_graph = None
        self.font_small = (zynthian_gui_config.font_family, 8)
        self.top_h, self.pad = 0, 4
        cv.bind("<ButtonPress-1>", self.on_press)
        cv.bind("<B1-Motion>", self.on_motion)
        cv.bind("<ButtonRelease-1>", self.on_release)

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
        font_box = (ff, max(7, int(min(box_w * 0.22, (y1 - y0) * 0.17))))
        font_sym = (ff, max(8, int(min(sym_w * 0.55, (y1 - y0) * 0.45))))
        cv.coords(self.name, pad, top_h / 2)
        cv.itemconfigure(self.name, font=font_name)
        cv.coords(self.notes, w - pad, top_h / 2)
        cv.itemconfigure(self.notes, font=font_label)
        # the legend, in the top row between the name and the mode
        font_legend = (ff, max(7, int(font_label[1] * 0.8)))
        sq = max(6, int(font_legend[1] * 0.9))
        lx, ly = w * 0.42, top_h / 2   # (room at the right for the mode and the notes)
        cv.coords(self.legend[0], lx - pad / 2, ly)
        cv.coords(self.legend[1], lx, ly - sq / 2, lx + sq, ly + sq / 2)
        cv.coords(self.legend[2], lx + sq + pad / 2, ly)
        cv.coords(self.legend[3], lx + w * 0.1, ly - sq / 2, lx + w * 0.1 + sq, ly + sq / 2)
        cv.coords(self.legend[4], lx + w * 0.1 + sq + pad / 2, ly)
        for i in (0, 2, 4):
            cv.itemconfigure(self.legend[i], font=font_legend)
        cv.coords(self.graph_title, w * 0.55, top_h / 2)
        cv.itemconfigure(self.graph_title, font=font_label)
        self.font_small = font_legend
        self.top_h, self.pad = top_h, pad
        for l in range(4):
            x = pad + l * col_w
            cv.coords(self.line_label[l], x, y_label)
            cv.itemconfigure(self.line_label[l], font=font_label)
            for k, m in enumerate((2 * l, 2 * l + 1)):
                bx = x + k * (box_w + sym_w)
                cv.coords(self.box[m], bx, y0, bx + box_w, y1)
                self.box_rect[m] = (bx - 2, y0 - 2, bx + box_w + 2, y1 + 2)
                # the label at the top of the box, the bar's track below it
                ty = y0 + (y1 - y0) * 0.36
                cv.coords(self.box_tx[m], bx + box_w / 2, (y0 + ty) / 2 + 1)
                cv.itemconfigure(self.box_tx[m], font=font_box)
                inset = max(2, int(box_w * 0.15))
                self.track_box[m] = (bx + inset, ty, bx + box_w - inset, y1 - max(2, int(pad / 2)))
                cv.coords(self.track[m], *self.track_box[m])
            cv.coords(self.mode_sym[l], x + box_w + sym_w / 2, (y0 + y1) / 2)
            cv.itemconfigure(self.mode_sym[l], font=font_sym)
            if l < 3:
                ax = x + 2 * box_w + sym_w
                cv.coords(self.ext[l], ax + gap * 0.12, (y0 + y1) / 2, ax + gap + pad * 0.6, (y0 + y1) / 2)
                cv.itemconfigure(self.ext[l], width=max(2, int(h * 0.02)))
        self.last = {}                          # redraw everything with the new geometry
        self.last_graph = None

    def refresh_gui(self):
        mon = self.monitors or {}
        cv = self.widget_canvas
        self.update_edit(mon)
        self.update_graph(mon)
        self.update_env_pos(mon)

        name = name_from(mon)
        if self.last.get("name") != name:
            self.last["name"] = name
            cv.itemconfigure(self.name, text=name)

        notes = int(mon.get("notes", 0) or 0)
        try:
            mode = PLAY_MODES[int(self.processor.controllers_dict["mode"].value)]
        except Exception:
            mode = ""
        if self.last.get("notes") != (notes, mode):
            self.last["notes"] = (notes, mode)
            text = f"{notes} note{'' if notes == 1 else 's'}" if notes else ""
            cv.itemconfigure(self.notes, text=f"{mode}  {text}".strip())

        layout = int(mon.get("layout", 0) or 0)
        if self.last.get("layout") != layout:
            self.last["layout"] = layout
            for l in range(4):
                mode = min(2, (layout >> (2 * l)) & 3)
                cv.itemconfigure(self.line_label[l], text=f"{'ABCD'[l]}  {MODES[mode][0]}")
                cv.itemconfigure(self.mode_sym[l], text=MODES[mode][1])
                if l < 3:
                    cv.itemconfigure(self.ext[l], state=tkinter.NORMAL if layout >> (8 + l) & 1 else tkinter.HIDDEN)
            self.last.pop("bars_empty", None)
            for m in range(8):                  # on/off and heard/modulating may have changed
                on = bool(layout >> (11 + m) & 1)
                if on:
                    cv.itemconfigure(self.box[m], fill=self.on_fill, outline=zynthian_gui_config.color_panel_tx,
                                     dash=())
                    cv.itemconfigure(self.box_tx[m], fill=zynthian_gui_config.color_panel_tx)
                    cv.itemconfigure(self.track[m], state=tkinter.NORMAL)
                    cv.itemconfigure(self.bar[m], fill=HEARD if heard(layout, m) else MODULATING)
                else:
                    cv.itemconfigure(self.box[m], fill=self.off_fill, outline=self.off_tx, dash=(2, 2))
                    cv.itemconfigure(self.box_tx[m], fill=self.off_tx)
                    cv.itemconfigure(self.track[m], state=tkinter.HIDDEN)
                self.last.pop(f"bar{m}", None)  # redraw the bar

        # the level bars: a rectangle moves only when its height in pixels changes
        if self.graph or (not notes and self.last.get("bars_empty")):
            return
        empty = True
        for m in range(8):
            h = 0
            if layout >> (11 + m) & 1:
                x0, ty, x1, by = self.track_box[m]
                h = int(round((by - ty) * level_frac(mon.get(f"m{m + 1}_env", 0.0))))
            if h:
                empty = False
            if self.last.get(f"bar{m}") == h:
                continue
            self.last[f"bar{m}"] = h
            if h:
                x0, ty, x1, by = self.track_box[m]
                cv.coords(self.bar[m], x0, by - h, x1, by)
                cv.itemconfigure(self.bar[m], state=tkinter.NORMAL)
            else:
                cv.itemconfigure(self.bar[m], state=tkinter.HIDDEN)
        self.last["bars_empty"] = empty

    # ---- the module editor
    def update_edit(self, mon):
        """Highlight the module the Module control selects"""
        try:
            target = int(self.processor.controllers_dict["module"].value)
        except Exception:
            return
        if self.last.get("module") == target:
            return
        self.last["module"] = target
        if 0 <= target < 8 and not self.graph:
            self.widget_canvas.coords(self.edit_box, *self.box_rect[target])
            self.widget_canvas.itemconfigure(self.edit_box, state=tkinter.NORMAL)
        else:
            self.widget_canvas.itemconfigure(self.edit_box, state=tkinter.HIDDEN)

    # ---- the graphs
    def update_graph(self, mon):
        """Show the graph of the page showing (or the diagram), drawn again when what it shows changes"""
        try:
            kind, marks = graph_page(self.zyngui_control.zcontrollers)
            target = int(self.processor.controllers_dict["module"].value)
        except Exception:
            kind, marks, target = None, frozenset(), 0
        cv = self.widget_canvas
        if kind != self.graph:
            self.graph = kind
            state = tkinter.HIDDEN if kind else tkinter.NORMAL
            for item in self.diagram_items:
                cv.itemconfigure(item, state=state)
            cv.itemconfigure(self.graph_title, state=tkinter.NORMAL if kind else tkinter.HIDDEN)
            if not kind:
                cv.delete("graph")
                self.last = {"name": self.last.get("name"), "notes": self.last.get("notes")}   # the diagram again
                self.last_graph = None
                return
        if not kind:
            return
        if self.pending:                        # a drag's values, until the outputs catch up (1 s at most)
            if not self.drag and monotonic() > self.pending_until:
                self.pending = {}
            for k, v in list(self.pending.items()):
                if mon.get(k) == v and not self.drag:
                    del self.pending[k]
            mon = {**mon, **self.pending}
        keys = [k for k in mon if k.endswith("_val") and (k.startswith(kind + "_") or (kind == "vel" and k.startswith("vel_")))]
        if kind == "env":
            keys = [k for k in mon if k.startswith("env_") and k.endswith(("_val", "_min"))]
        data = tuple(sorted((k, mon.get(k)) for k in keys))
        key = (kind, marks, target, data, self.width, self.height, self.drag and self.drag["i"])
        if key == self.last_graph:
            return
        self.last_graph = key
        title = f"{TARGETS[target] if kind != 'kfr' else ''}  {GRAPH_TITLES[kind]}".strip()
        cv.itemconfigure(self.graph_title, text=title)
        cv.delete("graph")
        self.nodes = []
        self.env_geo = None
        self.last.pop("env_pos", None)          # the playhead: placed again on what is drawn now
        if kind == "env":
            self.draw_env(mon, marks)
        elif kind == "vel":
            self.draw_vel(mon, target == 8)
        else:
            self.draw_kf(mon, kind, marks)

    def graph_box(self):
        """The plot area: x0, y0, x1, y1 (room below for the axis labels)"""
        pad = self.pad
        return pad * 2, self.top_h + pad, self.width - pad * 2, self.height - pad - self.font_small[1] * 1.6

    def axis(self, x0, y, x1):
        self.widget_canvas.create_line(x0, y, x1, y, fill=zynthian_gui_config.color_off, tags="graph")

    def text(self, x, y, s, fill=None, anchor=tkinter.N):
        self.widget_canvas.create_text(x, y, text=s, anchor=anchor, font=self.font_small, tags="graph",
                                       fill=fill or zynthian_gui_config.color_panel_tx)

    def draw_env(self, mon, marks):
        """The 8-step envelope as the VZ-1 draws it: a step's width by its rate (slower: wider), its level up; the
        sustain step held (a bar, then a flat line), up to the end step"""
        def val(sym, default=0):
            x = mon.get(sym)
            return default if x is None else int(x)
        cv = self.widget_canvas
        x0, y0, x1, y1 = self.graph_box()
        pitch = val("env_level_1_min") < 0
        end = max(1, min(8, val("env_end_val", 8)))
        sus = val("env_sustain_val")
        vrate = val("env_vel_rate_val")
        rates = [val(f"env_rate_{s}_val") for s in range(1, 9)]
        levels = [val(f"env_level_{s}_val") for s in range(1, 9)]
        hold = 24
        units = sum(4 + (99 - rates[s]) * 22 / 99 for s in range(end)) + (hold if 1 <= sus <= end else 0)
        if self.drag and self.drag["kind"] == "env":
            units = self.drag["units"]          # dragged: the scale holds
        sx = (x1 - x0) / max(units, 1)
        mid = (y0 + y1) / 2
        def ly(l):
            return mid - l * (y1 - y0) / 128 if pitch else y1 - l * (y1 - y0) / 99
        self.axis(x0, y1, x1)
        if pitch:
            self.axis(x0, mid, x1)
        hl, tx, dim = zynthian_gui_config.color_hl, zynthian_gui_config.color_panel_tx, zynthian_gui_config.color_off
        lw = max(2, int(self.height * 0.012))
        px, py = x0, ly(0)
        segs, hold_x = [], None
        for s in range(end):
            nx, ny = px + (4 + (99 - rates[s]) * 22 / 99) * sx, ly(levels[s])
            on = (s + 1) in marks
            grabbed = self.drag is not None and self.drag["i"] == s
            cv.create_line(px, py, nx, ny, fill=hl if on else tx, width=lw * (2 if on else 1), tags="graph")
            segs.append((px, py, nx, ny))
            r = lw + (4 if grabbed else 1)
            self.nodes.append((nx, ny, {"sx": sx, "px": px, "pitch": pitch, "units": units,
                                        "y": (y0, y1), "syms": (f"env_rate_{s + 1}", f"env_level_{s + 1}")}))
            cv.create_oval(nx - r, ny - r, nx + r, ny + r, fill=hl if on else tx, width=0, tags="graph")
            label = str(s + 1) + ("v" if vrate >> s & 1 else "")
            self.text((px + nx) / 2, y1 + 1, label, fill=hl if on else (MODULATING if vrate >> s & 1 else dim))
            px, py = nx, ny
            if s + 1 == sus:   # the sustain: held while the key is down
                cv.create_line(px, py, px + hold * sx, py, fill=tx, width=lw, dash=(4, 3), tags="graph")
                cv.create_line(px, y0, px, y1, fill=HEARD, width=1, tags="graph")
                self.text(px + hold * sx / 2, py - lw - 2, "SUS", fill=HEARD, anchor=tkinter.S)
                px += hold * sx
                hold_x = px
        self.env_geo = {"segs": segs, "sus": sus if 1 <= sus <= end else 0, "hold_x": hold_x, "zero_y": ly(0),
                        "r": lw + 2}
        self.text(x1, y0, f"END {end}" + ("   v: VEL RATE" if vrate else ""), fill=dim, anchor=tkinter.NE)

    def update_env_pos(self, mon):
        """The envelope's playheads: where each note is on the envelope drawn (env_target: the module; env_pos_1..8:
        two voices each, 12 bits a voice as vz_slot.inc slot_env_pos packs them: 0 none, else bits 10-11 the phase,
        7-9 the step, 0-6 how far through it)"""
        cv = self.widget_canvas
        try:
            target = int(self.processor.controllers_dict["module"].value)
        except Exception:
            target = -1
        geo = self.env_geo if self.graph == "env" else None
        fields = [0] * 16
        if geo and int(mon.get("env_target", -1) or 0) == target:
            for k in range(8):
                x = int(mon.get(f"env_pos_{k + 1}", 0) or 0)
                fields[2 * k], fields[2 * k + 1] = x & 0xFFF, x >> 12 & 0xFFF
        last = self.last.get("env_pos")
        if last is None:
            cv.tag_raise("envpos")              # (the graph was drawn again: the dots on top)
            last = [None] * 16
        elif last == fields:
            return
        self.last["env_pos"] = fields
        for n, pos in enumerate(fields):
            if pos == last[n]:
                continue
            dot = self.pos_dots[n]
            phase, step, f = pos >> 10 & 3, pos >> 7 & 7, (pos & 127) / 127
            if not pos or step >= len(geo["segs"]):
                cv.itemconfigure(dot, state=tkinter.HIDDEN)
                continue
            gx0, gy0, gx1, gy1 = geo["segs"][step]
            x, y = gx0 + (gx1 - gx0) * f, gy0 + (gy1 - gy0) * f
            if phase == 1 and step + 1 == geo["sus"] and geo["hold_x"] is not None:   # sustained: in the hold
                x = (gx1 + geo["hold_x"]) / 2
            elif phase == 3:                    # the release's fade after the end: down from the end step
                x = geo["hold_x"] if geo["sus"] == len(geo["segs"]) and geo["hold_x"] is not None else gx1
                y = gy1 + (geo["zero_y"] - gy1) * f
            r = geo["r"]
            cv.coords(dot, x - r, y - r, x + r, y + r)
            cv.itemconfigure(dot, state=tkinter.NORMAL)

    def draw_kf(self, mon, kind, marks):
        """A key follow curve: 6 points (key, level or rate) across the keyboard, flat outside them"""
        cv = self.widget_canvas
        x0, y0, x1, y1 = self.graph_box()
        hl, tx, dim = zynthian_gui_config.color_hl, zynthian_gui_config.color_panel_tx, zynthian_gui_config.color_off
        name = "rate" if kind == "kfr" else "level"
        top = mon.get(f"{kind}_{name}_1_max") or 99
        pts = []
        for i in range(1, 7):
            k, l = mon.get(f"{kind}_key_{i}_val"), mon.get(f"{kind}_{name}_{i}_val")
            if k is None or l is None:
                return
            pts.append((x0 + k * (x1 - x0) / 127, y1 - l * (y1 - y0) / max(1, top)))
        self.axis(x0, y1, x1)
        for o in range(0, 11):   # the Cs, C-1 .. C9
            x = x0 + 12 * o * (x1 - x0) / 127
            cv.create_line(x, y1, x, y1 + 3, fill=dim, tags="graph")
            if o % 2 == 1 or self.width > 600:
                self.text(x, y1 + 3, f"C{o - 1}", fill=dim)
        lw = max(2, int(self.height * 0.012))
        line = [(x0, pts[0][1])] + pts + [(x1, pts[-1][1])]
        cv.create_line(*[c for p in line for c in p], fill=tx, width=lw, tags="graph")
        for i, (x, y) in enumerate(pts):
            on = (i + 1) in marks
            r = lw + (3 if on else 1) + (2 if self.drag is not None and self.drag["i"] == i else 0)
            self.nodes.append((x, y, {"x": (x0, x1), "y": (y0, y1), "top": top,
                                      "syms": (f"{kind}_key_{i + 1}", f"{kind}_{name}_{i + 1}")}))
            cv.create_oval(x - r, y - r, x + r, y + r, fill=hl if on else tx, width=0, tags="graph")
            if on:
                self.text(x, y - r - 1, str(i + 1), fill=hl, anchor=tkinter.S)

    def draw_vel(self, mon, pitch):
        """The velocity curves, as they act: the level (or the pitch envelope) by velocity (curve and sens: sens 0 is
        flat), and how much velocity speeds up the envelopes (VEL RATE)"""
        x0, y0, x1, y1 = self.graph_box()
        self.axis(x0, y1, x1)
        self.axis(x0, y0, x0 + 1)
        dim = zynthian_gui_config.color_off
        lw = max(2, int(self.height * 0.012))
        def curve(c_sym, s_sym, color, label, effect, ly):
            c, sens = mon.get(c_sym), mon.get(s_sym)
            if c is None or sens is None or not 1 <= c <= 8:
                return
            pts = []
            for v in range(0, 128, 4):
                f = vel_curve(int(c), v)
                y = effect(f, sens / 31)
                pts += [x0 + v * (x1 - x0) / 127, y1 - y * (y1 - y0)]
            self.widget_canvas.create_line(*pts, fill=color, width=lw, tags="graph")
            self.text(x0 + 4, ly, f"{label}: curve {int(c)}, sens {int(sens)}", fill=color, anchor=tkinter.NW)
        # level: full at the loudest, down by (1 - curve) x sens; rate: faster by curve x sens
        curve("vel_curve_val", "vel_sens_val", HEARD, "Pitch" if pitch else "Level",
              lambda f, k: 1 - (1 - f) * k, y0)
        curve("vel_rate_curve_val", "vel_rate_sens_val", MODULATING, "Rate (all)",
              lambda f, k: f * k, y0 + self.font_small[1] * 1.8)
        for v in (0, 64, 127):
            self.text(x0 + v * (x1 - x0) / 127, y1 + 1, str(v), fill=dim)


    # ---- dragging a graph's nodes
    def zctrl(self, sym):
        try:
            return self.processor.controllers_dict[sym]
        except Exception:
            return None

    def on_press(self, event):
        """A press near a node of the graph takes it"""
        self.drag = None
        if self.graph not in ("env", "kf", "kfr") or not self.nodes:
            return
        reach = max(14, self.height * 0.1)
        best, bd = None, reach * reach
        for i, (x, y, info) in enumerate(self.nodes):
            d = (event.x - x) ** 2 + (event.y - y) ** 2
            if d <= bd:
                best, bd = i, d
        if best is None:
            return
        x, y, info = self.nodes[best]
        self.drag = {"i": best, "kind": self.graph, "info": info, "units": info.get("units", 0)}
        self.last_graph = None                  # drawn again, the node taken

    def on_motion(self, event):
        d = self.drag
        if d is None or d["kind"] != self.graph:
            return
        info, i = d["info"], d["i"]
        y0, y1 = info["y"]
        across_sym, up_sym = info["syms"]
        mon = {**(self.monitors or {}), **self.pending}
        if d["kind"] == "env":
            across = 99 - ((event.x - info["px"]) / max(info["sx"], 1e-6) - 4) * 99 / 22   # width = 4 + (99 - rate) * 22 / 99
            if info["pitch"]:
                up = ((y0 + y1) / 2 - event.y) * 128 / (y1 - y0)
            else:
                up = (y1 - event.y) * 99 / (y1 - y0)
        else:
            x0, x1 = info["x"]
            across = (event.x - x0) * 127 / (x1 - x0)
            kind = d["kind"]
            lo_key = mon.get(f"{kind}_key_{i}_val") if i > 0 else None      # the keys stay in order
            hi_key = mon.get(f"{kind}_key_{i + 2}_val") if i < 5 else None
            if lo_key is not None:
                across = max(across, lo_key)
            if hi_key is not None:
                across = min(across, hi_key)
            up = (y1 - event.y) * max(1, info["top"]) / (y1 - y0)
        changed = False
        for sym, v in ((across_sym, across), (up_sym, up)):
            z = self.zctrl(sym)
            if z is None or z.is_trigger or z.value_max <= z.value_min:   # (a trigger: no range now)
                continue
            v = int(round(max(z.value_min, min(z.value_max, v))))
            if v != int(round(z.value)):
                z.set_value(v)
                changed = True
            self.pending[sym + "_val"] = v
        if changed:
            self.update_graph(mon)

    def on_release(self, event):
        if self.drag is not None:
            self.drag = None
            self.pending_until = monotonic() + 1.0
            self.last_graph = None              # drawn again at its own scale
