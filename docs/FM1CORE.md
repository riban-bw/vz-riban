# VZ-riban as an FM1VST core (FM1Player on Zynthian)

`tools/build_fm1core.sh` builds `build/VZ-riban.fm1core`: this firmware as a loadable core module for
[FM1VST](https://github.com/Quixotic7/FM1VST) hosts, core ABI 6 (hosts that load ABI 5..6 take it), such as
FM1Player, the Zynthian LV2 instrument. It is the same `firmware/src/vz1.c`: the same sound, panel, menus, MIDI and
SysEx as on the FM-1.

```sh
tools/build_fm1core.sh                                          # clones FM1VST (pinned commit) into build/
FM1VST_SRC=~/zynthian_stuff/fm1player-zynthian/fm1vst-src tools/build_fm1core.sh   # or use a checkout you have
```

It needs `git cmake build-essential` on Linux. The module is native code: build it on the machine it will run on
(an aarch64 build runs on a Raspberry Pi 4 with Zynthian; it needs only glibc 2.17).

## Into FM1Player

FM1Player looks for cores in `$FM1_CORES`, then `<bundle>/cores`, then `~/.fm1player/cores`. Each time it loads, it
rebuilds its firmware list and presets from what it finds. So copying the file in is enough, with no rebuild:

```sh
scp build/VZ-riban.fm1core root@zynthian.local:/zynthian/zynthian-plugins/lv2/fm1player.lv2/cores/
```

Then add FM1Player to a chain again (or restart the Zynthian UI) and pick **VZ-riban** as the Firmware. To have it in every
bundle you build, put it in the FM1Player source's `cores/` before `make bundle` instead.

The core's id is `VZ-riban`: its file name, and FM1Player's folder for its flash (`~/.fm1player/VZ-riban/flash.bin`).

### Its presets ("Step 00" .. "Step 15")

FM1Player makes one preset bank per firmware. A preset is "this firmware, with the Presets knob turned N detents from
where it stands at power-on". For the firmwares it knows, its own list (`gen_ttl.py`, `patches.txt`) names those
positions. For any other firmware, it lists 16 unnamed ones, "Step 00" to "Step 15", and assumes the knob starts at 0.

On the VZ-1, the Presets knob in NORMAL mode steps through the 64 voices of the selected memory. So "Step N" is the
voice N places after the one the VZ-1 powers on with. The VZ-1 remembers the last voice played, so this only matches
"INT A-1 + N" while the saved voice is INT A-1. In COMBINATION or MULTI CHANNEL mode, the knob changes the selected
patch's or area's voice instead.

## How it is built

`fm1core/core_vz1.c` compiles vz1.c with FM1VST's Dinghy family glue (`core-glue/dinghy/`) on Dinghy's fake FM-1,
`tests/host.c`, in its `DINGHY_CORE` mode. Differences from the glue's other Dinghy cores:

* **Flash:** the settings and the INTERNAL and CARD memories go into the core's flash image in the device's own
  format and at its offsets. The host keeps that image (FM1Player: `~/.fm1player/VZ-riban/flash.bin`).
* **SysEx:** VZ dumps are longer than the glue's 640-byte frames, so SysEx streams straight into the firmware's
  receive buffer, as on the device. A whole memory (56 KB, MENU 3-02 LOAD by MIDI) is accepted. Dumps going out are
  sent in parts as the host takes them.
* **Button names:** the host is told what each button stands for (MENU 1, WRITE, YES, ...: docs/PANEL.md).

The firmware remembers its mode, like everything else in its flash. If it plays only 8 notes, or ignores program
changes, it is in COMBINATION (or OPERATION MEMORY) mode with a layered KEY ASSIGN: the play page shows the notes
it can play (`8 NOTES`); press SEL until NORMAL for one voice with 16 notes (docs/PANEL.md, The modes).

The FM-1's keys have no velocity, and neither do the core's: the panel keys play at MENU 3-08 KEY VELOCITY. Notes
from MIDI keep their own velocity.

`tests/fm1core_test.c` loads the module as a host does. It checks the descriptor, MIDI and panel notes, the menus,
modes, a VZ memory sent by SysEx, the flash across a power cycle, and the CPU cost of 16 voices.
