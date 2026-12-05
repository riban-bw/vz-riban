/*
 * VZ-riban - the controls (ParamDefs.hpp) as fields of a VZ voice (336 bytes, docs/VZ1-DATA.md), in the panel's own
 * units (the same conversions as firmware/src/vz_store.h), and the VZ-1's voice dump (Tone Data 1).
 * Shared by the DSP and the native GUI. No allocation: safe on the audio thread.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <cstdint>
#include <cstring>

#include "ParamDefs.hpp"

START_NAMESPACE_DISTRHO

static constexpr uint32_t kVoiceLen = 336;

namespace vzv {

// 0..99 shown <-> 0..127 stored (rates, LFO depth / rate / delay): as vz_store.h
static inline uint32_t rateIn(uint32_t d) { return d >= 99u ? 127u : (d * 127u + 49u) / 99u; }
static inline uint32_t rateOut(uint32_t i) { return i >= 127u ? 99u : (i * 99u + 63u) / 127u; }

static inline int clampi(const float v, const int lo, const int hi)
{
    const int i = static_cast<int>(v < 0.0f ? v - 0.5f : v + 0.5f);
    return i < lo ? lo : i > hi ? hi : i;
}

// module m (0..7): its wave's bits in its line's byte (1..4): M1, M3.. bits 2-0, M2, M4.. bits 5-3
static inline uint32_t waveShift(const uint32_t m) { return (m & 1u) ? 3u : 0u; }

static inline bool isFixed(const uint8_t* v, const uint32_t m) { return (v[5 + 2 * m] & 0x02u) != 0; }

// The value of control `id` in voice v
static inline float get(const uint8_t* v, const uint32_t id)
{
    if (id >= kParamM1Level && id <= kParamM8Fine)
    {
        const uint32_t m = (id - kParamM1Level) / 4, k = (id - kParamM1Level) % 4;
        switch (k)
        {
        case 0: {  // level: DCA ENV DEPTH, 0 = OFF
            const uint8_t b = v[175 + m];
            const int depth = 99 - static_cast<int>(b & 0x7Fu);
            return (b & 0x80u) || depth < 0 ? 0.0f : static_cast<float>(depth);
        }
        case 1:
            return static_cast<float>((v[1 + m / 2] >> waveShift(m)) & 7u);
        case 2: {
            if (isFixed(v, m))
                return 0.0f;
            const int n = v[6 + 2 * m] & 0x7F;
            const int c = (v[6 + 2 * m] & 0x80u) ? n : -n;
            return static_cast<float>(c < -59 ? -59 : c > 59 ? 59 : c);
        }
        default:
            return isFixed(v, m) ? 0.0f : static_cast<float>(v[5 + 2 * m] >> 2);
        }
    }
    switch (id)
    {
    case kParamLevel: { const int l = 99 - v[174]; return static_cast<float>(l < 0 ? 0 : l); }
    case kParamOctave: { const int o = (v[314] >> 5) & 3; return static_cast<float>((v[314] & 0x80u) ? o : -o); }
    case kParamPitchDepth: return static_cast<float>(63 - (v[183] & 0x3F));
    case kParamLineA: case kParamLineB: case kParamLineC: case kParamLineD: {
        const uint32_t mode = v[1 + id - kParamLineA] >> 6;
        return static_cast<float>(mode > 2 ? 0 : mode);
    }
    case kParamExtAb: case kParamExtBc: case kParamExtCd:
        return (v[0] >> (id - kParamExtAb)) & 1u ? 1.0f : 0.0f;
    case kParamVibWave: return static_cast<float>(v[314] & 3u);
    case kParamVibDepth: return static_cast<float>(rateOut(v[315] & 0x7Fu));
    case kParamVibRate: return static_cast<float>(rateOut(v[316] & 0x7Fu));
    case kParamVibDelay: return static_cast<float>(rateOut(v[317] & 0x7Fu));
    case kParamTremWave: return static_cast<float>(v[318] & 3u);
    case kParamTremDepth: return static_cast<float>(rateOut(v[319] & 0x7Fu));
    case kParamTremRate: return static_cast<float>(rateOut(v[320] & 0x7Fu));
    case kParamTremDelay: return static_cast<float>(rateOut(v[321] & 0x7Fu));
    default: return 0.0f;  // bend range: the plugin's, not the voice's
    }
}

// Write control `id` = value into voice v. Returns true if a byte changed.
static inline bool set(uint8_t* v, const uint32_t id, const float value)
{
    uint8_t before[kVoiceLen];
    std::memcpy(before, v, kVoiceLen);
    if (id >= kParamM1Level && id <= kParamM8Fine)
    {
        const uint32_t m = (id - kParamM1Level) / 4, k = (id - kParamM1Level) % 4;
        switch (k)
        {
        case 0: {
            const int depth = clampi(value, 0, 99);
            v[175 + m] = depth ? static_cast<uint8_t>(99 - depth) : static_cast<uint8_t>(0x80u | 0x7Fu);
            break;
        }
        case 1: {
            const uint32_t s = waveShift(m);
            uint8_t& b = v[1 + m / 2];
            b = static_cast<uint8_t>((b & ~(7u << s)) | (static_cast<uint32_t>(clampi(value, 0, 7)) << s));
            break;
        }
        case 2:
            if (!isFixed(v, m))  // a fixed-pitch module keeps its pitch (set in VZ Editor)
            {
                const int c = clampi(value, -59, 59);
                v[6 + 2 * m] = static_cast<uint8_t>((c >= 0 ? 0x80u : 0u) | static_cast<uint32_t>(c < 0 ? -c : c));
            }
            break;
        default:
            if (!isFixed(v, m))
                v[5 + 2 * m] = static_cast<uint8_t>((v[5 + 2 * m] & 3u) | (static_cast<uint32_t>(clampi(value, 0, 63)) << 2));
            break;
        }
        return std::memcmp(before, v, kVoiceLen) != 0;
    }
    switch (id)
    {
    case kParamLevel: v[174] = static_cast<uint8_t>(99 - clampi(value, 0, 99)); break;
    case kParamOctave: {
        const int o = clampi(value, -2, 2);
        v[314] = static_cast<uint8_t>((v[314] & 0x1Fu) | (o >= 0 ? 0x80u : 0u) | (static_cast<uint32_t>(o < 0 ? -o : o) << 5));
        break;
    }
    case kParamPitchDepth: v[183] = static_cast<uint8_t>((v[183] & 0xC0u) | static_cast<uint32_t>(63 - clampi(value, 0, 63))); break;
    case kParamLineA: case kParamLineB: case kParamLineC: case kParamLineD: {
        uint8_t& b = v[1 + id - kParamLineA];
        b = static_cast<uint8_t>((b & 0x3Fu) | (static_cast<uint32_t>(clampi(value, 0, 2)) << 6));
        break;
    }
    case kParamExtAb: case kParamExtBc: case kParamExtCd: {
        const uint32_t bit = 1u << (id - kParamExtAb);
        v[0] = static_cast<uint8_t>(value > 0.5f ? (v[0] | bit) : (v[0] & ~bit));
        break;
    }
    case kParamVibWave: v[314] = static_cast<uint8_t>((v[314] & ~3u) | static_cast<uint32_t>(clampi(value, 0, 3))); break;
    case kParamVibDepth: v[315] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    case kParamVibRate: v[316] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    case kParamVibDelay: v[317] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    case kParamTremWave: v[318] = static_cast<uint8_t>((v[318] & ~3u) | static_cast<uint32_t>(clampi(value, 0, 3))); break;
    case kParamTremDepth: v[319] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    case kParamTremRate: v[320] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    case kParamTremDelay: v[321] = static_cast<uint8_t>(rateIn(static_cast<uint32_t>(clampi(value, 0, 99)))); break;
    default: break;
    }
    return std::memcmp(before, v, kVoiceLen) != 0;
}

static constexpr uint32_t kNumInputs = kParamNotes;   // the controls; the outputs follow
static constexpr uint32_t kOpLen = 100;                // an operation (docs/VZ1-DATA.md): a combination's data

// A control that is a field of the voice (the others: bend range, the mode and its parts, the Edit pages, which say
// what to edit, and after touch)
static inline bool inVoice(const uint32_t id)
{
    return id >= kParamLevel && id <= kParamTremDelay && id != kParamBend && !(id >= kParamEditTarget && id <= kParamEdit4);
}

// The `layout` output: line modes (2 bits each), EXT PHASE (3 bits), modules on (8 bits) — SPEC.md
static inline uint32_t layout(const uint8_t* v)
{
    uint32_t x = 0;
    for (uint32_t l = 0; l < 4; ++l)
    {
        const uint32_t mode = v[1 + l] >> 6;
        x |= (mode > 2 ? 0u : mode) << (2 * l);
    }
    x |= (v[0] & 7u) << 8;
    for (uint32_t m = 0; m < 8; ++m)
        if (!(v[175 + m] & 0x80u))
            x |= 1u << (11 + m);
    return x;
}

// The `name_N` outputs: 3 characters of the voice name each, 7 bits a character, the first in the top bits
static inline uint32_t namePart(const uint8_t* v, const uint32_t part)
{
    uint32_t x = 0;
    for (uint32_t i = 0; i < 3; ++i)
    {
        const uint8_t c = v[322 + 3 * part + i];
        x = x << 7 | (c >= 32 && c < 127 ? c : 32u);
    }
    return x;
}

// A VZ-1 dump of one voice (Tone Data 1, type 00, 336 bytes) or one operation (Operation Data 1, type 01, 100
// bytes): F0 44 03 00 7n <type> II <the bytes as nibbles, high first> CS F7 (any channel and area).
// Returns true and fills out (len bytes) when the message is one and its checksum is right.
static inline bool parseDump(const uint8_t* d, const uint32_t n, const uint8_t type, const uint32_t len, uint8_t* out)
{
    if (n != 7 + 2 * len + 2 || d[0] != 0xF0 || d[1] != 0x44 || d[2] != 0x03 || d[3] != 0x00 ||
        (d[4] & 0xF0u) != 0x70u || d[5] != type || d[n - 1] != 0xF7)
        return false;
    uint32_t sum = 0;
    for (uint32_t i = 0; i < len; ++i)
    {
        const uint8_t hi = d[7 + 2 * i], lo = d[8 + 2 * i];
        if ((hi | lo) & 0xF0u)
            return false;
        out[i] = static_cast<uint8_t>(hi << 4 | lo);
        sum += out[i];
    }
    return ((sum + d[7 + 2 * len]) & 0x7Fu) == 0;
}
static inline bool parseVoiceDump(const uint8_t* d, const uint32_t n, uint8_t* out) { return parseDump(d, n, 0x00, kVoiceLen, out); }
static inline bool parseOpDump(const uint8_t* d, const uint32_t n, uint8_t* out) { return parseDump(d, n, 0x01, kOpLen, out); }

// An operation as the VZ-1 initializes one (firmware/src/vz_store.h op_init, sd_init): KEY ASSIGN 1+2, split C4,
// patch k the memory's voice k, level 99, velocity split all
static inline void opInit(uint8_t* o)
{
    static const uint8_t pts[12] = {60, 52, 68, 84, 48, 72, 36, 48, 60, 72, 84, 96};
    std::memset(o, 0, kOpLen);
    std::memcpy(o + 1, "INIT OPERATE", 12);
    std::memcpy(o + 16, pts, 12);
    for (uint32_t k = 0; k < 4; ++k)
    {
        uint8_t* sd = o + 28 + 18 * k;
        sd[0] = static_cast<uint8_t>(k);
        sd[1] = 0x10;
        sd[3] = 0x80 | 2u;
        sd[4] = sd[6] = sd[8] = sd[10] = 0x80;
        sd[12] = 99;
        sd[14] = 0x80;
        sd[15] = 1;
        sd[16] = 127;
    }
}

static inline void toHex(const uint8_t* v, char* hex, const uint32_t len = kVoiceLen)  // 2 * len + 1 chars
{
    static const char digits[] = "0123456789abcdef";
    for (uint32_t i = 0; i < len; ++i)
    {
        hex[2 * i] = digits[v[i] >> 4];
        hex[2 * i + 1] = digits[v[i] & 15u];
    }
    hex[2 * len] = '\0';
}

static inline bool fromHex(const char* hex, uint8_t* v, const uint32_t len = kVoiceLen)
{
    auto nib = [](const char c) -> int {
        return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    };
    if (hex == nullptr || std::strlen(hex) != 2 * len)
        return false;
    for (uint32_t i = 0; i < len; ++i)
    {
        const int hi = nib(hex[2 * i]), lo = nib(hex[2 * i + 1]);
        if (hi < 0 || lo < 0)
            return false;
        v[i] = static_cast<uint8_t>(hi << 4 | lo);
    }
    return true;
}

}  // namespace vzv

END_NAMESPACE_DISTRHO
