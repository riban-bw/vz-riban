/*
 * VZ-riban - the module editor: the Module page's selector (M1..M8, or PITCH: the DCO) and the knobs that edit the
 * module it selects (Module, Detune, Envelope, Env 1-2 .. 7-8, Key follow 1-2 .. 5-6, Velocity) or the whole voice
 * (Vel rate, Rate key follow 1-2 .. 5-6). Each knob has a fixed meaning and follows zynthian's dynamic range
 * convention (zynthian_engine_jalv.py, dyn_range_*): outputs <sym>_val / _min / _max say its value and range for the
 * module selected (min == max: nothing to set there), the host sets it through <sym>_set, and <sym> itself is a
 * nudge (+1 / -1) for a host without the convention. The fields and their units are the firmware's MENU 1
 * (firmware/src/vz_ui.h prm_get / prm_set / prm_range): the same bytes, the same values the VZ-1 shows.
 * Shared by the DSP and the native GUI. No allocation: safe on the audio thread.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <cstdint>
#include <cstdio>

#include "ParamDefs.hpp"

START_NAMESPACE_DISTRHO

namespace vze {

static constexpr uint32_t kTargets = 9;     // M1..M8, PITCH (the DCO)
static constexpr uint32_t kPitch = 8;

enum Kind : uint32_t {
    kNone,
    kModLevel,     // a module: DCA ENV DEPTH 0..99 (0: the module is off); PITCH: DCO ENV DEPTH 0..63
    kWave,         // a module: WAVE FORM 0..7
    kAmpSens,      // a module: AMP SENS 0..7 (how much the envelope bias moves it)
    kCoarse,       // a module: DETUNE in semitones -127..127; fixed pitch: the key 0..127
    kFine,         // a module: DETUNE fine 0..63
    kFix,          // a module: PITCH FIX (OFF / ON)
    kFixRange,     // a fixed module: x1 / x16 (four octaves lower)
    kSustain,      // the envelope's sustain step: OFF, 1..8
    kEnd,          // the envelope's end step 1..8
    kVelRateMask,  // the steps VEL RATE acts on (a bit a step)
    kPRange,       // PITCH: the pitch envelope's range NARROW / WIDE
    kRate,         // an envelope step's rate 0..99
    kEnvLevel,     // an envelope step's level: a module 0..99, PITCH -63..63
    kKfKey,        // a key follow point's key 12..120
    kKfLevel,      // a key follow point's level: a module 0..99, PITCH 0..63
    kVCurve,       // velocity: the curve 1..8
    kVSens,        // velocity: the sensitivity 0..31
    kRCurve,       // VEL RATE (the voice): curve 1..8
    kRSens,        // VEL RATE (the voice): sensitivity 0..31
    kKfrKey,       // KF RATE (the voice): a point's key 12..120
    kKfrRate,      // KF RATE (the voice): a point's rate 0..99
};

struct Dyn { Kind kind; uint32_t step; };   // step: 1-based (an envelope step, a key follow point), 0: none

// The knobs, in port order: <sym> kParamModLevel.., <sym>_set kParamModLevelSet.., outputs from kParamModLevelVal,
// 3 each (val, min, max)
static const Dyn kDyn[] = {
    {kModLevel, 0},  // mod_level
    {kWave, 0},  // mod_wave
    {kAmpSens, 0},  // mod_amp_sens
    {kCoarse, 0},  // mod_coarse
    {kFine, 0},  // mod_fine
    {kFix, 0},  // mod_fixed
    {kFixRange, 0},  // mod_fix_range
    {kSustain, 0},  // env_sustain
    {kEnd, 0},  // env_end
    {kVelRateMask, 0},  // env_vel_rate
    {kPRange, 0},  // env_range
    {kRate, 1},  // env_rate_1
    {kEnvLevel, 1},  // env_level_1
    {kRate, 2},  // env_rate_2
    {kEnvLevel, 2},  // env_level_2
    {kRate, 3},  // env_rate_3
    {kEnvLevel, 3},  // env_level_3
    {kRate, 4},  // env_rate_4
    {kEnvLevel, 4},  // env_level_4
    {kRate, 5},  // env_rate_5
    {kEnvLevel, 5},  // env_level_5
    {kRate, 6},  // env_rate_6
    {kEnvLevel, 6},  // env_level_6
    {kRate, 7},  // env_rate_7
    {kEnvLevel, 7},  // env_level_7
    {kRate, 8},  // env_rate_8
    {kEnvLevel, 8},  // env_level_8
    {kKfKey, 1},  // kf_key_1
    {kKfLevel, 1},  // kf_level_1
    {kKfKey, 2},  // kf_key_2
    {kKfLevel, 2},  // kf_level_2
    {kKfKey, 3},  // kf_key_3
    {kKfLevel, 3},  // kf_level_3
    {kKfKey, 4},  // kf_key_4
    {kKfLevel, 4},  // kf_level_4
    {kKfKey, 5},  // kf_key_5
    {kKfLevel, 5},  // kf_level_5
    {kKfKey, 6},  // kf_key_6
    {kKfLevel, 6},  // kf_level_6
    {kVCurve, 0},  // vel_curve
    {kVSens, 0},  // vel_sens
    {kRCurve, 0},  // vel_rate_curve
    {kRSens, 0},  // vel_rate_sens
    {kKfrKey, 1},  // kfr_key_1
    {kKfrRate, 1},  // kfr_rate_1
    {kKfrKey, 2},  // kfr_key_2
    {kKfrRate, 2},  // kfr_rate_2
    {kKfrKey, 3},  // kfr_key_3
    {kKfrRate, 3},  // kfr_rate_3
    {kKfrKey, 4},  // kfr_key_4
    {kKfrRate, 4},  // kfr_rate_4
    {kKfrKey, 5},  // kfr_key_5
    {kKfrRate, 5},  // kfr_rate_5
    {kKfrKey, 6},  // kfr_key_6
    {kKfrRate, 6},  // kfr_rate_6
};
static constexpr uint32_t kDynCount = sizeof kDyn / sizeof kDyn[0];
static_assert(kParamKfrRate6 - kParamModLevel + 1 == kDynCount, "the knobs are contiguous");
static_assert(kParamKfrRate6Set - kParamModLevelSet + 1 == kDynCount, "their _set inputs too");
static_assert(kParamKfrRate6Val - kParamModLevelVal == 3 * (kDynCount - 1), "and their outputs, 3 each");

// the knob of control index i (its nudge or its _set), else -1
static inline int knobOf(const uint32_t i)
{
    if (i >= kParamModLevel && i <= kParamKfrRate6)
        return static_cast<int>(i - kParamModLevel);
    if (i >= kParamModLevelSet && i <= kParamKfrRate6Set)
        return static_cast<int>(i - kParamModLevelSet);
    return -1;
}
static inline uint32_t valOut(const uint32_t k) { return kParamModLevelVal + 3 * k; }

static inline uint32_t rateIn(uint32_t d) { return d >= 99u ? 127u : (d * 127u + 49u) / 99u; }
static inline uint32_t rateOut(uint32_t i) { return i >= 127u ? 99u : (i * 99u + 63u) / 127u; }

static inline bool isPitchKind(const Kind k)   // the kinds PITCH has (the others are a module's)
{
    return k != kWave && k != kAmpSens && k != kCoarse && k != kFine && k != kFix && k != kFixRange;
}
static inline bool isFixed(const uint8_t* v, const uint32_t m) { return (v[5u + 2u * m] & 2u) != 0; }

// the envelope's column in the step table (18 bytes a step: rates at 21, levels at 30): a module 0..7, PITCH 8
static inline uint32_t col(const uint32_t target) { return target == kPitch ? 8u : target; }
static inline uint32_t endByte(const uint32_t target) { return target == kPitch ? 173u : 165u + target; }
static inline uint32_t kfBase(const Kind k, const uint32_t target)
{
    return k == kKfrKey || k == kKfrRate ? 292u : target == kPitch ? 280u : 184u + 12u * target;
}
static inline uint32_t vcByte(const Kind k, const uint32_t target)
{
    return k == kRCurve || k == kRSens ? 313u : target == kPitch ? 312u : 304u + target;
}
static inline uint32_t pt(const Dyn& d) { return d.step ? d.step - 1u : 0u; }

// the knob's range for the target in voice v (lo == hi: nothing to set)
static inline void range(const uint8_t* v, const Dyn& d, const uint32_t target, int32_t& lo, int32_t& hi)
{
    lo = hi = 0;
    if (target >= kTargets || (target == kPitch && !isPitchKind(d.kind)) || (target != kPitch && d.kind == kPRange))
        return;
    switch (d.kind)
    {
    case kModLevel: hi = target == kPitch ? 63 : 99; break;
    case kWave: case kAmpSens: hi = 7; break;
    case kCoarse: if (isFixed(v, target)) hi = 127; else { lo = -127; hi = 127; } break;
    case kFine: hi = 63; break;
    case kFix: case kPRange: hi = 1; break;
    case kFixRange: if (isFixed(v, target)) hi = 1; break;
    case kSustain: hi = 8; break;
    case kEnd: case kVCurve: case kRCurve: lo = 1; hi = 8; break;
    case kVelRateMask: hi = 255; break;
    case kRate: case kKfrRate: hi = 99; break;
    case kEnvLevel: if (target == kPitch) { lo = -63; hi = 63; } else hi = 99; break;
    case kKfLevel: hi = target == kPitch ? 63 : 99; break;
    case kKfKey: case kKfrKey: lo = 12; hi = 120; break;
    case kVSens: case kRSens: hi = 31; break;
    default: break;
    }
}

static inline int32_t get(const uint8_t* v, const Dyn& d, const uint32_t target)
{
    const uint32_t m = target, c = col(target), s = pt(d);
    uint32_t b;
    switch (d.kind)
    {
    case kModLevel:
        if (target == kPitch) return 63 - static_cast<int32_t>(v[183] & 0x3Fu);
        b = v[175u + m];
        return (b & 0x80u) || (b & 0x7Fu) > 99u ? 0 : 99 - static_cast<int32_t>(b & 0x7Fu);
    case kWave: return (v[1u + m / 2u] >> ((m & 1u) ? 3u : 0u)) & 7u;
    case kAmpSens: return v[165u + m] & 7u;
    case kCoarse: {
        const int32_t n = v[6u + 2u * m] & 0x7F;
        return isFixed(v, m) || (v[6u + 2u * m] & 0x80u) ? n : -n;
    }
    case kFine: return v[5u + 2u * m] >> 2;
    case kFix: return (v[5u + 2u * m] >> 1) & 1u;
    case kFixRange: return v[5u + 2u * m] & 1u;
    case kSustain:   // the first step marked is the sustain point (vz_engine.h)
        for (uint32_t t = 0; t < 8u; ++t)
            if (v[30u + 18u * t + c] & 0x80u)
                return static_cast<int32_t>(t) + 1;
        return 0;
    case kEnd: return static_cast<int32_t>((v[endByte(target)] >> 4) & 7u) + 1;
    case kVelRateMask: {
        int32_t x = 0;
        for (uint32_t t = 0; t < 8u; ++t)
            x |= (v[21u + 18u * t + c] >> 7) << t;
        return x;
    }
    case kPRange: return v[183] >> 7;
    case kRate: return static_cast<int32_t>(rateOut(v[21u + 18u * s + c] & 0x7Fu));
    case kEnvLevel:
        b = v[30u + 18u * s + c] & 0x7Fu;
        if (target == kPitch) return static_cast<int32_t>(b) - 64;
        return b > 28u ? static_cast<int32_t>(b) - 28 : 0;
    case kKfKey: case kKfrKey: return v[kfBase(d.kind, target) + 2u * s] & 0x7F;
    case kKfLevel:
        b = v[kfBase(d.kind, target) + 2u * s + 1u] & 0x7Fu;
        if (target == kPitch) return 63 - static_cast<int32_t>(b & 0x3Fu);
        return b >= 99u ? 0 : 99 - static_cast<int32_t>(b);
    case kKfrRate: return static_cast<int32_t>(rateOut(v[kfBase(d.kind, target) + 2u * s + 1u] & 0x7Fu));
    case kVCurve: case kRCurve: return (v[vcByte(d.kind, target)] >> 5) + 1;
    case kVSens: case kRSens: return v[vcByte(d.kind, target)] & 0x1F;
    default: return 0;
    }
}

static inline void bits(uint8_t& b, const uint32_t mask, const uint32_t x) { b = static_cast<uint8_t>((b & ~mask) | (x & mask)); }

// set the field (clamped to its range); true if a byte changed
static inline bool set(uint8_t* v, const Dyn& d, const uint32_t target, int32_t x)
{
    int32_t lo, hi;
    range(v, d, target, lo, hi);
    if (lo == hi)
        return false;
    x = x < lo ? lo : x > hi ? hi : x;
    const uint32_t m = target, c = col(target), s = pt(d);
    uint32_t u = static_cast<uint32_t>(x);
    uint8_t before[336];
    for (uint32_t i = 0; i < 336u; ++i) before[i] = v[i];
    switch (d.kind)
    {
    case kModLevel:
        if (target == kPitch) bits(v[183], 0x3Fu, 63u - u);
        else v[175u + m] = static_cast<uint8_t>(u ? 99u - u : 0xFFu);
        break;
    case kWave: bits(v[1u + m / 2u], (m & 1u) ? 0x38u : 7u, (m & 1u) ? u << 3 : u); break;
    case kAmpSens: bits(v[165u + m], 7u, u); break;
    case kCoarse:
        if (isFixed(v, m)) bits(v[6u + 2u * m], 0x7Fu, u);
        else v[6u + 2u * m] = static_cast<uint8_t>((x >= 0 ? 0x80u : 0u) | static_cast<uint32_t>(x < 0 ? -x : x));
        break;
    case kFine: bits(v[5u + 2u * m], 0xFCu, u << 2); break;
    case kFix: bits(v[5u + 2u * m], 2u, u << 1); break;
    case kFixRange: bits(v[5u + 2u * m], 1u, u); break;
    case kSustain:
        for (uint32_t t = 0; t < 8u; ++t) v[30u + 18u * t + c] &= 0x7Fu;
        if (u) v[30u + 18u * (u - 1u) + c] |= 0x80u;
        break;
    case kEnd: bits(v[endByte(target)], 0x70u, (u - 1u) << 4); break;
    case kVelRateMask:
        for (uint32_t t = 0; t < 8u; ++t) bits(v[21u + 18u * t + c], 0x80u, ((u >> t) & 1u) << 7);
        break;
    case kPRange: bits(v[183], 0x80u, u << 7); break;
    case kRate: bits(v[21u + 18u * s + c], 0x7Fu, rateIn(u)); break;
    case kEnvLevel:
        if (target == kPitch) bits(v[30u + 18u * s + c], 0x7Fu, static_cast<uint32_t>(x + 64));
        else bits(v[30u + 18u * s + c], 0x7Fu, u ? u + 28u : 0u);
        break;
    case kKfKey: case kKfrKey: {   // the points stay in order (as the panel keeps them)
        uint8_t* b = &v[kfBase(d.kind, target) + 2u * s];
        if (s > 0u && u < static_cast<uint32_t>(b[-2] & 0x7Fu)) u = b[-2] & 0x7Fu;
        if (s < 5u && u > static_cast<uint32_t>(b[2] & 0x7Fu)) u = b[2] & 0x7Fu;
        *b = static_cast<uint8_t>(u);
        break;
    }
    case kKfLevel:
        v[kfBase(d.kind, target) + 2u * s + 1u] = static_cast<uint8_t>(target == kPitch ? 63u - u : u ? 99u - u : 0x7Fu);
        break;
    case kKfrRate: v[kfBase(d.kind, target) + 2u * s + 1u] = static_cast<uint8_t>(rateIn(u)); break;
    case kVCurve: case kRCurve: bits(v[vcByte(d.kind, target)], 0xE0u, (u - 1u) << 5); break;
    case kVSens: case kRSens: bits(v[vcByte(d.kind, target)], 0x1Fu, u); break;
    default: break;
    }
    for (uint32_t i = 0; i < 336u; ++i)
        if (before[i] != v[i])
            return true;
    return false;
}

// a value as the VZ-1 shows it (the same texts as the _set ports' labels: "C4", "ON", "x16", "WIDE", "SAW3")
static inline void text(const Kind k, const int32_t x, char* s, const uint32_t n)
{
    static const char* const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char* const WAVE[8] = {"SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2"};
    switch (k)
    {
    case kKfKey: case kKfrKey: std::snprintf(s, n, "%s%d", NOTE[(x % 12 + 12) % 12], x / 12 - 1); break;
    case kWave: std::snprintf(s, n, "%s", WAVE[x & 7]); break;
    case kFix: std::snprintf(s, n, "%s", x ? "ON" : "OFF"); break;
    case kSustain: if (x) std::snprintf(s, n, "%d", x); else std::snprintf(s, n, "OFF"); break;
    case kFixRange: std::snprintf(s, n, "%s", x ? "x16" : "x1"); break;
    case kPRange: std::snprintf(s, n, "%s", x ? "WIDE" : "NARROW"); break;
    case kVelRateMask: {
        char b[9];
        for (int t = 0; t < 8; ++t) b[t] = (x >> t) & 1 ? static_cast<char>('1' + t) : '-';
        b[8] = '\0';
        std::snprintf(s, n, "%s", b);
        break;
    }
    default: std::snprintf(s, n, "%d", x); break;
    }
}

}  // namespace vze

END_NAMESPACE_DISTRHO
