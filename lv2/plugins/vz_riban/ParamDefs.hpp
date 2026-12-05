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
    kParamEditTarget = 4,
    kParamEditPage = 5,
    kParamEditStep = 6,
    kParamEdit1 = 7,
    kParamEdit2 = 8,
    kParamEdit3 = 9,
    kParamEdit4 = 10,
    kParamLineA = 11,
    kParamLineB = 12,
    kParamLineC = 13,
    kParamLineD = 14,
    kParamExtAb = 15,
    kParamExtBc = 16,
    kParamExtCd = 17,
    kParamM1Level = 18,
    kParamM1Wave = 19,
    kParamM1Coarse = 20,
    kParamM1Fine = 21,
    kParamM2Level = 22,
    kParamM2Wave = 23,
    kParamM2Coarse = 24,
    kParamM2Fine = 25,
    kParamM3Level = 26,
    kParamM3Wave = 27,
    kParamM3Coarse = 28,
    kParamM3Fine = 29,
    kParamM4Level = 30,
    kParamM4Wave = 31,
    kParamM4Coarse = 32,
    kParamM4Fine = 33,
    kParamM5Level = 34,
    kParamM5Wave = 35,
    kParamM5Coarse = 36,
    kParamM5Fine = 37,
    kParamM6Level = 38,
    kParamM6Wave = 39,
    kParamM6Coarse = 40,
    kParamM6Fine = 41,
    kParamM7Level = 42,
    kParamM7Wave = 43,
    kParamM7Coarse = 44,
    kParamM7Fine = 45,
    kParamM8Level = 46,
    kParamM8Wave = 47,
    kParamM8Coarse = 48,
    kParamM8Fine = 49,
    kParamVibWave = 50,
    kParamVibDepth = 51,
    kParamVibRate = 52,
    kParamVibDelay = 53,
    kParamTremWave = 54,
    kParamTremDepth = 55,
    kParamTremRate = 56,
    kParamTremDelay = 57,
    kParamAtSens = 58,
    kParamAtPitch = 59,
    kParamAtVibDepth = 60,
    kParamAtVibRate = 61,
    kParamAtTremDepth = 62,
    kParamAtTremRate = 63,
    kParamAtBias = 64,
    kParamEdit1Set = 65,
    kParamEdit2Set = 66,
    kParamEdit3Set = 67,
    kParamEdit4Set = 68,
    kParamNotes = 69,  // output
    kParamM1Env = 70,  // output
    kParamM2Env = 71,  // output
    kParamM3Env = 72,  // output
    kParamM4Env = 73,  // output
    kParamM5Env = 74,  // output
    kParamM6Env = 75,  // output
    kParamM7Env = 76,  // output
    kParamM8Env = 77,  // output
    kParamLayout = 78,  // output
    kParamName1 = 79,  // output
    kParamName2 = 80,  // output
    kParamName3 = 81,  // output
    kParamName4 = 82,  // output
    kParamEdit1Val = 83,  // output
    kParamEdit1Min = 84,  // output
    kParamEdit1Max = 85,  // output
    kParamEdit2Val = 86,  // output
    kParamEdit2Min = 87,  // output
    kParamEdit2Max = 88,  // output
    kParamEdit3Val = 89,  // output
    kParamEdit3Min = 90,  // output
    kParamEdit3Max = 91,  // output
    kParamEdit4Val = 92,  // output
    kParamEdit4Min = 93,  // output
    kParamEdit4Max = 94,  // output
    kParamCount
};

enum GroupId : uint32_t {
    kGroupVoice = 0,
    kGroupEdit = 1,
    kGroupEditValues = 2,
    kGroupLines = 3,
    kGroupExt = 4,
    kGroupM1 = 5,
    kGroupM2 = 6,
    kGroupM3 = 7,
    kGroupM4 = 8,
    kGroupM5 = 9,
    kGroupM6 = 10,
    kGroupM7 = 11,
    kGroupM8 = 12,
    kGroupVib = 13,
    kGroupTrem = 14,
    kGroupAt = 15,
    kGroupAt2 = 16,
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

static const char* const kEnumEditTarget[] = { "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "PITCH" };
static const char* const kEnumEditPage[] = { "ENVELOPE", "KEY FOLLOW", "VELOCITY", "MORE" };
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
    { "edit", "Edit" },
    { "edit_values", "Edit values" },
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
    { "edit_target", "Edit", "", 0.0f, 8.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumEditTarget, 9, kParameterDesignationNull },
    { "edit_page", "Edit page", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 1, kEnumEditPage, 4, kParameterDesignationNull },
    { "edit_step", "Step", "", 1.0f, 8.0f, 1.0f, kParameterIsAutomatable | kParameterIsInteger, 1, nullptr, 0, kParameterDesignationNull },
    { "edit_1", "Edit 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "edit_2", "Edit 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "edit_3", "Edit 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "edit_4", "Edit 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "line_a", "Line A", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineA, 3, kParameterDesignationNull },
    { "line_b", "Line B", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineB, 3, kParameterDesignationNull },
    { "line_c", "Line C", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineC, 3, kParameterDesignationNull },
    { "line_d", "Line D", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineD, 3, kParameterDesignationNull },
    { "ext_ab", "A>B", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "ext_bc", "B>C", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "ext_cd", "C>D", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "m1_level", "M1 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m1_wave", "M1 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, kEnumM1Wave, 8, kParameterDesignationNull },
    { "m1_coarse", "M1 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m1_fine", "M1 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "m2_level", "M2 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m2_wave", "M2 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, kEnumM2Wave, 8, kParameterDesignationNull },
    { "m2_coarse", "M2 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m2_fine", "M2 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "m3_level", "M3 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m3_wave", "M3 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, kEnumM3Wave, 8, kParameterDesignationNull },
    { "m3_coarse", "M3 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m3_fine", "M3 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "m4_level", "M4 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m4_wave", "M4 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, kEnumM4Wave, 8, kParameterDesignationNull },
    { "m4_coarse", "M4 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m4_fine", "M4 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "m5_level", "M5 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m5_wave", "M5 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, kEnumM5Wave, 8, kParameterDesignationNull },
    { "m5_coarse", "M5 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m5_fine", "M5 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "m6_level", "M6 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "m6_wave", "M6 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, kEnumM6Wave, 8, kParameterDesignationNull },
    { "m6_coarse", "M6 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "m6_fine", "M6 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "m7_level", "M7 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "m7_wave", "M7 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, kEnumM7Wave, 8, kParameterDesignationNull },
    { "m7_coarse", "M7 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "m7_fine", "M7 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "m8_level", "M8 level", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "m8_wave", "M8 wave", "", 0.0f, 7.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, kEnumM8Wave, 8, kParameterDesignationNull },
    { "m8_coarse", "M8 coarse", "st", -59.0f, 59.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "m8_fine", "M8 fine", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "vib_wave", "Vibr wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, kEnumVibWave, 4, kParameterDesignationNull },
    { "vib_depth", "Vibr depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "vib_rate", "Vibr rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "vib_delay", "Vibr delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "trem_wave", "Trem wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, kEnumTremWave, 4, kParameterDesignationNull },
    { "trem_depth", "Trem depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "trem_rate", "Trem rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "trem_delay", "Trem delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "at_sens", "AT sens", "", -99.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, nullptr, 0, kParameterDesignationNull },
    { "at_pitch", "AT pitch", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, kEnumAtPitch, 3, kParameterDesignationNull },
    { "at_vib_depth", "AT vib depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 15, nullptr, 0, kParameterDesignationNull },
    { "at_vib_rate", "AT vib rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 15, nullptr, 0, kParameterDesignationNull },
    { "at_trem_depth", "AT trem depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 16, nullptr, 0, kParameterDesignationNull },
    { "at_trem_rate", "AT trem rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 16, nullptr, 0, kParameterDesignationNull },
    { "at_bias", "AT env bias", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 16, nullptr, 0, kParameterDesignationNull },
    { "edit_1_set", "Edit 1 set", "", -1000.0f, 127.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_2_set", "Edit 2 set", "", -1000.0f, 127.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_3_set", "Edit 3 set", "", -1000.0f, 127.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_4_set", "Edit 4 set", "", -1000.0f, 127.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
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
    { "edit_1_val", "Edit 1 value", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_1_min", "Edit 1 min", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_1_max", "Edit 1 max", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_2_val", "Edit 2 value", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_2_min", "Edit 2 min", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_2_max", "Edit 2 max", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_3_val", "Edit 3 value", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_3_min", "Edit 3 min", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_3_max", "Edit 3 max", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_4_val", "Edit 4 value", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_4_min", "Edit 4 min", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "edit_4_max", "Edit 4 max", "", -63.0f, 127.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
};

// Bypass parameter (kParamCount if none): Plugin.cpp crossfades to the dry input while bypassed
static const uint32_t kBypassParam = kParamCount;

// Outputs filled by the demo meters in Plugin.cpp (peak dB of the audio outputs)
static const uint32_t kMeterCount = 0;
static const uint32_t kMeterParams[kMeterCount > 0 ? kMeterCount : 1] = { 0 };

END_NAMESPACE_DISTRHO
