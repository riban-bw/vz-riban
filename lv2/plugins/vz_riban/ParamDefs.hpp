/*
 * VZ-riban - parameters and port groups, shared by DSP (Plugin.cpp) and GUI (UI.cpp).
 * Symbols are stable API (presets, snapshots, MIDI learn, zynthian widget): don't rename them lightly.
 * Control pages in zynthian = port groups (4 controls per page).
 */

#pragma once

#include "DistrhoDetails.hpp"

START_NAMESPACE_DISTRHO

enum ParamId : uint32_t {
    kParamLevel = 0,
    kParamOctave = 1,
    kParamBend = 2,
    kParamPitchDepth = 3,
    kParamLineA = 4,
    kParamLineB = 5,
    kParamLineC = 6,
    kParamLineD = 7,
    kParamExtAb = 8,
    kParamExtBc = 9,
    kParamExtCd = 10,
    kParamM1Level = 11,
    kParamM1Wave = 12,
    kParamM1Coarse = 13,
    kParamM1Fine = 14,
    kParamM2Level = 15,
    kParamM2Wave = 16,
    kParamM2Coarse = 17,
    kParamM2Fine = 18,
    kParamM3Level = 19,
    kParamM3Wave = 20,
    kParamM3Coarse = 21,
    kParamM3Fine = 22,
    kParamM4Level = 23,
    kParamM4Wave = 24,
    kParamM4Coarse = 25,
    kParamM4Fine = 26,
    kParamM5Level = 27,
    kParamM5Wave = 28,
    kParamM5Coarse = 29,
    kParamM5Fine = 30,
    kParamM6Level = 31,
    kParamM6Wave = 32,
    kParamM6Coarse = 33,
    kParamM6Fine = 34,
    kParamM7Level = 35,
    kParamM7Wave = 36,
    kParamM7Coarse = 37,
    kParamM7Fine = 38,
    kParamM8Level = 39,
    kParamM8Wave = 40,
    kParamM8Coarse = 41,
    kParamM8Fine = 42,
    kParamVibWave = 43,
    kParamVibDepth = 44,
    kParamVibRate = 45,
    kParamVibDelay = 46,
    kParamTremWave = 47,
    kParamTremDepth = 48,
    kParamTremRate = 49,
    kParamTremDelay = 50,
    kParamAtSens = 51,
    kParamAtPitch = 52,
    kParamAtVibDepth = 53,
    kParamAtVibRate = 54,
    kParamAtTremDepth = 55,
    kParamAtTremRate = 56,
    kParamAtBias = 57,
    kParamNotes = 58,  // output
    kParamM1Env = 59,  // output
    kParamM2Env = 60,  // output
    kParamM3Env = 61,  // output
    kParamM4Env = 62,  // output
    kParamM5Env = 63,  // output
    kParamM6Env = 64,  // output
    kParamM7Env = 65,  // output
    kParamM8Env = 66,  // output
    kParamLayout = 67,  // output
    kParamName1 = 68,  // output
    kParamName2 = 69,  // output
    kParamName3 = 70,  // output
    kParamName4 = 71,  // output
    kParamCount
};

enum GroupId : uint32_t {
    kGroupVoice = 0,
    kGroupLines = 1,
    kGroupExt = 2,
    kGroupM1 = 3,
    kGroupM2 = 4,
    kGroupM3 = 5,
    kGroupM4 = 6,
    kGroupM5 = 7,
    kGroupM6 = 8,
    kGroupM7 = 9,
    kGroupM8 = 10,
    kGroupVib = 11,
    kGroupTrem = 12,
    kGroupAt = 13,
    kGroupAt2 = 14,
    kGroupCount
};

struct GroupDef {
    const char* symbol;
    const char* name;
};

struct ParamDef {
    const char* symbol;
    const char* name;
    const char* unit;
    float min, max, def;
    uint32_t hints;
    int32_t group;  // GroupId or -1
    const char* const* enumLabels;
    uint32_t enumCount;
    ParameterDesignation designation;  // kParameterDesignationBypass: 1 = bypassed (LV2 port lv2_enabled)
};

static const char* const kEnumLineA[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineB[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineC[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineD[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumM1Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM2Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM3Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM4Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM5Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM6Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM7Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumM8Wave[] = { "SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2" };
static const char* const kEnumVibWave[] = { "TRI", "SAW UP", "SAW DOWN", "SQUARE" };
static const char* const kEnumTremWave[] = { "TRI", "SAW UP", "SAW DOWN", "SQUARE" };
static const char* const kEnumAtPitch[] = { "OFF", "DOWN", "UP" };

static const GroupDef kGroups[kGroupCount > 0 ? static_cast<uint32_t>(kGroupCount) : 1u] = {
    { "voice", "Voice" },
    { "lines", "Lines" },
    { "ext", "Ext phase" },
    { "m1", "Module 1" },
    { "m2", "Module 2" },
    { "m3", "Module 3" },
    { "m4", "Module 4" },
    { "m5", "Module 5" },
    { "m6", "Module 6" },
    { "m7", "Module 7" },
    { "m8", "Module 8" },
    { "vib", "Vibrato" },
    { "trem", "Tremolo" },
    { "at", "After touch" },
    { "at2", "After touch 2" },
};

static const ParamDef kParams[kParamCount] = {
    { "level", "Level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 0, nullptr, 0, kParameterDesignationNull },
    { "octave", "Octave", "", -2.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 0, nullptr, 0, kParameterDesignationNull },
    { "bend", "Bend range", "st", 0.0f, 12.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 0, nullptr, 0, kParameterDesignationNull },
    { "pitch_depth", "Pitch env depth", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 0, nullptr, 0, kParameterDesignationNull },
    { "line_a", "Line A", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumLineA, 3, kParameterDesignationNull },
    { "line_b", "Line B", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumLineB, 3, kParameterDesignationNull },
    { "line_c", "Line C", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumLineC, 3, kParameterDesignationNull },
    { "line_d", "Line D", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumLineD, 3, kParameterDesignationNull },
    { "ext_ab", "A>B", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 2, nullptr, 0, kParameterDesignationNull },
    { "ext_bc", "B>C", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 2, nullptr, 0, kParameterDesignationNull },
    { "ext_cd", "C>D", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 2, nullptr, 0, kParameterDesignationNull },
    { "m1_level", "M1 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 3, nullptr, 0, kParameterDesignationNull },
    { "m1_wave", "M1 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumM1Wave, 8, kParameterDesignationNull },
    { "m1_coarse", "M1 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, nullptr, 0, kParameterDesignationNull },
    { "m1_fine", "M1 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, nullptr, 0, kParameterDesignationNull },
    { "m2_level", "M2 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 4, nullptr, 0, kParameterDesignationNull },
    { "m2_wave", "M2 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 4, kEnumM2Wave, 8, kParameterDesignationNull },
    { "m2_coarse", "M2 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 4, nullptr, 0, kParameterDesignationNull },
    { "m2_fine", "M2 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 4, nullptr, 0, kParameterDesignationNull },
    { "m3_level", "M3 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m3_wave", "M3 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, kEnumM3Wave, 8, kParameterDesignationNull },
    { "m3_coarse", "M3 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m3_fine", "M3 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m4_level", "M4 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m4_wave", "M4 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, kEnumM4Wave, 8, kParameterDesignationNull },
    { "m4_coarse", "M4 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m4_fine", "M4 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m5_level", "M5 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m5_wave", "M5 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, kEnumM5Wave, 8, kParameterDesignationNull },
    { "m5_coarse", "M5 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m5_fine", "M5 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m6_level", "M6 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m6_wave", "M6 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, kEnumM6Wave, 8, kParameterDesignationNull },
    { "m6_coarse", "M6 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m6_fine", "M6 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m7_level", "M7 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m7_wave", "M7 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, kEnumM7Wave, 8, kParameterDesignationNull },
    { "m7_coarse", "M7 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m7_fine", "M7 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m8_level", "M8 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "m8_wave", "M8 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, kEnumM8Wave, 8, kParameterDesignationNull },
    { "m8_coarse", "M8 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "m8_fine", "M8 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "vib_wave", "Vibr wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, kEnumVibWave, 4, kParameterDesignationNull },
    { "vib_depth", "Vibr depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "vib_rate", "Vibr rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "vib_delay", "Vibr delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "trem_wave", "Trem wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, kEnumTremWave, 4, kParameterDesignationNull },
    { "trem_depth", "Trem depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "trem_rate", "Trem rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "trem_delay", "Trem delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "at_sens", "AT sens", "", -99.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "at_pitch", "AT pitch", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, kEnumAtPitch, 3, kParameterDesignationNull },
    { "at_vib_depth", "AT vib depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 13, nullptr, 0, kParameterDesignationNull },
    { "at_vib_rate", "AT vib rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 13, nullptr, 0, kParameterDesignationNull },
    { "at_trem_depth", "AT trem depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 14, nullptr, 0, kParameterDesignationNull },
    { "at_trem_rate", "AT trem rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 14, nullptr, 0, kParameterDesignationNull },
    { "at_bias", "AT env bias", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 14, nullptr, 0, kParameterDesignationNull },
    { "notes", "Notes", "", 0.0f, 16.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m1_env", "M1 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m2_env", "M2 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m3_env", "M3 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m4_env", "M4 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m5_env", "M5 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m6_env", "M6 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m7_env", "M7 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "m8_env", "M8 envelope", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "layout", "Layout", "", 0.0f, 524287.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "name_1", "Name 1", "", 0.0f, 2097151.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "name_2", "Name 2", "", 0.0f, 2097151.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "name_3", "Name 3", "", 0.0f, 2097151.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "name_4", "Name 4", "", 0.0f, 2097151.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
};

// Bypass parameter (kParamCount if none): Plugin.cpp crossfades to the dry input while bypassed
static const uint32_t kBypassParam = kParamCount;

// Outputs filled by the demo meters in Plugin.cpp (peak dB of the audio outputs)
static const uint32_t kMeterCount = 0;
static const uint32_t kMeterParams[kMeterCount > 0 ? kMeterCount : 1] = { 0 };

END_NAMESPACE_DISTRHO
