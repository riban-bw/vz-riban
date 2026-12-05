/*
 * VZ-riban - plugin description macros (DPF)
 * See the DistrhoPluginInfo.h of the examples in dpf/examples for all the available macros.
 */

#ifndef DISTRHO_PLUGIN_INFO_H_INCLUDED
#define DISTRHO_PLUGIN_INFO_H_INCLUDED

#define DISTRHO_PLUGIN_NAME  "VZ-riban"
#define DISTRHO_PLUGIN_URI   "urn:riban:vz-riban"
#define DISTRHO_PLUGIN_BRAND_ID  Rban
#define DISTRHO_PLUGIN_UNIQUE_ID VZrb

#define DISTRHO_PLUGIN_NUM_INPUTS   0
#define DISTRHO_PLUGIN_NUM_OUTPUTS  1
#define DISTRHO_PLUGIN_IS_SYNTH     1
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT  1
#define DISTRHO_PLUGIN_WANT_MIDI_OUTPUT 0
#define DISTRHO_PLUGIN_IS_RT_SAFE   1

// The voice (336 bytes) is the plugin's state: presets and snapshots restore all of it, not only the controls
#define DISTRHO_PLUGIN_WANT_STATE       1
#define DISTRHO_PLUGIN_WANT_FULL_STATE  1

#define DISTRHO_PLUGIN_LV2_CATEGORY "lv2:InstrumentPlugin"

// Native GUI: DGL with the Cairo backend (X11UI on Linux)
#define DISTRHO_PLUGIN_HAS_UI       1
#define DISTRHO_UI_USE_CAIRO        1
#define DISTRHO_UI_DEFAULT_WIDTH    960
#define DISTRHO_UI_DEFAULT_HEIGHT   1040
#define DISTRHO_UI_USER_RESIZABLE   1

#endif // DISTRHO_PLUGIN_INFO_H_INCLUDED
