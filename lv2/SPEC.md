# VZ-riban LV2: specification

Living document: each decision made in the chat is written here before it's implemented.
Status of each section: TODO / AGREED / DONE (implemented and tested on a zynthian).

## Project — AGREED
- An optional build target of this repository (`lv2/`), not a separate repo: it plays the firmware's own
  `firmware/src/vz_engine.h`, and its presets are the banks in `assets/banks/`. The FM-1 build and its CI never
  need it.
- DPF is not a submodule: `make -C lv2` clones it on first use, at a pinned commit, into `lv2/dpf/` (ignored by git).
- Built with the zynthian-lv2-plugin skill's layout and conventions (zynthian-ui `.claude/skills`).

## Identity — AGREED
- Name: VZ-riban · symbol: `vz_riban` · URI: `urn:riban:vz-riban`
- Maker: riban · license: GPL-3.0-only (as the repository) · LV2 category: lv2:InstrumentPlugin
- Purpose: a Casio VZ-1 / VZ-10M compatible iPD voice synthesizer, the VZ-riban firmware's engine as an LV2 synth

## I/O — AGREED
- Audio: no input, 1 output (mono, as the VZ engine)
- MIDI in: notes (16-note polyphony, the firmware's voice stealing), sustain (CC64), pitch bend, all notes off;
  SysEx: a voice dump, an operation dump (and a memory dump, see Open questions), as VZ Editor sends them
- Scope: the four modes of the VZ-1 (see Modes). One voice is the plugin's own (presets, the controls, a voice
  dump); the other parts play voices of the two memories (VZ-riban-1, -2: the presets' 128 voices).

## Controls (LV2 input ports) — DONE (pages and values checked on zynthian-v5)
Pages = port groups, 4 controls per page in zynthian. Symbols are stable API. Every control edits a field of the
current voice (docs/VZ1-DATA.md), in the panel's own units; the module editor (below) edits each module's and the
pitch's envelope, key follow, velocity and detune; the rest (the name) is kept whole in the state and edited in VZ
Editor.

| Page | Symbol | Name | Range | Default | Unit | Type | Voice field / notes |
|---|---|---|---|---|---|---|---|
| Mode | `mode` | Mode | NORMAL / COMBINATION / OPERATION MEMORY / MULTI CHANNEL | NORMAL | | enum | plugin setting: see Modes |
| Mode | `key_assign` | Key assign | 1+2, 1/2, 1+2+3+4, 1+2/3+4, 1/3, 1/3+4, 1+2/3, 1+2+3/4, 1/2/3/4 | 1+2 | | enum | the operation's KEY ASSIGN (byte 0) |
| Mode | `split` | Split | 12 .. 120 | 60 | | integer | SPLIT POINT, a MIDI note (byte 16) |
| 4-way split | `split_12`, `split_23`, `split_34` | Split 1/2 .. 3/4 | 12 .. 120 | 52, 68, 84 | | integer | the three of KEY ASSIGN 1/2/3/4 (bytes 17..19) |
| Voice | `level` | Level | 0 .. 99 | 99 | | integer | TOTAL LEVEL (174) |
| Voice | `octave` | Octave | -2 .. 2 | 0 | | integer | OCTAVE (314) |
| Voice | `bend` | Bend range | 0 .. 12 | 2 | st | integer | plugin setting (not in the voice: the VZ-1 keeps it in operations) |
| Voice | `pitch_depth` | Pitch env depth | 0 .. 63 | 0 | | integer | DCO ENV DEPTH (183) |
| Lines | `line_a` .. `line_d` | Line A .. D | MIX / PHASE / RING | | | enum | line modes (1..4) |
| Ext phase | `ext_ab`, `ext_bc`, `ext_cd` | A→B, B→C, C→D | off / on | off | | toggle | EXT PHASE (0); a group of 3 |
| Module | `module` | Module | M1 .. M8, PITCH | M1 | | enum | the module the knobs below edit, or PITCH (the DCO: the pitch envelope); not in the voice |
| Module | `mod_level` | Level | 0 .. 99; PITCH 0 .. 63 | | | dynamic | DCA ENV DEPTH (175+m), 0 = module OFF; PITCH: DCO ENV DEPTH (183) |
| Module | `mod_wave` | Wave | SINE, SAW1..5, NOISE1, NOISE2 | | | dynamic | WAVE FORM (1..4) |
| Module | `mod_amp_sens` | Amp sens | 0 .. 7 | | | dynamic | AMP SENS (165+m): how much the envelope bias moves the module |
| Detune | `mod_coarse` | Coarse | -127 .. 127 st; fixed: the key 0 .. 127 | | | dynamic | DETUNE polarity, octave and note (6+2m) |
| Detune | `mod_fine` | Fine | 0 .. 63 | | | dynamic | DETUNE FINE, 1/64 semitone (5+2m) |
| Detune | `mod_fixed`, `mod_fix_range` | Fixed, Fix range | OFF / ON; x1 / x16 (fixed only) | | | dynamic | PITCH FIX, RANGE (5+2m) |
| Envelope | `env_sustain` | Sustain step | OFF, 1 .. 8 | | | dynamic | the step marked sustain (30+18s+m bit 7) |
| Envelope | `env_end` | End step | 1 .. 8 | | | dynamic | END STEP (165+m, PITCH 173) |
| Envelope | `env_vel_rate` | Vel rate steps | `--------` .. `12345678` | | | dynamic | the steps VEL RATE speeds up (21+18s+m bit 7) |
| Envelope | `env_range` | Pitch range | NARROW / WIDE (PITCH only) | | | dynamic | the pitch envelope's range (183 bit 7) |
| Env 1-2 .. 7-8 | `env_rate_1`, `env_level_1` .. `_8` | Rate 1, Level 1 .. | 0 .. 99; PITCH level -63 .. 63 | | | dynamic | the envelope's steps (21+18s+m, 30+18s+m) |
| Key follow 1-2 .. 5-6 | `kf_key_1`, `kf_level_1` .. `_6` | KF key 1, KF level 1 .. | C0 .. C9; 0 .. 99, PITCH 0 .. 63 | | | dynamic | DCA KF (184+12m), PITCH: DCO KF (280) |
| Velocity | `vel_curve`, `vel_sens` | Vel curve, Vel sens | 1 .. 8; 0 .. 31 | | | dynamic | DCA VEL (304+m), PITCH: DCO VEL (312) |
| Velocity | `vel_rate_curve`, `vel_rate_sens` | Vel rate curve, Vel rate sens | 1 .. 8; 0 .. 31 | | | dynamic | VEL RATE, the whole voice (313) |
| Rate key follow 1-2 .. 5-6 | `kfr_key_1`, `kfr_rate_1` .. `_6` | Rate KF key 1, Rate KF 1 .. | C0 .. C9; 0 .. 99 | | | dynamic | KF RATE, the whole voice (292) |
| Vibrato | `vib_wave`, `vib_depth`, `vib_rate`, `vib_delay` | Wave, Depth, Rate, Delay | TRI / SAW UP / SAW DOWN / SQUARE; 0 .. 99 | | | enum / integer | VIBRATO (314..317) |
| Tremolo | `trem_wave`, `trem_depth`, `trem_rate`, `trem_delay` | Wave, Depth, Rate, Delay | as vibrato | | | enum / integer | TREMOLO (318..321) |
| After touch | `at_sens` | AT sens | -99 .. 99 | 0 | | integer | plugin setting: MENU 2-03 AFTER TOUCH SENSITIVITY (0: after touch does nothing) |
| After touch | `at_pitch` | AT pitch | OFF / DOWN / UP | OFF | | enum | plugin setting: PITCH - / PITCH + (up to ~12 semitones at 99) |
| After touch | `at_vib_depth`, `at_vib_rate` | AT vib depth, AT vib rate | off / on | off | | toggle | plugin setting: VIB DEPTH, VIB RATE |
| After touch 2 | `at_trem_depth`, `at_trem_rate`, `at_bias` | AT trem depth, AT trem rate, AT env bias | off / on | off | | toggle | plugin setting: TREM DEPTH, TREM RATE, ENV BIAS (the modules' level, by their AMP SENS) |
| Part 1 .. 8 | `p2_voice` .. `p8_voice` | P2 .. P8 voice | 1A-1 IPD GRAND .. 2H-8 HEARTBEAT | 1A-2 .. 1A-8 | | enum | the part's voice (part 1: the plugin's); 2..4: the operation's patches (sound data byte 0) |
| Part 1 .. 8 | `p1_ch` .. `p8_ch` | P1 .. P8 MIDI ch | 1 .. 16 | 1 .. 8 | | integer | MULTI CHANNEL: the part's channel |
| Part 1 .. 8 | `p1_poly` .. `p8_poly` | P1 .. P8 poly | 0 .. 16 | 2 | | integer | MULTI CHANNEL: its notes at most (0: off) |
| Part 1 .. 8 | `p1_level` .. `p8_level` | P1 .. P8 level | 0 .. 99 | 99 | | integer | the part's level; 1..4: the operation's patches' LEVEL (sound data byte 12) |


31 pages, 119 controls, and 55 hidden inputs `<sym>_set` (see The module editor). The page order: Mode, 4-way split,
Voice, Lines, Ext phase, Module, Detune, Envelope, Env 1-2 .. 7-8, Key follow 1-2 .. 5-6, Velocity, Rate key follow
1-2 .. 5-6, Vibrato, Tremolo, After touch, After touch 2, Part 1..8. The after touch controls are the player's settings, as `bend` (on the VZ-1 they are in NORMAL mode's
MENU 2-03, not in the voice): the presets leave them, a snapshot keeps them. Channel pressure times the sensitivity
acts on the destinations switched on, as the firmware's `part_update` (firmware/src/vz1.c); a negative sensitivity
turns the modulation down (or the pitch the other way).

### The module editor
The voice has hundreds of fields; the fixed pages give the main ones, the module editor the rest of each module's
(vz_edit.hpp; the same bytes and values as the firmware's MENU 1, vz_ui.h). Module selects M1 .. M8 or PITCH, and
the knobs of the pages after it (the `dynamic` rows above) edit that one: each knob has a fixed meaning (Rate 3 is
always step 3's rate), and what it does not have for the module selected (PITCH: no wave or detune; a module: no
pitch range; a module not fixed: no fix range) it does not set. Vel rate and Rate key follow are the whole voice's
(any module shows them). The selection is not in the voice: a preset or a dump leaves it.

Each knob follows zynthian's dynamic range convention (zynthian_engine_jalv.py, `dyn_range_*`, as FM1Player's):
outputs `<sym>_val`, `<sym>_min`, `<sym>_max` say its value and range for the module selected (min == max: nothing
to set), the host sets it through `<sym>_set` (a hidden trigger input, resting at -1000), and while there is a range
zynthian gives the knob that range and value: the encoders, MIDI learn and feedback follow the voice, a SysEx dump
or a preset included. The `<sym>_set` port's scale points label the values (SINE .., OFF / ON, x1 / x16, the keys'
names, the steps); zynthian shows them with the zynthian-ui change that reads them (branch `dyn-range-labels`),
else the numbers. A host without the convention can nudge with `<sym>` (+1 / -1), and the native GUI shows and sets them as the
VZ-1's MENU 1 does (see Native GUI).

### Modes
As the VZ-1's (firmware/src/vz1.c `perf_setup`, `note_on`, `in_zone`, `voice_alloc`), in `vz_slot.inc` and
`Plugin.cpp applyMode`. The parts share the 16 voices: a layered key assign plays fewer notes (1+2: 8).

| Mode | Parts | Plays |
|---|---|---|
| NORMAL | 1 | the plugin's voice on every channel, 16 notes (as before: the firmware's samples at 44.1 kHz) |
| COMBINATION | 4 | the operation: patches placed by Key assign and the split points, each with its level, COMBINATION PITCH and (layered) velocity split; patch 1 is the plugin's voice, so the controls and presets edit it; patches 2..4 the Part voices |
| OPERATION MEMORY | 4 | the operation exactly as it is, patch 1 included (its own voice of the memories): an Operation Data dump from a VZ-1 or VZ Editor plays as written |
| MULTI CHANNEL | 8 | part k on its MIDI channel, at most its poly notes, at its level; part 1 the plugin's voice |

The operation is the plugin's second state, `operation` (key `urn:riban:vz-riban#operation`, 100 bytes as hex,
docs/VZ1-DATA.md; default: the VZ-1's INIT operation). Key assign, the splits and Part 1..4's voice and level edit
its fields; an Operation Data dump (`F0 44 03 00 7n 01 II <200 nibbles> CS F7`) replaces it. The presets set the
voice only, so a preset changes patch 1 (part 1) and leaves the mode. Not played yet (the panel's MENU 2 of the
operation): portamento / solo, positional crossfade, delay trigger, velocity inverse; MULTI CHANNEL's per-area
MENU 2. The widget, the GUI and the outputs show the plugin's voice (part 1).

## Outputs (LV2 output ports → widget monitors, 15 Hz) — DONE (seen live in jalv's monitors on zynthian-v5)
Updated 15 times a second (not every period), the levels in 3 dB steps, so a host forwards a change, and a GUI
redraws, only a few times a second. What the widget and the native GUI draw: the voice as it sounds (so they follow a SysEx dump too, which the input
ports can't), and the modules' live levels. Integers packed so a float carries them exactly (< 2^24).

| Symbol | Range | What |
|---|---|---|
| `notes` | 0 .. 16 | notes sounding |
| `m1_env` .. `m8_env` | 0 .. 1 | each module's envelope level now, the loudest of the notes sounding (linear, in 3 dB steps: 10^(-3k/20), k 0..16; below -48 dB 0) |
| `layout` | 0 .. 524287 | bits 0-7: line A..D modes (2 bits each: 0 MIX, 1 PHASE, 2 RING); 8-10: EXT A→B, B→C, C→D; 11-18: module 1..8 on |
| `name_1` .. `name_4` | 0 .. 2097151 | the voice name, 3 characters each (7 bits a character, the first in the top bits) |
| `env_target` | 0 .. 8 | the module the positions below are for: the `module` control's when they were taken (a GUI draws them only on that module's envelope) |
| `env_pos_1` .. `env_pos_8` | 0 .. 16777215 | the graphs' playheads: where each note of part 1 is in the envelope of `env_target` (PITCH: the pitch envelope). Two voices a port, voice 2k-1 in bits 0-11 and 2k in bits 12-23 (a voice keeps its field while its note lasts). A field: 0 no note (or the module off); else bits 10-11 the phase (0 a step, 1 sustained, 2 held at the end, 3 the release's fade after the end), 7-9 the step (0..7), 0-6 how far through it (0..127, by level: the point on the step's drawn line at the level now; a note at the very start of step 1 says 1) |

## DSP — DONE (tests pass locally and on zynthian-v5; plays there at -18 dBFS)
- The firmware's engine (`vz_engine.h`) as it is, at 44.1 kHz, with the firmware's NORMAL-mode play: voice
  stealing (free, else the oldest released, else the oldest), the same key again ends that note, sustain, the
  soft knee above -6 dBFS (as `vz-editor/engine/vz_wasm.c`).
- Other host rates: a windowed-sinc resampler from 44.1 kHz (32 taps; ~0.36 ms latency). At 44.1 kHz there is
  none and the output is the firmware's, sample for sample.
- The engine keeps its state in globals: it is compiled 8 times, each copy in its own namespace, and each plugin
  instance claims one (8 instances per host process; a 9th is silent). zynthian runs each in its own jalv.
- The engine renders 16 frames per call; MIDI takes effect at the 16-frame step it falls in (0.36 ms). The FM-1
  renders 256 per call, so a voice with a shared (not MULTI) LFO steps that LFO more finely here: a small
  difference, measured in the tests; every other voice is bit for bit.
- MIDI: notes, CC64 sustain, pitch bend (× `bend`), channel after touch (the `at_` controls), CC120/123 all off,
  CC121 reset (bend, after touch, sustain), per MIDI channel (a part on every channel but in MULTI CHANNEL; after
  touch acts on every part); SysEx: a voice dump (Tone Data 1, any channel) replaces the voice and the controls'
  values, an operation dump (Operation Data 1) the operation.
- RT-safe: no allocation or locks in `run()`; `setState()` hands the voice to `run()` through an atomic slot.

## State & presets — DONE (16 banks listed in order; a preset restores the voice, knobs and widget on zynthian-v5)
- State `voice` (key `urn:riban:vz-riban#voice`, host-readable so it has the plugin's URI): the whole voice (336 bytes as 672 hex digits), so a preset or snapshot restores everything the
  controls don't cover. Restoring it sets the controls' values too.
- Presets: the 128 VZ-riban voices in 16 LV2 banks of 8, a bank a style, generated (`tools/gen_presets.py`)
  from `assets/banks/VZ-riban-{1,2}.syx` with the style names from `tools/voices/library.py`. zynthian sorts by
  label, so: banks "1A Pianos & EPs" .. "2H Effects", presets "A-1 IPD GRAND" .. Each preset holds the `voice`
  state and the 50 voice controls' values (not `bend`: it is the player's).

## Zynthian widget — DONE (tested on zynthian-v5, 2026-12-02)
Half height. The voice name on top, a legend, the notes sounding in a corner; the 4 lines: line letter and mode,
its two modules as boxes, the mode between them (+ MIX, > PHASE, × RING) and an arrow to the next line when EXT
PHASE joins them. In each module's box a level bar (`mN_env` in dB, -48 dB empty): orange when the module is
heard, blue when it only modulates (the first of a PHASE or RING line, or both of a line EXT PHASE sends on);
a dashed box when the module is off. Everything from the outputs. A bar's rectangle moves only when its height
in pixels changes; nothing is touched while no note sounds and the bars are empty.

Graphs (as the VZ-1's DISPLAY, firmware/src/vz_ui.h `draw_env_graph`, `draw_kf_graph`, `draw_vel_graph`): while the
page showing is one of the module editor's curves, the widget draws that curve for the module selected in place of
the diagram, from the knobs' outputs (`<sym>_val`):
- Envelope, Env 1-2 .. 7-8: the 8 steps up to the end step, a step as wide as it is slow (its rate), its level up
  (PITCH: about a centre line); the sustain step held (a marker, then a dashed line); `v` under a step VEL RATE
  speeds up; the page's steps highlighted.
- Key follow 1-2 .. 5-6, Rate key follow 1-2 .. 5-6: the 6 points across the keyboard (C-1 .. C9), flat outside
  them; the page's points highlighted.
- Velocity: the level (PITCH: the pitch envelope) by velocity, `1 - (1 - curve) × sens/31`, and how much velocity
  speeds up the envelopes, `curve × sens/31` (the curves as tools/gen_vz_tables.py makes VZ_VELCURVE).
The page is the controller screen's (its controllers' symbols); the graph is drawn again only when what it shows
changes.
A graph's nodes can be dragged (mouse or touch; a press within reach of a node takes the nearest): an envelope's
step (across: its rate, the step's width; up / down: its level) or a key follow's point (across: its key, kept between
its neighbours'; up / down: its level or rate). The knobs are set as turning them would (`zctrl.set_value`: the engine
sends `<sym>_set`); the graph shows the value set until the output catches up (1 s at most after the release), and an
envelope keeps its scale while a step is dragged. A knob with no range for the module (a nudge trigger) is not set.
The envelope's playheads (`env_target`, `env_pos_1` .. `_8`): a magenta dot on the line for each note sounding, where it is
(in the sustain's hold while held; on the release's fade, down from the end step); none for another module. 16
canvas items made once; a dot is moved only when its note's position changes (at most 15 times a second; never while
its note is held at the sustain).

## Native GUI (X11, Cairo) — DONE (drawn offline by tests/gui_shot.cpp, its keys checked there; issue #7)
A panel that works as the VZ-1's (and as the firmware's UI, docs/PANEL.md), 960 x 520, scaled to the window: a
backlit LCD (the VZ-1's yellow-green, large monospaced text) and its keys:
- **MODE**: NORMAL, COMBINATION, OPERATION MEMORY, MULTI CHANNEL (the `mode` control; its LED lit)
- **PLAY**: the play page: the voice's name and lines (NORMAL), the key assign and the 4 patches (COMBINATION,
  OPERATION MEMORY), the 8 areas' voice, channel, poly and level (MULTI CHANNEL)
- **MENU 1**: the voice, function by function as the VZ-1 numbers them: 00 LINE, 01 WAVE FORM, 02 DETUNE,
  03 DCO ENVELOPE, 04 DCO ENV DEPTH, 05 DCO KF LEVEL, 06 DCO VEL LEVEL, 07 VIBRATO, 08 OCTAVE, 09 DCA ENVELOPE,
  10 DCA ENV DEPTH, 11 DCA KF LEVEL, 12 DCA VEL LEVEL, 13 TREMOLO, 14 AMP SENS, 15 TOTAL LEVEL, 16 KF RATE,
  17 VEL RATE (each step's switch a row). 18 VOICE NAME is not there (the name is the voice's: a preset or a dump).
- **MENU 2**: KEY ASSIGN (and the split points), PITCH BEND, AFTER TOUCH, PART (a part's voice, channel, poly, level)
- **DISPLAY**: MENU 1's function as a graph, as the VZ-1's: the lines, an envelope (the cursor's step thick, the
  sustain held, the end), a key follow curve (KF LEVEL, KF RATE), a velocity curve and what the sensitivity does
  (an envelope's steps and a key follow's points can be dragged with the mouse: across the rate or the key, kept
  between its neighbours'; up / down the level; the cursor goes to what changed; the envelope keeps its scale until
  the release; every note's place in the envelope as a magenta dot, from `env_pos_1` .. `_8`)
- **FUNCTION** ◀ ▶ the function, **CURSOR** ▲ ▼ the parameter (or a click on its row), **VALUE** the dial (drag up /
  down, Shift slower; or scroll, Ctrl 10 at a time; scrolling over the LCD too) and - / +
- the module keys **M1..M8**, **PITCH** (MENU 2: **P1..P8**, the part): the module the per-module functions edit (a
  DCO function goes to its DCA one) and PITCH the DCO's (a DCA function goes to its DCO one); lit when the module is
  on, outlined when it is edited, with its live level as a bar
The per-module values are the module editor's (`module`, `<sym>_set`, `<sym>_val/_min/_max`): what is set here goes
through the ports zynthian uses, so both stay in step ("--": nothing to set there, as a fixed pitch's FINE).
Light on the host: all but the level bars and the notes is drawn once into a surface (on the X server) and redrawn
only when a value, the page or the size changes; the bars are drawn on top at most 15 times a second, only when one
changed, and so are the envelope's playheads (from the steps' lines as last drawn); nothing is drawn while the window is not on screen (zynthian keeps jalv.gtk3's window hidden until asked;
it is checked twice a second).

## Help page — DONE (tested on zynthian-v5)
`zyngui/zynthian_widget_vz_riban.html`: what the widget shows, the pages of controls, editing the rest of a voice
in VZ Editor, and that the knobs keep their old values after a SysEx dump.

## Releases — AGREED
The plugin ships in the repository's releases (tags vX.Y, with the firmware): plugin version X.Y.0. CI job `lv2`
(Debian trixie, x86_64 and arm64, runs the tests); `vz_riban-lv2-<arch>.tar.gz` in the release and in a rolling
`latest` prerelease from the default branch (what `package/` installs until it names a release).

## Open questions
- Sample rate: decided: the engine runs at 44.1 kHz, resampled (see DSP).
- A memory dump (56 KB of SysEx) may not fit jalv's MIDI buffer; a voice dump (680 bytes) does.
- Controls edited by SysEx (VZ Editor): an LV2 host owns its input ports, so the fixed pages' knobs keep their old
  values until the next preset; the sound, the state and the module editor's knobs follow the dump.
