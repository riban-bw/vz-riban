/*
 * VZ-riban - the firmware's engine (firmware/src/vz_engine.h), once per plugin instance.
 *
 * The engine keeps its state in file-level variables: right on the FM-1, but two plugin instances in one host
 * process would share them. So the engine is compiled kVZSlots times, each copy in its own namespace with its own
 * state (the tables in vz_tables.h are shared), and each instance claims a free copy (lock-free, at instantiation).
 * The engine's code is used as it is: the sound is the FM-1's, bit for bit, at 44.1 kHz.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <cstring>

#include "vz_tables.h"

// The parts of the mode (vz_slot.inc): NORMAL 1, COMBINATION / OPERATION MEMORY 4, MULTI CHANNEL 8. A MIDI channel
// is 0..15; a part on kVZAnyChannel plays them all.
static constexpr uint32_t kVZAnyChannel = 16;

struct VZSlotApi {
    void (*reset)(void);                      // NORMAL: part 1 on every channel, 16 notes
    void (*load)(const uint8_t* voice);       // part 1's voice: 336 bytes, decoded; sounding notes take it at once
    void (*loadPart)(uint32_t part, const uint8_t* voice);
    void (*layout)(uint32_t parts, const uint8_t* split);   // how many parts play; the split points (4)
    void (*part)(uint32_t part, uint32_t on, uint32_t ch, uint32_t poly, uint32_t zone, int32_t levelQ15,
                 int32_t pitchQ12, uint32_t velMin, uint32_t velMax);   // zone: vz1.c's Z_ALL .. Z_OFF
    void (*noteOn)(uint32_t ch, uint32_t note, uint32_t vel);
    void (*noteOff)(uint32_t ch, uint32_t note);
    void (*sustain)(uint32_t ch, int on);
    void (*bend)(uint32_t ch, int32_t q12);   // semitones, Q12
    // the controllers' modulation (after touch: every part), as the firmware's part_update: pitch (Q12 semitones), vibrato and
    // tremolo depth and rate (added, the engine's units), DCA ENV BIAS (Q8 attenuation units)
    void (*mod)(int32_t pitchQ12, int32_t vibDepth, int32_t vibRate, int32_t tremDepth, int32_t tremRate, int32_t biasQ8);
    void (*allOff)(void);
    uint32_t (*active)(void);                 // notes sounding
    void (*levels)(float* lvl);               // 8: part 1's modules' envelopes now (the loudest note's), 0..1
    void (*envPos)(uint32_t target, uint32_t* pos);   // 8: where part 1's notes are in an envelope (0..7 a module's,
                                                      //   8 the pitch's), two voices each (vz_slot.inc slot_env_pos)
    void (*render)(float* out);               // VZ_BLOCK frames, mono, -1..1
};

namespace vz_slot0 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot1 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot2 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot3 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot4 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot5 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot6 {
#include "vz_engine.h"
#include "vz_slot.inc"
}
#undef VZ_ENGINE_H
namespace vz_slot7 {
#include "vz_engine.h"
#include "vz_slot.inc"
}

static constexpr uint32_t kVZSlots = 8;   // instances per host process (zynthian: one per jalv process)

static const VZSlotApi* const kVZSlotApi[kVZSlots] = {&vz_slot0::api, &vz_slot1::api, &vz_slot2::api, &vz_slot3::api,
                                                       &vz_slot4::api, &vz_slot5::api, &vz_slot6::api, &vz_slot7::api};
static std::atomic<bool> gVZSlotUsed[kVZSlots];

// A free slot, or -1 when all are taken (the instance is then silent)
static inline int vzSlotClaim()
{
    for (uint32_t i = 0; i < kVZSlots; ++i)
    {
        bool expected = false;
        if (gVZSlotUsed[i].compare_exchange_strong(expected, true))
        {
            kVZSlotApi[i]->reset();
            return static_cast<int>(i);
        }
    }
    return -1;
}

static inline void vzSlotRelease(const int slot)
{
    if (slot >= 0)
        gVZSlotUsed[slot].store(false);
}
