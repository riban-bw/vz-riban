/*
 * VZ-riban - the voice editor behind the Edit pages: what the four Edit knobs set for the target (a module, or the
 * pitch) and the page (envelope, key follow, velocity, more) chosen on the Edit page, at the step / point chosen
 * there. The fields and their units are the firmware's MENU 1 (firmware/src/vz_ui.h prm_get / prm_set / prm_range):
 * the same bytes, the same values the VZ-1 shows. Shared by the DSP, the native GUI and (as a table) the zynthian
 * widget. No allocation: safe on the audio thread.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <cstdint>
#include <cstdio>

START_NAMESPACE_DISTRHO

namespace vze {

static constexpr uint32_t kTargets = 9;     // M1..M8, PITCH (the DCO)
static constexpr uint32_t kPitch = 8;
static constexpr uint32_t kKnobs = 4;
enum Page : uint32_t { kEnvelope, kKeyFollow, kVelocity, kMore, kPages };

enum Kind : uint32_t {
    kNone,
    kRate,      // ENVELOPE: the step's rate 0..99
    kLevel,     // ENVELOPE: the step's level: a module 0..99, the pitch -63..63
    kSustain,   // ENVELOPE: this step is the sustain point (OFF / ON)
    kEnd,       // ENVELOPE: the end step 1..8
    kKfKey,     // KEY FOLLOW: the point's key 12..120 (MIDI note; C0..C9)
    kKfLevel,   // KEY FOLLOW: the point's level: a module 0..99, the pitch 0..63
    kKfRateKey, // KEY FOLLOW: KF RATE (all envelopes), the point's key
    kKfRate,    // KEY FOLLOW: KF RATE, the point's rate 0..99
    kVCurve,    // VELOCITY: the target's level curve 1..8
    kVSens,     // VELOCITY: the target's level sensitivity 0..31
    kRCurve,    // VELOCITY: VEL RATE curve 1..8 (all envelopes)
    kRSens,     // VELOCITY: VEL RATE sensitivity 0..31
    kAmpSens,   // MORE: a module's AMP SENS 0..7 (how much the envelope bias moves it)
    kVelRate,   // MORE: VEL RATE acts on this step (OFF / ON)
    kFix,       // MORE: a module's fixed pitch (OFF / ON)
    kFixRange,  // MORE: a fixed pitch's range (x1 / x16: four octaves lower)
    kPRange,    // MORE: the pitch envelope's range (NARROW / WIDE: a level step is 100 cents)
};

static const Kind kKinds[2][kPages][kKnobs] = {
    {   // a module
        {kRate, kLevel, kSustain, kEnd},
        {kKfKey, kKfLevel, kKfRateKey, kKfRate},
        {kVCurve, kVSens, kRCurve, kRSens},
        {kAmpSens, kVelRate, kFix, kFixRange},
    },
    {   // the pitch
        {kRate, kLevel, kSustain, kEnd},
        {kKfKey, kKfLevel, kKfRateKey, kKfRate},
        {kVCurve, kVSens, kRCurve, kRSens},
        {kPRange, kVelRate, kNone, kNone},
    },
};

static inline Kind kind(const uint32_t target, const uint32_t page, const uint32_t knob)
{
    return target < kTargets && page < kPages && knob < kKnobs ? kKinds[target == kPitch][page][knob] : kNone;
}

// the knob's name, as the VZ-1's MENU 1 names it
static inline const char* name(const Kind k)
{
    static const char* const N[] = {"-", "Rate", "Level", "Sustain", "End step", "Key", "Level", "Rate key",
                                    "Rate KF", "Curve", "Sens", "Rate curve", "Rate sens", "Amp sens", "Vel rate",
                                    "Fixed", "Fix range", "Range"};
    return k < sizeof N / sizeof N[0] ? N[k] : "-";
}

// the step (ENVELOPE, VEL RATE) or the point (KEY FOLLOW) the Edit page's Step selects: 0-based
static inline uint32_t point(const Kind k, const uint32_t step)
{
    const uint32_t s = step < 1 ? 0 : step - 1;
    return k == kKfKey || k == kKfLevel || k == kKfRateKey || k == kKfRate ? (s > 5 ? 5 : s) : (s > 7 ? 7 : s);
}

static inline void range(const Kind k, const uint32_t target, int32_t& lo, int32_t& hi)
{
    lo = 0;
    switch (k)
    {
    case kRate: case kKfRate: hi = 99; break;
    case kLevel: if (target == kPitch) { lo = -63; hi = 63; } else hi = 99; break;
    case kKfLevel: hi = target == kPitch ? 63 : 99; break;
    case kEnd: case kVCurve: case kRCurve: lo = 1; hi = 8; break;
    case kKfKey: case kKfRateKey: lo = 12; hi = 120; break;
    case kVSens: case kRSens: hi = 31; break;
    case kAmpSens: hi = 7; break;
    case kSustain: case kVelRate: case kFix: case kFixRange: case kPRange: hi = 1; break;
    default: hi = 0; break;
    }
}

static inline uint32_t rateIn(uint32_t d) { return d >= 99u ? 127u : (d * 127u + 49u) / 99u; }
static inline uint32_t rateOut(uint32_t i) { return i >= 127u ? 99u : (i * 99u + 63u) / 127u; }

// the envelope's column in the step table (18 bytes a step: rates at 21, levels at 30): a module 0..7, the pitch 8
static inline uint32_t col(const uint32_t target) { return target == kPitch ? 8u : target; }
static inline uint32_t endByte(const uint32_t target) { return target == kPitch ? 173u : 165u + target; }
// a key follow curve's first byte (6 points of key, level): the module's DCA, the DCO, KF RATE
static inline uint32_t kfBase(const Kind k, const uint32_t target)
{
    return k == kKfRateKey || k == kKfRate ? 292u : target == kPitch ? 280u : 184u + 12u * target;
}
static inline uint32_t vcByte(const Kind k, const uint32_t target)
{
    return k == kRCurve || k == kRSens ? 313u : target == kPitch ? 312u : 304u + target;
}

static inline int32_t get(const uint8_t* v, const uint32_t target, const Kind k, const uint32_t step)
{
    const uint32_t s = point(k, step), c = col(target);
    uint32_t b;
    switch (k)
    {
    case kRate: return static_cast<int32_t>(rateOut(v[21u + 18u * s + c] & 0x7Fu));
    case kLevel:
        b = v[30u + 18u * s + c] & 0x7Fu;
        if (target == kPitch) return static_cast<int32_t>(b) - 64;
        return b > 28u ? static_cast<int32_t>(b) - 28 : 0;
    case kSustain: {                            // the first step marked is the sustain point (vz_engine.h)
        for (uint32_t t = 0; t < 8u; ++t)
            if (v[30u + 18u * t + c] & 0x80u)
                return t == s ? 1 : 0;
        return 0;
    }
    case kEnd: return static_cast<int32_t>((v[endByte(target)] >> 4) & 7u) + 1;
    case kKfKey: case kKfRateKey: return v[kfBase(k, target) + 2u * s] & 0x7F;
    case kKfLevel:
        b = v[kfBase(k, target) + 2u * s + 1u] & 0x7Fu;
        if (target == kPitch) return 63 - static_cast<int32_t>(b & 0x3Fu);
        return b >= 99u ? 0 : 99 - static_cast<int32_t>(b);
    case kKfRate: return static_cast<int32_t>(rateOut(v[kfBase(k, target) + 2u * s + 1u] & 0x7Fu));
    case kVCurve: case kRCurve: return (v[vcByte(k, target)] >> 5) + 1;
    case kVSens: case kRSens: return v[vcByte(k, target)] & 0x1F;
    case kAmpSens: return v[165u + target] & 7u;
    case kVelRate: return v[21u + 18u * s + c] >> 7;
    case kFix: return (v[5u + 2u * target] >> 1) & 1u;
    case kFixRange: return v[5u + 2u * target] & 1u;
    case kPRange: return v[183] >> 7;
    default: return 0;
    }
}

static inline void bits(uint8_t& b, const uint32_t mask, const uint32_t x) { b = static_cast<uint8_t>((b & ~mask) | (x & mask)); }

// set the field (clamped to its range); true if a byte changed
static inline bool set(uint8_t* v, const uint32_t target, const Kind k, const uint32_t step, int32_t x)
{
    int32_t lo, hi;
    range(k, target, lo, hi);
    if (k == kNone || lo == hi || (target == kPitch && (k == kAmpSens || k == kFix || k == kFixRange)) ||
        (target != kPitch && k == kPRange))
        return false;
    x = x < lo ? lo : x > hi ? hi : x;
    const uint32_t s = point(k, step), c = col(target);
    uint32_t u = static_cast<uint32_t>(x);
    uint8_t before[336];
    for (uint32_t i = 0; i < 336u; ++i) before[i] = v[i];
    switch (k)
    {
    case kRate: bits(v[21u + 18u * s + c], 0x7Fu, rateIn(u)); break;
    case kLevel:
        if (target == kPitch) bits(v[30u + 18u * s + c], 0x7Fu, static_cast<uint32_t>(x + 64));
        else bits(v[30u + 18u * s + c], 0x7Fu, u ? u + 28u : 0u);
        break;
    case kSustain:
        for (uint32_t t = 0; t < 8u; ++t) v[30u + 18u * t + c] &= 0x7Fu;
        if (u) v[30u + 18u * s + c] |= 0x80u;
        break;
    case kEnd: bits(v[endByte(target)], 0x70u, (u - 1u) << 4); break;
    case kKfKey: case kKfRateKey: {             // the points stay in order (as the panel keeps them)
        uint8_t* b = &v[kfBase(k, target) + 2u * s];
        if (s > 0u && u < static_cast<uint32_t>(b[-2] & 0x7Fu)) u = b[-2] & 0x7Fu;
        if (s < 5u && u > static_cast<uint32_t>(b[2] & 0x7Fu)) u = b[2] & 0x7Fu;
        *b = static_cast<uint8_t>(u);
        break;
    }
    case kKfLevel:
        v[kfBase(k, target) + 2u * s + 1u] = static_cast<uint8_t>(target == kPitch ? 63u - u : u ? 99u - u : 0x7Fu);
        break;
    case kKfRate: v[kfBase(k, target) + 2u * s + 1u] = static_cast<uint8_t>(rateIn(u)); break;
    case kVCurve: case kRCurve: bits(v[vcByte(k, target)], 0xE0u, (u - 1u) << 5); break;
    case kVSens: case kRSens: bits(v[vcByte(k, target)], 0x1Fu, u); break;
    case kAmpSens: bits(v[165u + target], 7u, u); break;
    case kVelRate: bits(v[21u + 18u * s + c], 0x80u, u << 7); break;
    case kFix: bits(v[5u + 2u * target], 2u, u << 1); break;
    case kFixRange: bits(v[5u + 2u * target], 1u, u); break;
    case kPRange: bits(v[183], 0x80u, u << 7); break;
    default: break;
    }
    for (uint32_t i = 0; i < 336u; ++i)
        if (before[i] != v[i])
            return true;
    return false;
}

// a value as the VZ-1 shows it ("C4", "ON", "x16", "WIDE", "12")
static inline void text(const Kind k, const int32_t x, char* s, const uint32_t n)
{
    static const char* const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    switch (k)
    {
    case kKfKey: case kKfRateKey: std::snprintf(s, n, "%s%d", NOTE[(x % 12 + 12) % 12], x / 12 - 1); break;
    case kSustain: case kVelRate: case kFix: std::snprintf(s, n, "%s", x ? "ON" : "OFF"); break;
    case kFixRange: std::snprintf(s, n, "%s", x ? "x16" : "x1"); break;
    case kPRange: std::snprintf(s, n, "%s", x ? "WIDE" : "NARROW"); break;
    case kNone: std::snprintf(s, n, "-"); break;
    default: std::snprintf(s, n, "%d", x); break;
    }
}

}  // namespace vze

END_NAMESPACE_DISTRHO
