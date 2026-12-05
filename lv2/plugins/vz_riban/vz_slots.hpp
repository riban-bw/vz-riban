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

struct VZSlotApi {
    void (*reset)(void);
    void (*load)(const uint8_t* voice);       // 336 bytes, decoded; sounding notes take it at once
    void (*noteOn)(uint32_t note, uint32_t vel);
    void (*noteOff)(uint32_t note);
    void (*sustain)(int on);
    void (*bend)(int32_t q12);                // semitones, Q12
    // the controllers' modulation (after touch), as the firmware's part_update: pitch (Q12 semitones), vibrato and
    // tremolo depth and rate (added, the engine's units), DCA ENV BIAS (Q8 attenuation units)
    void (*mod)(int32_t pitchQ12, int32_t vibDepth, int32_t vibRate, int32_t tremDepth, int32_t tremRate, int32_t biasQ8);
    void (*allOff)(void);
    uint32_t (*active)(void);                 // notes sounding
    void (*levels)(float* lvl);               // 8: each module's envelope now (the loudest note's), 0..1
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
