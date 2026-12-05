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
# The Edit pages: the module (or PITCH) being edited has a highlighted box, and the four Edit knobs take the name of
# what they set ("M2 Rate") and the texts of their values (OFF / ON, the keys' names), while their range is the one
# the plugin gives them (zynthian_engine_jalv: dynamic range). The fields are the plugin's (vz_edit.hpp): EDIT_NAMES
# mirrors its table.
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

from zyngui import zynthian_gui_config
from zyngui import zynthian_widget_base

MODES = (("MIX", "+"), ("PHASE", ">"), ("RING", "×"))
PLAY_MODES = ("", "COMBI", "OP MEM", "MULTI")   # the Mode control, short (NORMAL: not shown)
FLOOR_DB = -48.0    # an envelope this low (or lower) draws as an empty bar
HEARD = "#f99e33"   # a heard module's bar (as the native GUI)
MODULATING = "#40adf2"  # a modulator's bar

# The Edit knobs (vz_edit.hpp kKinds): per target (a module, the pitch), per Edit page, the four knobs' fields
EDIT_TARGETS = ("M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "PITCH")
EDIT_NAMES = (
    (("Rate", "Level", "Sustain", "End step"), ("Key", "Level", "Rate key", "Rate KF"),
     ("Curve", "Sens", "Rate curve", "Rate sens"), ("Amp sens", "Vel rate", "Fixed", "Fix range")),
    (("Rate", "Level", "Sustain", "End step"), ("Key", "Level", "Rate key", "Rate KF"),
     ("Curve", "Sens", "Rate curve", "Rate sens"), ("Range", "Vel rate", None, None)),
)
NOTE_NAMES = ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")


def edit_labels(field, vmin, vmax):
    """The texts of a field's values (vz_edit.hpp text()), or None for plain numbers"""
    if field in ("Sustain", "Vel rate", "Fixed"):
        return ["OFF", "ON"]
    if field == "Fix range":
        return ["x1", "x16"]
    if field == "Range":
        return ["NARROW", "WIDE"]
    if field in ("Key", "Rate key"):
        return [f"{NOTE_NAMES[n % 12]}{n // 12 - 1}" for n in range(vmin, vmax + 1)]
    return None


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
        self.last = {}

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

    def refresh_gui(self):
        mon = self.monitors or {}
        cv = self.widget_canvas
        self.update_edit(mon)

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
        if not notes and self.last.get("bars_empty"):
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

    # ---- the Edit pages
    def update_edit(self, mon):
        """Highlight the module being edited; name the Edit knobs after what they set, with the texts of its values"""
        try:
            zctrls = self.processor.controllers_dict
            target = int(zctrls["edit_target"].value)
            page = int(zctrls["edit_page"].value)
        except Exception:
            return
        if self.last.get("edit_target") != target:
            self.last["edit_target"] = target
            if 0 <= target < 8:
                self.widget_canvas.coords(self.edit_box, *self.box_rect[target])
                self.widget_canvas.itemconfigure(self.edit_box, state=tkinter.NORMAL)
            else:
                self.widget_canvas.itemconfigure(self.edit_box, state=tkinter.HIDDEN)
        if not 0 <= target < len(EDIT_TARGETS) or not 0 <= page < 4:
            return
        names = EDIT_NAMES[target == 8][page]
        for k in range(4):
            zctrl = zctrls.get(f"edit_{k + 1}")
            if zctrl is None:
                continue
            if not hasattr(zctrl, "vz_own_name"):
                # (kept on the controller: a widget made again later must not take a name it gave for its own)
                zctrl.vz_own_name = (zctrl.name, zctrl.short_name)
            field = names[k]
            vmin, vmax = mon.get(f"edit_{k + 1}_min"), mon.get(f"edit_{k + 1}_max")
            ranged = (getattr(zctrl, "engine_range", False) and field is not None and vmin is not None
                      and vmax is not None and zctrl.value_min == int(vmin) and zctrl.value_max == int(vmax))
            key = (target, page, ranged, vmin, vmax)
            if self.last.get(f"edit_{k}") == key:
                continue
            self.last[f"edit_{k}"] = key
            self.set_knob_name(zctrl, f"{EDIT_TARGETS[target]} {field}" if ranged else None)
            if not ranged:
                continue
            labels = edit_labels(field, int(vmin), int(vmax))
            ticks = list(range(int(vmin), int(vmax) + 1)) if labels else None
            if zctrl.labels == labels and zctrl.ticks == ticks:
                continue
            value = zctrl.value
            zctrl.labels = labels
            zctrl.ticks = ticks
            zctrl.label2value = zctrl.value2label = None
            zctrl._configure()
            zctrl.is_toggle = False     # (two labels would make it a toggle: it stays a value)
            zctrl.value = value
            zctrl.is_dirty = True

    def set_knob_name(self, zctrl, name):
        """Show an Edit knob as name (what it sets now), or with its own name again (None)"""
        own_name, own_short = zctrl.vz_own_name
        name, short = (name, name) if name else (own_name, own_short)
        if zctrl.short_name == short and zctrl.name == name:
            return
        zctrl.name = name
        zctrl.short_name = short
        try:
            zgui_ctrl = self.zyngui_control.get_zgui_controller(zctrl)
            if zgui_ctrl:
                zgui_ctrl.set_title(short)
        except Exception:
            pass
