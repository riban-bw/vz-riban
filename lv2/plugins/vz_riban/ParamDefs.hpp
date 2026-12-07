/*
 * VZ-riban - parameters and port groups, shared by DSP (Plugin.cpp) and GUI (UI.cpp).
 * Symbols are stable API (presets, snapshots, MIDI learn, zynthian widget): don't rename them lightly.
 * Control pages in zynthian = port groups (4 controls per page).
 */

#pragma once

#include "DistrhoDetails.hpp"

START_NAMESPACE_DISTRHO

enum ParamId : uint32_t {
    kParamMode = 0,
    kParamKeyAssign = 1,
    kParamSplit = 2,
    kParamSplit12 = 3,
    kParamSplit23 = 4,
    kParamSplit34 = 5,
    kParamLevel = 6,
    kParamOctave = 7,
    kParamBend = 8,
    kParamPitchDepth = 9,
    kParamLineA = 10,
    kParamLineB = 11,
    kParamLineC = 12,
    kParamLineD = 13,
    kParamExtAb = 14,
    kParamExtBc = 15,
    kParamExtCd = 16,
    kParamModule = 17,
    kParamModLevel = 18,
    kParamModWave = 19,
    kParamModAmpSens = 20,
    kParamModCoarse = 21,
    kParamModFine = 22,
    kParamModFixed = 23,
    kParamModFixRange = 24,
    kParamEnvSustain = 25,
    kParamEnvEnd = 26,
    kParamEnvVelRate = 27,
    kParamEnvRange = 28,
    kParamEnvRate1 = 29,
    kParamEnvLevel1 = 30,
    kParamEnvRate2 = 31,
    kParamEnvLevel2 = 32,
    kParamEnvRate3 = 33,
    kParamEnvLevel3 = 34,
    kParamEnvRate4 = 35,
    kParamEnvLevel4 = 36,
    kParamEnvRate5 = 37,
    kParamEnvLevel5 = 38,
    kParamEnvRate6 = 39,
    kParamEnvLevel6 = 40,
    kParamEnvRate7 = 41,
    kParamEnvLevel7 = 42,
    kParamEnvRate8 = 43,
    kParamEnvLevel8 = 44,
    kParamKfKey1 = 45,
    kParamKfLevel1 = 46,
    kParamKfKey2 = 47,
    kParamKfLevel2 = 48,
    kParamKfKey3 = 49,
    kParamKfLevel3 = 50,
    kParamKfKey4 = 51,
    kParamKfLevel4 = 52,
    kParamKfKey5 = 53,
    kParamKfLevel5 = 54,
    kParamKfKey6 = 55,
    kParamKfLevel6 = 56,
    kParamVelCurve = 57,
    kParamVelSens = 58,
    kParamVelRateCurve = 59,
    kParamVelRateSens = 60,
    kParamKfrKey1 = 61,
    kParamKfrRate1 = 62,
    kParamKfrKey2 = 63,
    kParamKfrRate2 = 64,
    kParamKfrKey3 = 65,
    kParamKfrRate3 = 66,
    kParamKfrKey4 = 67,
    kParamKfrRate4 = 68,
    kParamKfrKey5 = 69,
    kParamKfrRate5 = 70,
    kParamKfrKey6 = 71,
    kParamKfrRate6 = 72,
    kParamVibWave = 73,
    kParamVibDepth = 74,
    kParamVibRate = 75,
    kParamVibDelay = 76,
    kParamTremWave = 77,
    kParamTremDepth = 78,
    kParamTremRate = 79,
    kParamTremDelay = 80,
    kParamAtSens = 81,
    kParamAtPitch = 82,
    kParamAtVibDepth = 83,
    kParamAtVibRate = 84,
    kParamAtTremDepth = 85,
    kParamAtTremRate = 86,
    kParamAtBias = 87,
    kParamP1Ch = 88,
    kParamP1Poly = 89,
    kParamP1Level = 90,
    kParamP2Voice = 91,
    kParamP2Ch = 92,
    kParamP2Poly = 93,
    kParamP2Level = 94,
    kParamP3Voice = 95,
    kParamP3Ch = 96,
    kParamP3Poly = 97,
    kParamP3Level = 98,
    kParamP4Voice = 99,
    kParamP4Ch = 100,
    kParamP4Poly = 101,
    kParamP4Level = 102,
    kParamP5Voice = 103,
    kParamP5Ch = 104,
    kParamP5Poly = 105,
    kParamP5Level = 106,
    kParamP6Voice = 107,
    kParamP6Ch = 108,
    kParamP6Poly = 109,
    kParamP6Level = 110,
    kParamP7Voice = 111,
    kParamP7Ch = 112,
    kParamP7Poly = 113,
    kParamP7Level = 114,
    kParamP8Voice = 115,
    kParamP8Ch = 116,
    kParamP8Poly = 117,
    kParamP8Level = 118,
    kParamModLevelSet = 119,
    kParamModWaveSet = 120,
    kParamModAmpSensSet = 121,
    kParamModCoarseSet = 122,
    kParamModFineSet = 123,
    kParamModFixedSet = 124,
    kParamModFixRangeSet = 125,
    kParamEnvSustainSet = 126,
    kParamEnvEndSet = 127,
    kParamEnvVelRateSet = 128,
    kParamEnvRangeSet = 129,
    kParamEnvRate1Set = 130,
    kParamEnvLevel1Set = 131,
    kParamEnvRate2Set = 132,
    kParamEnvLevel2Set = 133,
    kParamEnvRate3Set = 134,
    kParamEnvLevel3Set = 135,
    kParamEnvRate4Set = 136,
    kParamEnvLevel4Set = 137,
    kParamEnvRate5Set = 138,
    kParamEnvLevel5Set = 139,
    kParamEnvRate6Set = 140,
    kParamEnvLevel6Set = 141,
    kParamEnvRate7Set = 142,
    kParamEnvLevel7Set = 143,
    kParamEnvRate8Set = 144,
    kParamEnvLevel8Set = 145,
    kParamKfKey1Set = 146,
    kParamKfLevel1Set = 147,
    kParamKfKey2Set = 148,
    kParamKfLevel2Set = 149,
    kParamKfKey3Set = 150,
    kParamKfLevel3Set = 151,
    kParamKfKey4Set = 152,
    kParamKfLevel4Set = 153,
    kParamKfKey5Set = 154,
    kParamKfLevel5Set = 155,
    kParamKfKey6Set = 156,
    kParamKfLevel6Set = 157,
    kParamVelCurveSet = 158,
    kParamVelSensSet = 159,
    kParamVelRateCurveSet = 160,
    kParamVelRateSensSet = 161,
    kParamKfrKey1Set = 162,
    kParamKfrRate1Set = 163,
    kParamKfrKey2Set = 164,
    kParamKfrRate2Set = 165,
    kParamKfrKey3Set = 166,
    kParamKfrRate3Set = 167,
    kParamKfrKey4Set = 168,
    kParamKfrRate4Set = 169,
    kParamKfrKey5Set = 170,
    kParamKfrRate5Set = 171,
    kParamKfrKey6Set = 172,
    kParamKfrRate6Set = 173,
    kParamNotes = 174,  // output
    kParamM1Env = 175,  // output
    kParamM2Env = 176,  // output
    kParamM3Env = 177,  // output
    kParamM4Env = 178,  // output
    kParamM5Env = 179,  // output
    kParamM6Env = 180,  // output
    kParamM7Env = 181,  // output
    kParamM8Env = 182,  // output
    kParamLayout = 183,  // output
    kParamName1 = 184,  // output
    kParamName2 = 185,  // output
    kParamName3 = 186,  // output
    kParamName4 = 187,  // output
    kParamModLevelVal = 188,  // output
    kParamModLevelMin = 189,  // output
    kParamModLevelMax = 190,  // output
    kParamModWaveVal = 191,  // output
    kParamModWaveMin = 192,  // output
    kParamModWaveMax = 193,  // output
    kParamModAmpSensVal = 194,  // output
    kParamModAmpSensMin = 195,  // output
    kParamModAmpSensMax = 196,  // output
    kParamModCoarseVal = 197,  // output
    kParamModCoarseMin = 198,  // output
    kParamModCoarseMax = 199,  // output
    kParamModFineVal = 200,  // output
    kParamModFineMin = 201,  // output
    kParamModFineMax = 202,  // output
    kParamModFixedVal = 203,  // output
    kParamModFixedMin = 204,  // output
    kParamModFixedMax = 205,  // output
    kParamModFixRangeVal = 206,  // output
    kParamModFixRangeMin = 207,  // output
    kParamModFixRangeMax = 208,  // output
    kParamEnvSustainVal = 209,  // output
    kParamEnvSustainMin = 210,  // output
    kParamEnvSustainMax = 211,  // output
    kParamEnvEndVal = 212,  // output
    kParamEnvEndMin = 213,  // output
    kParamEnvEndMax = 214,  // output
    kParamEnvVelRateVal = 215,  // output
    kParamEnvVelRateMin = 216,  // output
    kParamEnvVelRateMax = 217,  // output
    kParamEnvRangeVal = 218,  // output
    kParamEnvRangeMin = 219,  // output
    kParamEnvRangeMax = 220,  // output
    kParamEnvRate1Val = 221,  // output
    kParamEnvRate1Min = 222,  // output
    kParamEnvRate1Max = 223,  // output
    kParamEnvLevel1Val = 224,  // output
    kParamEnvLevel1Min = 225,  // output
    kParamEnvLevel1Max = 226,  // output
    kParamEnvRate2Val = 227,  // output
    kParamEnvRate2Min = 228,  // output
    kParamEnvRate2Max = 229,  // output
    kParamEnvLevel2Val = 230,  // output
    kParamEnvLevel2Min = 231,  // output
    kParamEnvLevel2Max = 232,  // output
    kParamEnvRate3Val = 233,  // output
    kParamEnvRate3Min = 234,  // output
    kParamEnvRate3Max = 235,  // output
    kParamEnvLevel3Val = 236,  // output
    kParamEnvLevel3Min = 237,  // output
    kParamEnvLevel3Max = 238,  // output
    kParamEnvRate4Val = 239,  // output
    kParamEnvRate4Min = 240,  // output
    kParamEnvRate4Max = 241,  // output
    kParamEnvLevel4Val = 242,  // output
    kParamEnvLevel4Min = 243,  // output
    kParamEnvLevel4Max = 244,  // output
    kParamEnvRate5Val = 245,  // output
    kParamEnvRate5Min = 246,  // output
    kParamEnvRate5Max = 247,  // output
    kParamEnvLevel5Val = 248,  // output
    kParamEnvLevel5Min = 249,  // output
    kParamEnvLevel5Max = 250,  // output
    kParamEnvRate6Val = 251,  // output
    kParamEnvRate6Min = 252,  // output
    kParamEnvRate6Max = 253,  // output
    kParamEnvLevel6Val = 254,  // output
    kParamEnvLevel6Min = 255,  // output
    kParamEnvLevel6Max = 256,  // output
    kParamEnvRate7Val = 257,  // output
    kParamEnvRate7Min = 258,  // output
    kParamEnvRate7Max = 259,  // output
    kParamEnvLevel7Val = 260,  // output
    kParamEnvLevel7Min = 261,  // output
    kParamEnvLevel7Max = 262,  // output
    kParamEnvRate8Val = 263,  // output
    kParamEnvRate8Min = 264,  // output
    kParamEnvRate8Max = 265,  // output
    kParamEnvLevel8Val = 266,  // output
    kParamEnvLevel8Min = 267,  // output
    kParamEnvLevel8Max = 268,  // output
    kParamKfKey1Val = 269,  // output
    kParamKfKey1Min = 270,  // output
    kParamKfKey1Max = 271,  // output
    kParamKfLevel1Val = 272,  // output
    kParamKfLevel1Min = 273,  // output
    kParamKfLevel1Max = 274,  // output
    kParamKfKey2Val = 275,  // output
    kParamKfKey2Min = 276,  // output
    kParamKfKey2Max = 277,  // output
    kParamKfLevel2Val = 278,  // output
    kParamKfLevel2Min = 279,  // output
    kParamKfLevel2Max = 280,  // output
    kParamKfKey3Val = 281,  // output
    kParamKfKey3Min = 282,  // output
    kParamKfKey3Max = 283,  // output
    kParamKfLevel3Val = 284,  // output
    kParamKfLevel3Min = 285,  // output
    kParamKfLevel3Max = 286,  // output
    kParamKfKey4Val = 287,  // output
    kParamKfKey4Min = 288,  // output
    kParamKfKey4Max = 289,  // output
    kParamKfLevel4Val = 290,  // output
    kParamKfLevel4Min = 291,  // output
    kParamKfLevel4Max = 292,  // output
    kParamKfKey5Val = 293,  // output
    kParamKfKey5Min = 294,  // output
    kParamKfKey5Max = 295,  // output
    kParamKfLevel5Val = 296,  // output
    kParamKfLevel5Min = 297,  // output
    kParamKfLevel5Max = 298,  // output
    kParamKfKey6Val = 299,  // output
    kParamKfKey6Min = 300,  // output
    kParamKfKey6Max = 301,  // output
    kParamKfLevel6Val = 302,  // output
    kParamKfLevel6Min = 303,  // output
    kParamKfLevel6Max = 304,  // output
    kParamVelCurveVal = 305,  // output
    kParamVelCurveMin = 306,  // output
    kParamVelCurveMax = 307,  // output
    kParamVelSensVal = 308,  // output
    kParamVelSensMin = 309,  // output
    kParamVelSensMax = 310,  // output
    kParamVelRateCurveVal = 311,  // output
    kParamVelRateCurveMin = 312,  // output
    kParamVelRateCurveMax = 313,  // output
    kParamVelRateSensVal = 314,  // output
    kParamVelRateSensMin = 315,  // output
    kParamVelRateSensMax = 316,  // output
    kParamKfrKey1Val = 317,  // output
    kParamKfrKey1Min = 318,  // output
    kParamKfrKey1Max = 319,  // output
    kParamKfrRate1Val = 320,  // output
    kParamKfrRate1Min = 321,  // output
    kParamKfrRate1Max = 322,  // output
    kParamKfrKey2Val = 323,  // output
    kParamKfrKey2Min = 324,  // output
    kParamKfrKey2Max = 325,  // output
    kParamKfrRate2Val = 326,  // output
    kParamKfrRate2Min = 327,  // output
    kParamKfrRate2Max = 328,  // output
    kParamKfrKey3Val = 329,  // output
    kParamKfrKey3Min = 330,  // output
    kParamKfrKey3Max = 331,  // output
    kParamKfrRate3Val = 332,  // output
    kParamKfrRate3Min = 333,  // output
    kParamKfrRate3Max = 334,  // output
    kParamKfrKey4Val = 335,  // output
    kParamKfrKey4Min = 336,  // output
    kParamKfrKey4Max = 337,  // output
    kParamKfrRate4Val = 338,  // output
    kParamKfrRate4Min = 339,  // output
    kParamKfrRate4Max = 340,  // output
    kParamKfrKey5Val = 341,  // output
    kParamKfrKey5Min = 342,  // output
    kParamKfrKey5Max = 343,  // output
    kParamKfrRate5Val = 344,  // output
    kParamKfrRate5Min = 345,  // output
    kParamKfrRate5Max = 346,  // output
    kParamKfrKey6Val = 347,  // output
    kParamKfrKey6Min = 348,  // output
    kParamKfrKey6Max = 349,  // output
    kParamKfrRate6Val = 350,  // output
    kParamKfrRate6Min = 351,  // output
    kParamKfrRate6Max = 352,  // output
    kParamEnvTarget = 353,  // output
    kParamEnvPos1 = 354,  // output
    kParamEnvPos2 = 355,  // output
    kParamEnvPos3 = 356,  // output
    kParamEnvPos4 = 357,  // output
    kParamEnvPos5 = 358,  // output
    kParamEnvPos6 = 359,  // output
    kParamEnvPos7 = 360,  // output
    kParamEnvPos8 = 361,  // output
    kParamCount
};

enum GroupId : uint32_t {
    kGroupMode = 0,
    kGroupSplit4 = 1,
    kGroupVoice = 2,
    kGroupLines = 3,
    kGroupExt = 4,
    kGroupModule = 5,
    kGroupDetune = 6,
    kGroupEnv = 7,
    kGroupEnv12 = 8,
    kGroupEnv34 = 9,
    kGroupEnv56 = 10,
    kGroupEnv78 = 11,
    kGroupKf12 = 12,
    kGroupKf34 = 13,
    kGroupKf56 = 14,
    kGroupVel = 15,
    kGroupKfr12 = 16,
    kGroupKfr34 = 17,
    kGroupKfr56 = 18,
    kGroupVib = 19,
    kGroupTrem = 20,
    kGroupAt = 21,
    kGroupAt2 = 22,
    kGroupPart1 = 23,
    kGroupPart2 = 24,
    kGroupPart3 = 25,
    kGroupPart4 = 26,
    kGroupPart5 = 27,
    kGroupPart6 = 28,
    kGroupPart7 = 29,
    kGroupPart8 = 30,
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

static const char* const kEnumVoices[] = {
    "1A-1 IPD GRAND",
    "1A-2 UPRIGHT",
    "1A-3 TINE EP",
    "1A-4 REED EP",
    "1A-5 PUNCHY EP",
    "1A-6 HARPSICHORD",
    "1A-7 FUNKY CLAV",
    "1A-8 TOY PIANO",
    "1B-1 ROCK ORGAN",
    "1B-2 JAZZ ORGAN",
    "1B-3 GOSPEL ORGN",
    "1B-4 SOFT FLUTES",
    "1B-5 CHURCH PIPE",
    "1B-6 REED ORGAN",
    "1B-7 COMBO ORGAN",
    "1B-8 THEATRE ORG",
    "1C-1 STRING ENS",
    "1C-2 SLOW STRING",
    "1C-3 CHAMBER STR",
    "1C-4 PIZZICATO",
    "1C-5 CELLO SOLO",
    "1C-6 TREMOLO STR",
    "1C-7 SYNTH STRNG",
    "1C-8 HIGH STRINGS",
    "1D-1 BRASS SECT",
    "1D-2 SOFT HORNS",
    "1D-3 TRUMPET",
    "1D-4 TROMBONE",
    "1D-5 FRENCH HORN",
    "1D-6 SYNTH BRASS",
    "1D-7 STAB BRASS",
    "1D-8 MUTE TRUMPT",
    "1E-1 FLUTE",
    "1E-2 PAN PIPES",
    "1E-3 CLARINET",
    "1E-4 OBOE",
    "1E-5 BASSOON",
    "1E-6 SMOOTH SAX",
    "1E-7 BLUES HARP",
    "1E-8 OCARINA",
    "1F-1 NYLON GTR",
    "1F-2 STEEL GTR",
    "1F-3 12 STRING",
    "1F-4 ARCHTOP GTR",
    "1F-5 CLEAN ELEC",
    "1F-6 HARP",
    "1F-7 SITARISH",
    "1F-8 BANJO",
    "1G-1 MARIMBA",
    "1G-2 VIBRAPHONE",
    "1G-3 XYLOPHONE",
    "1G-4 GLOCKENSPIEL",
    "1G-5 KALIMBA",
    "1G-6 STEEL PAN",
    "1G-7 LOG DRUM",
    "1G-8 CELESTA",
    "1H-1 TUBULAR BEL",
    "1H-2 TOWER BELL",
    "1H-3 HANDBELLS",
    "1H-4 MUSIC BOX",
    "1H-5 CRYSTAL",
    "1H-6 TEMPLE GONG",
    "1H-7 WINE GLASS",
    "1H-8 TINY BELLS",
    "2A-1 FINGER BASS",
    "2A-2 PICK BASS",
    "2A-3 SLAP BASS",
    "2A-4 FRETLESS",
    "2A-5 UPRIGHT BAS",
    "2A-6 MUTED BASS",
    "2A-7 ROUND BASS",
    "2A-8 FUNKY BASS",
    "2B-1 SAW BASS",
    "2B-2 SQUARE BASS",
    "2B-3 SWEEP BASS",
    "2B-4 SUB BASS",
    "2B-5 GROWL BASS",
    "2B-6 ZAP BASS",
    "2B-7 OCTAVE BASS",
    "2B-8 HOLLOW BASS",
    "2C-1 SAW LEAD",
    "2C-2 SQUARE LEAD",
    "2C-3 SCREAMER",
    "2C-4 SINE LEAD",
    "2C-5 OVERDRIVE",
    "2C-6 8-BIT LEAD",
    "2C-7 BRASSY LEAD",
    "2C-8 WAH LEAD",
    "2D-1 WARM PAD",
    "2D-2 ANALOG PAD",
    "2D-3 SILK PAD",
    "2D-4 SWEEP PAD",
    "2D-5 HOLLOW PAD",
    "2D-6 NIGHT PAD",
    "2D-7 MOVING PAD",
    "2D-8 BOWED PAD",
    "2E-1 STARDUST",
    "2E-2 AURORA",
    "2E-3 GLASS PAD",
    "2E-4 HALO",
    "2E-5 SHIMMER",
    "2E-6 NEBULA",
    "2E-7 MORNING MIST",
    "2E-8 CELESTIAL",
    "2F-1 AAH CHOIR",
    "2F-2 OOH CHOIR",
    "2F-3 MALE CHOIR",
    "2F-4 HIGH VOICES",
    "2F-5 VOCAL PAD",
    "2F-6 WHISPERS",
    "2F-7 DOO VOICE",
    "2F-8 HUMMING",
    "2G-1 KICK DRUM",
    "2G-2 SNARE DRUM",
    "2G-3 CLOSED HAT",
    "2G-4 OPEN HAT",
    "2G-5 TOM TOM",
    "2G-6 CONGA",
    "2G-7 HAND CLAP",
    "2G-8 WOOD BLOCK",
    "2H-1 WIND",
    "2H-2 SURF",
    "2H-3 LASER",
    "2H-4 TWO TONE",
    "2H-5 UFO",
    "2H-6 DROPLETS",
    "2H-7 THUNDER",
    "2H-8 HEARTBEAT" };
static const char* const kEnumMode[] = { "NORMAL", "COMBINATION", "OPERATION MEMORY", "MULTI CHANNEL" };
static const char* const kEnumKeyAssign[] = { "1+2", "1/2", "1+2+3+4", "1+2/3+4", "1/3", "1/3+4", "1+2/3", "1+2+3/4", "1/2/3/4" };
static const char* const kEnumLineA[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineB[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineC[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumLineD[] = { "MIX", "PHASE", "RING" };
static const char* const kEnumModule[] = { "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "PITCH" };
static const char* const kEnumVibWave[] = { "TRI", "SAW UP", "SAW DOWN", "SQUARE" };
static const char* const kEnumTremWave[] = { "TRI", "SAW UP", "SAW DOWN", "SQUARE" };
static const char* const kEnumAtPitch[] = { "OFF", "DOWN", "UP" };

static const GroupDef kGroups[kGroupCount > 0 ? static_cast<uint32_t>(kGroupCount) : 1u] = {
    { "mode", "Mode" },
    { "split4", "4-way split" },
    { "voice", "Voice" },
    { "lines", "Lines" },
    { "ext", "Ext phase" },
    { "module", "Module" },
    { "detune", "Detune" },
    { "env", "Envelope" },
    { "env12", "Env 1-2" },
    { "env34", "Env 3-4" },
    { "env56", "Env 5-6" },
    { "env78", "Env 7-8" },
    { "kf12", "Key follow 1-2" },
    { "kf34", "Key follow 3-4" },
    { "kf56", "Key follow 5-6" },
    { "vel", "Velocity" },
    { "kfr12", "Rate key follow 1-2" },
    { "kfr34", "Rate key follow 3-4" },
    { "kfr56", "Rate key follow 5-6" },
    { "vib", "Vibrato" },
    { "trem", "Tremolo" },
    { "at", "After touch" },
    { "at2", "After touch 2" },
    { "part1", "Part 1" },
    { "part2", "Part 2" },
    { "part3", "Part 3" },
    { "part4", "Part 4" },
    { "part5", "Part 5" },
    { "part6", "Part 6" },
    { "part7", "Part 7" },
    { "part8", "Part 8" },
};

static const ParamDef kParams[kParamCount] = {
    { "mode", "Mode", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 0, kEnumMode, 4, kParameterDesignationNull },
    { "key_assign", "Key assign", "", 0.0f, 8.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 0, kEnumKeyAssign, 9, kParameterDesignationNull },
    { "split", "Split", "", 12.0f, 120.0f, 60.0f, kParameterIsAutomatable | kParameterIsInteger, 0, nullptr, 0, kParameterDesignationNull },
    { "split_12", "Split 1/2", "", 12.0f, 120.0f, 52.0f, kParameterIsAutomatable | kParameterIsInteger, 1, nullptr, 0, kParameterDesignationNull },
    { "split_23", "Split 2/3", "", 12.0f, 120.0f, 68.0f, kParameterIsAutomatable | kParameterIsInteger, 1, nullptr, 0, kParameterDesignationNull },
    { "split_34", "Split 3/4", "", 12.0f, 120.0f, 84.0f, kParameterIsAutomatable | kParameterIsInteger, 1, nullptr, 0, kParameterDesignationNull },
    { "level", "Level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "octave", "Octave", "", -2.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "bend", "Bend range", "st", 0.0f, 12.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "pitch_depth", "Pitch env depth", "", 0.0f, 63.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 2, nullptr, 0, kParameterDesignationNull },
    { "line_a", "Line A", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineA, 3, kParameterDesignationNull },
    { "line_b", "Line B", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineB, 3, kParameterDesignationNull },
    { "line_c", "Line C", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineC, 3, kParameterDesignationNull },
    { "line_d", "Line D", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 3, kEnumLineD, 3, kParameterDesignationNull },
    { "ext_ab", "A>B", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "ext_bc", "B>C", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "ext_cd", "C>D", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 4, nullptr, 0, kParameterDesignationNull },
    { "module", "Module", "", 0.0f, 8.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, kEnumModule, 9, kParameterDesignationNull },
    { "mod_level", "Level", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "mod_wave", "Wave", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "mod_amp_sens", "Amp sens", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 5, nullptr, 0, kParameterDesignationNull },
    { "mod_coarse", "Coarse", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "mod_fine", "Fine", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "mod_fixed", "Fixed", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "mod_fix_range", "Fix range", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 6, nullptr, 0, kParameterDesignationNull },
    { "env_sustain", "Sustain step", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "env_end", "End step", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "env_vel_rate", "Vel rate steps", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "env_range", "Pitch range", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 7, nullptr, 0, kParameterDesignationNull },
    { "env_rate_1", "Rate 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "env_level_1", "Level 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "env_rate_2", "Rate 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "env_level_2", "Level 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 8, nullptr, 0, kParameterDesignationNull },
    { "env_rate_3", "Rate 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "env_level_3", "Level 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "env_rate_4", "Rate 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "env_level_4", "Level 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 9, nullptr, 0, kParameterDesignationNull },
    { "env_rate_5", "Rate 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "env_level_5", "Level 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "env_rate_6", "Rate 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "env_level_6", "Level 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 10, nullptr, 0, kParameterDesignationNull },
    { "env_rate_7", "Rate 7", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "env_level_7", "Level 7", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "env_rate_8", "Rate 8", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "env_level_8", "Level 8", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 11, nullptr, 0, kParameterDesignationNull },
    { "kf_key_1", "KF key 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "kf_level_1", "KF level 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "kf_key_2", "KF key 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "kf_level_2", "KF level 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 12, nullptr, 0, kParameterDesignationNull },
    { "kf_key_3", "KF key 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "kf_level_3", "KF level 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "kf_key_4", "KF key 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "kf_level_4", "KF level 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 13, nullptr, 0, kParameterDesignationNull },
    { "kf_key_5", "KF key 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "kf_level_5", "KF level 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "kf_key_6", "KF key 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "kf_level_6", "KF level 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 14, nullptr, 0, kParameterDesignationNull },
    { "vel_curve", "Vel curve", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, nullptr, 0, kParameterDesignationNull },
    { "vel_sens", "Vel sens", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_curve", "Vel rate curve", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_sens", "Vel rate sens", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 15, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_1", "Rate KF key 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 16, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_1", "Rate KF 1", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 16, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_2", "Rate KF key 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 16, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_2", "Rate KF 2", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 16, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_3", "Rate KF key 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 17, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_3", "Rate KF 3", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 17, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_4", "Rate KF key 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 17, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_4", "Rate KF 4", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 17, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_5", "Rate KF key 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 18, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_5", "Rate KF 5", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 18, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_6", "Rate KF key 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 18, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_6", "Rate KF 6", "", -1.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 18, nullptr, 0, kParameterDesignationNull },
    { "vib_wave", "Vibr wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 19, kEnumVibWave, 4, kParameterDesignationNull },
    { "vib_depth", "Vibr depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 19, nullptr, 0, kParameterDesignationNull },
    { "vib_rate", "Vibr rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 19, nullptr, 0, kParameterDesignationNull },
    { "vib_delay", "Vibr delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 19, nullptr, 0, kParameterDesignationNull },
    { "trem_wave", "Trem wave", "", 0.0f, 3.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 20, kEnumTremWave, 4, kParameterDesignationNull },
    { "trem_depth", "Trem depth", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 20, nullptr, 0, kParameterDesignationNull },
    { "trem_rate", "Trem rate", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 20, nullptr, 0, kParameterDesignationNull },
    { "trem_delay", "Trem delay", "", 0.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 20, nullptr, 0, kParameterDesignationNull },
    { "at_sens", "AT sens", "", -99.0f, 99.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 21, nullptr, 0, kParameterDesignationNull },
    { "at_pitch", "AT pitch", "", 0.0f, 2.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger, 21, kEnumAtPitch, 3, kParameterDesignationNull },
    { "at_vib_depth", "AT vib depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 21, nullptr, 0, kParameterDesignationNull },
    { "at_vib_rate", "AT vib rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 21, nullptr, 0, kParameterDesignationNull },
    { "at_trem_depth", "AT trem depth", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 22, nullptr, 0, kParameterDesignationNull },
    { "at_trem_rate", "AT trem rate", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 22, nullptr, 0, kParameterDesignationNull },
    { "at_bias", "AT env bias", "", 0.0f, 1.0f, 0.0f, kParameterIsAutomatable | kParameterIsBoolean, 22, nullptr, 0, kParameterDesignationNull },
    { "p1_ch", "P1 MIDI ch", "", 1.0f, 16.0f, 1.0f, kParameterIsAutomatable | kParameterIsInteger, 23, nullptr, 0, kParameterDesignationNull },
    { "p1_poly", "P1 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 23, nullptr, 0, kParameterDesignationNull },
    { "p1_level", "P1 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 23, nullptr, 0, kParameterDesignationNull },
    { "p2_voice", "P2 voice", "", 0.0f, 127.0f, 1.0f, kParameterIsAutomatable | kParameterIsInteger, 24, kEnumVoices, 128, kParameterDesignationNull },
    { "p2_ch", "P2 MIDI ch", "", 1.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 24, nullptr, 0, kParameterDesignationNull },
    { "p2_poly", "P2 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 24, nullptr, 0, kParameterDesignationNull },
    { "p2_level", "P2 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 24, nullptr, 0, kParameterDesignationNull },
    { "p3_voice", "P3 voice", "", 0.0f, 127.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 25, kEnumVoices, 128, kParameterDesignationNull },
    { "p3_ch", "P3 MIDI ch", "", 1.0f, 16.0f, 3.0f, kParameterIsAutomatable | kParameterIsInteger, 25, nullptr, 0, kParameterDesignationNull },
    { "p3_poly", "P3 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 25, nullptr, 0, kParameterDesignationNull },
    { "p3_level", "P3 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 25, nullptr, 0, kParameterDesignationNull },
    { "p4_voice", "P4 voice", "", 0.0f, 127.0f, 3.0f, kParameterIsAutomatable | kParameterIsInteger, 26, kEnumVoices, 128, kParameterDesignationNull },
    { "p4_ch", "P4 MIDI ch", "", 1.0f, 16.0f, 4.0f, kParameterIsAutomatable | kParameterIsInteger, 26, nullptr, 0, kParameterDesignationNull },
    { "p4_poly", "P4 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 26, nullptr, 0, kParameterDesignationNull },
    { "p4_level", "P4 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 26, nullptr, 0, kParameterDesignationNull },
    { "p5_voice", "P5 voice", "", 0.0f, 127.0f, 4.0f, kParameterIsAutomatable | kParameterIsInteger, 27, kEnumVoices, 128, kParameterDesignationNull },
    { "p5_ch", "P5 MIDI ch", "", 1.0f, 16.0f, 5.0f, kParameterIsAutomatable | kParameterIsInteger, 27, nullptr, 0, kParameterDesignationNull },
    { "p5_poly", "P5 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 27, nullptr, 0, kParameterDesignationNull },
    { "p5_level", "P5 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 27, nullptr, 0, kParameterDesignationNull },
    { "p6_voice", "P6 voice", "", 0.0f, 127.0f, 5.0f, kParameterIsAutomatable | kParameterIsInteger, 28, kEnumVoices, 128, kParameterDesignationNull },
    { "p6_ch", "P6 MIDI ch", "", 1.0f, 16.0f, 6.0f, kParameterIsAutomatable | kParameterIsInteger, 28, nullptr, 0, kParameterDesignationNull },
    { "p6_poly", "P6 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 28, nullptr, 0, kParameterDesignationNull },
    { "p6_level", "P6 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 28, nullptr, 0, kParameterDesignationNull },
    { "p7_voice", "P7 voice", "", 0.0f, 127.0f, 6.0f, kParameterIsAutomatable | kParameterIsInteger, 29, kEnumVoices, 128, kParameterDesignationNull },
    { "p7_ch", "P7 MIDI ch", "", 1.0f, 16.0f, 7.0f, kParameterIsAutomatable | kParameterIsInteger, 29, nullptr, 0, kParameterDesignationNull },
    { "p7_poly", "P7 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 29, nullptr, 0, kParameterDesignationNull },
    { "p7_level", "P7 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 29, nullptr, 0, kParameterDesignationNull },
    { "p8_voice", "P8 voice", "", 0.0f, 127.0f, 7.0f, kParameterIsAutomatable | kParameterIsInteger, 30, kEnumVoices, 128, kParameterDesignationNull },
    { "p8_ch", "P8 MIDI ch", "", 1.0f, 16.0f, 8.0f, kParameterIsAutomatable | kParameterIsInteger, 30, nullptr, 0, kParameterDesignationNull },
    { "p8_poly", "P8 poly", "", 0.0f, 16.0f, 2.0f, kParameterIsAutomatable | kParameterIsInteger, 30, nullptr, 0, kParameterDesignationNull },
    { "p8_level", "P8 level", "", 0.0f, 99.0f, 99.0f, kParameterIsAutomatable | kParameterIsInteger, 30, nullptr, 0, kParameterDesignationNull },
    { "mod_level_set", "Level set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_wave_set", "Wave set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_amp_sens_set", "Amp sens set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_coarse_set", "Coarse set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fine_set", "Fine set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fixed_set", "Fixed set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fix_range_set", "Fix range set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_sustain_set", "Sustain step set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_end_set", "End step set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_vel_rate_set", "Vel rate steps set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_range_set", "Pitch range set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_1_set", "Rate 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_1_set", "Level 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_2_set", "Rate 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_2_set", "Level 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_3_set", "Rate 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_3_set", "Level 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_4_set", "Rate 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_4_set", "Level 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_5_set", "Rate 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_5_set", "Level 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_6_set", "Rate 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_6_set", "Level 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_7_set", "Rate 7 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_7_set", "Level 7 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_8_set", "Rate 8 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_8_set", "Level 8 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_1_set", "KF key 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_1_set", "KF level 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_2_set", "KF key 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_2_set", "KF level 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_3_set", "KF key 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_3_set", "KF level 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_4_set", "KF key 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_4_set", "KF level 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_5_set", "KF key 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_5_set", "KF level 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_6_set", "KF key 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_6_set", "KF level 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_curve_set", "Vel curve set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_sens_set", "Vel sens set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_curve_set", "Vel rate curve set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_sens_set", "Vel rate sens set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_1_set", "Rate KF key 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_1_set", "Rate KF 1 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_2_set", "Rate KF key 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_2_set", "Rate KF 2 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_3_set", "Rate KF key 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_3_set", "Rate KF 3 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_4_set", "Rate KF key 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_4_set", "Rate KF 4 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_5_set", "Rate KF key 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_5_set", "Rate KF 5 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_6_set", "Rate KF key 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_6_set", "Rate KF 6 set", "", -1000.0f, 255.0f, -1000.0f, kParameterIsAutomatable | kParameterIsInteger, -1, nullptr, 0, kParameterDesignationNull },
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
    { "mod_level_val", "Level value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_level_min", "Level min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_level_max", "Level max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_wave_val", "Wave value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_wave_min", "Wave min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_wave_max", "Wave max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_amp_sens_val", "Amp sens value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_amp_sens_min", "Amp sens min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_amp_sens_max", "Amp sens max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_coarse_val", "Coarse value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_coarse_min", "Coarse min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_coarse_max", "Coarse max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fine_val", "Fine value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fine_min", "Fine min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fine_max", "Fine max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fixed_val", "Fixed value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fixed_min", "Fixed min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fixed_max", "Fixed max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fix_range_val", "Fix range value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fix_range_min", "Fix range min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "mod_fix_range_max", "Fix range max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_sustain_val", "Sustain step value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_sustain_min", "Sustain step min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_sustain_max", "Sustain step max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_end_val", "End step value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_end_min", "End step min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_end_max", "End step max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_vel_rate_val", "Vel rate steps value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_vel_rate_min", "Vel rate steps min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_vel_rate_max", "Vel rate steps max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_range_val", "Pitch range value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_range_min", "Pitch range min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_range_max", "Pitch range max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_1_val", "Rate 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_1_min", "Rate 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_1_max", "Rate 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_1_val", "Level 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_1_min", "Level 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_1_max", "Level 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_2_val", "Rate 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_2_min", "Rate 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_2_max", "Rate 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_2_val", "Level 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_2_min", "Level 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_2_max", "Level 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_3_val", "Rate 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_3_min", "Rate 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_3_max", "Rate 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_3_val", "Level 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_3_min", "Level 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_3_max", "Level 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_4_val", "Rate 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_4_min", "Rate 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_4_max", "Rate 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_4_val", "Level 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_4_min", "Level 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_4_max", "Level 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_5_val", "Rate 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_5_min", "Rate 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_5_max", "Rate 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_5_val", "Level 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_5_min", "Level 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_5_max", "Level 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_6_val", "Rate 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_6_min", "Rate 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_6_max", "Rate 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_6_val", "Level 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_6_min", "Level 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_6_max", "Level 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_7_val", "Rate 7 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_7_min", "Rate 7 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_7_max", "Rate 7 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_7_val", "Level 7 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_7_min", "Level 7 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_7_max", "Level 7 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_8_val", "Rate 8 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_8_min", "Rate 8 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_rate_8_max", "Rate 8 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_8_val", "Level 8 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_8_min", "Level 8 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_level_8_max", "Level 8 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_1_val", "KF key 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_1_min", "KF key 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_1_max", "KF key 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_1_val", "KF level 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_1_min", "KF level 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_1_max", "KF level 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_2_val", "KF key 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_2_min", "KF key 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_2_max", "KF key 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_2_val", "KF level 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_2_min", "KF level 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_2_max", "KF level 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_3_val", "KF key 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_3_min", "KF key 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_3_max", "KF key 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_3_val", "KF level 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_3_min", "KF level 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_3_max", "KF level 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_4_val", "KF key 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_4_min", "KF key 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_4_max", "KF key 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_4_val", "KF level 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_4_min", "KF level 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_4_max", "KF level 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_5_val", "KF key 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_5_min", "KF key 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_5_max", "KF key 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_5_val", "KF level 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_5_min", "KF level 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_5_max", "KF level 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_6_val", "KF key 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_6_min", "KF key 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_key_6_max", "KF key 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_6_val", "KF level 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_6_min", "KF level 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kf_level_6_max", "KF level 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_curve_val", "Vel curve value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_curve_min", "Vel curve min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_curve_max", "Vel curve max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_sens_val", "Vel sens value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_sens_min", "Vel sens min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_sens_max", "Vel sens max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_curve_val", "Vel rate curve value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_curve_min", "Vel rate curve min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_curve_max", "Vel rate curve max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_sens_val", "Vel rate sens value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_sens_min", "Vel rate sens min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "vel_rate_sens_max", "Vel rate sens max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_1_val", "Rate KF key 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_1_min", "Rate KF key 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_1_max", "Rate KF key 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_1_val", "Rate KF 1 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_1_min", "Rate KF 1 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_1_max", "Rate KF 1 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_2_val", "Rate KF key 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_2_min", "Rate KF key 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_2_max", "Rate KF key 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_2_val", "Rate KF 2 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_2_min", "Rate KF 2 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_2_max", "Rate KF 2 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_3_val", "Rate KF key 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_3_min", "Rate KF key 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_3_max", "Rate KF key 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_3_val", "Rate KF 3 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_3_min", "Rate KF 3 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_3_max", "Rate KF 3 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_4_val", "Rate KF key 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_4_min", "Rate KF key 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_4_max", "Rate KF key 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_4_val", "Rate KF 4 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_4_min", "Rate KF 4 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_4_max", "Rate KF 4 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_5_val", "Rate KF key 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_5_min", "Rate KF key 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_5_max", "Rate KF key 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_5_val", "Rate KF 5 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_5_min", "Rate KF 5 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_5_max", "Rate KF 5 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_6_val", "Rate KF key 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_6_min", "Rate KF key 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_key_6_max", "Rate KF key 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_6_val", "Rate KF 6 value", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_6_min", "Rate KF 6 min", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "kfr_rate_6_max", "Rate KF 6 max", "", -128.0f, 255.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_target", "Envelope positions' module", "", 0.0f, 8.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_1", "Envelope positions 1-2", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_2", "Envelope positions 3-4", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_3", "Envelope positions 5-6", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_4", "Envelope positions 7-8", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_5", "Envelope positions 9-10", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_6", "Envelope positions 11-12", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_7", "Envelope positions 13-14", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
    { "env_pos_8", "Envelope positions 15-16", "", 0.0f, 16777215.0f, 0.0f, kParameterIsAutomatable | kParameterIsInteger | kParameterIsOutput, -1, nullptr, 0, kParameterDesignationNull },
};

// Bypass parameter (kParamCount if none): Plugin.cpp crossfades to the dry input while bypassed
static const uint32_t kBypassParam = kParamCount;

// Outputs filled by the demo meters in Plugin.cpp (peak dB of the audio outputs)
static const uint32_t kMeterCount = 0;
static const uint32_t kMeterParams[kMeterCount > 0 ? kMeterCount : 1] = { 0 };

END_NAMESPACE_DISTRHO
