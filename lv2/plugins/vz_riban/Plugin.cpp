/*
 * VZ-riban - DSP: the VZ-riban firmware's engine (firmware/src/vz_engine.h) playing one VZ voice from MIDI.
 *
 * - The voice (336 bytes, docs/VZ1-DATA.md) is the plugin's state ("voice"). The controls edit its fields
 *   (vz_voice.hpp); a voice dump (SysEx Tone Data 1, as VZ Editor sends it) replaces it whole.
 * - The engine runs at 44.1 kHz as on the FM-1, in blocks of VZ_BLOCK frames; Resampler.hpp converts to the host's
 *   rate. MIDI events take effect at the block they fall in.
 * - The module editor (vz_edit.hpp): Module selects M1..M8 or PITCH; the knobs of the Module, Detune, Envelope,
 *   Env, Key follow, Velocity and Rate key follow pages edit it. Each follows zynthian's dynamic range convention:
 *   <sym>_val / _min / _max (outputs) say its value and range for the module selected, <sym>_set (an input the host
 *   fires, then rests at -1000) sets it, and <sym> itself is a nudge (+1 / -1) for a host that can't use the rest.
 * - The mode (the Mode page), as the VZ-1's (firmware/src/vz1.c perf_setup, note_on):
 *   NORMAL: the voice on every channel, 16 notes.
 *   COMBINATION: the operation (the plugin's second state, "operation": key assign, split points, 4 patches with
 *     their voices, levels, pitch, velocity split), patch 1 playing the plugin's voice (so the controls, the
 *     presets and a voice dump edit it), patches 2..4 voices of the memories.
 *   OPERATION MEMORY: the operation as it is (an Operation Data dump from a VZ-1 or VZ Editor plays as written):
 *     the 4 patches all voices of the memories.
 *   MULTI CHANNEL: parts 1..8 on their MIDI channels, each with its polyphony and level; part 1 the plugin's voice.
 *   The parts share the 16 voices. The Part pages set the parts (2..4: the operation's patches too).
 * - The outputs (notes, the modules' envelope levels) are what the widget and the GUI draw, not audio: they are
 *   updated kMeterHz times a second, the levels in kMeterStepDb steps, so a host forwards a change (and a GUI
 *   redraws) a few times a second, not at every period with every wobble of a tremolo.
 * - Idle (no note sounding, the resampler's window silent, no MIDI): the engine still runs (its shared LFOs keep
 *   their phase, as the FM-1's do) but the resampler's filter is skipped: the output is zeros.
 * - Threads: run() (and DPF's setParameterValue before it) on the audio thread own the voice. setState() comes
 *   from the host's thread: it leaves the voice in fPending for run() to take; getState() reads the copy run()
 *   publishes (fShown, under a sequence count). No locks, no allocation in run().
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#include "DistrhoPlugin.hpp"
#include "ParamDefs.hpp"
#include "vz_voice.hpp"
#include "vz_edit.hpp"
#include "vz_slots.hpp"
#include "Resampler.hpp"

#include "vz_bank_init.h"   // firmware/gen: VZ_BANK_INIT_VOICE[0] is the INIT voice (the controls' defaults)
#include "vz_bank_preset.h" // the memories the parts' voices come from: VZ-riban-1 (1A-1 .. 1H-8, the VZ-1's INTERNAL)
#include "vz_bank_card.h"   //   and VZ-riban-2 (2A-1 .. 2H-8, its CARD), as the presets

#include <atomic>
#include <cmath>
#include <cstring>

START_NAMESPACE_DISTRHO

static constexpr double kEngineRate = 44100.0;
static constexpr double kMeterHz = 15.0;        // the outputs' update rate
static constexpr int kMeterStepDb = 3;          // the levels' step
static constexpr int kMeterSteps = 16;          // steps down to -48 dB: lower is 0

class VZRibanPlugin : public Plugin
{
public:
    VZRibanPlugin()
        : Plugin(kParamCount, 0, 2)  // parameters, programs, states (the voice, the operation)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kParams[i].def;
        std::memcpy(fVoice, VZ_BANK_INIT_VOICE[0], kVoiceLen);
        std::memcpy(fShown, fVoice, kVoiceLen);
        vzv::opInit(fOp);
        fOpHandoff.show(fOp);
        fSlot = vzSlotClaim();
        fEngine = fSlot >= 0 ? kVZSlotApi[fSlot] : nullptr;
        loadVoice();
        applyMode(true);
        for (int k = 0; k <= kMeterSteps; ++k)
            fMeterLevel[k] = std::pow(10.0f, -static_cast<float>(k * kMeterStepDb) / 20.0f);
        sampleRateChanged(getSampleRate());
    }

    ~VZRibanPlugin() override
    {
        vzSlotRelease(fSlot);
    }

protected:
    // ----------------------------------------------------------------------------------------------------------------
    // Information

    const char* getLabel() const override { return "vz_riban"; }
    const char* getDescription() const override { return "A Casio VZ-1 / VZ-10M compatible iPD voice synthesizer"; }
    const char* getMaker() const override { return "riban"; }
    const char* getHomePage() const override { return "https://github.com/riban-bw/VZ-riban"; }
    const char* getLicense() const override { return "GPL-3.0-only"; }
    uint32_t getVersion() const override { return d_version(0, 2, 0); }   // the release it ships in (tag v0.2)

    // ----------------------------------------------------------------------------------------------------------------
    // Ports, parameters and groups (from ParamDefs.hpp)

    void initPortGroup(const uint32_t groupId, PortGroup& portGroup) override
    {
        if (groupId < kGroupCount)
        {
            portGroup.name = kGroups[groupId].name;
            portGroup.symbol = kGroups[groupId].symbol;
        }
    }

    void initParameter(const uint32_t index, Parameter& parameter) override
    {
        if (index >= kParamCount)
            return;
        const ParamDef& p(kParams[index]);
        if (p.designation != kParameterDesignationNull)
            parameter.initDesignation(p.designation);
        parameter.hints = p.hints;
        parameter.name = p.name;
        parameter.symbol = p.symbol;
        parameter.unit = p.unit;
        parameter.ranges.min = p.min;
        parameter.ranges.max = p.max;
        parameter.ranges.def = p.def;
        parameter.groupId = p.group >= 0 ? static_cast<uint32_t>(p.group) : kPortGroupNone;
        if (p.enumCount > 0)
        {
            ParameterEnumerationValue* const values = new ParameterEnumerationValue[p.enumCount];
            for (uint32_t i = 0; i < p.enumCount; ++i)
            {
                values[i].label = p.enumLabels[i];
                values[i].value = p.min + i;
            }
            parameter.enumValues.count = p.enumCount;
            parameter.enumValues.restrictedMode = true;
            parameter.enumValues.values = values;
        }
    }

    float getParameterValue(const uint32_t index) const override
    {
        return index < kParamCount ? fValues[index] : 0.0f;
    }

    // The host changed a control (audio thread, before run()): it edits that field of the voice
    void setParameterValue(const uint32_t index, const float value) override
    {
        if (index >= kParamCount || (kParams[index].hints & kParameterIsOutput) != 0)
            return;
        fValues[index] = value;
        if (index == kParamBend)
            applyBend();
        else if (index >= kParamAtSens && index <= kParamAtBias)
            applyMod();
        else if (index == kParamModule)
            publishEdit();
        else if (vze::knobOf(index) >= 0)
        {
            const uint32_t k = static_cast<uint32_t>(vze::knobOf(index));
            if (index >= kParamModLevelSet)
            {
                if (value > -999.5f)                  // (-1000: the rest)
                    editSet(k, static_cast<int32_t>(std::lround(value)));
            }
            else if (value > 0.5f || value < -0.5f)   // a nudge: +1 / -1 steps the field (0: the rest)
                editSet(k, static_cast<int32_t>(fValues[vze::valOut(k)]) + (value > 0.0f ? 1 : -1));
        }
        else if (index <= kParamSplit34 || (index >= kParamP1Ch && index <= kParamP8Level))
            modeSet(index, value);
        else if (vzv::set(fVoice, index, value))
            fVoiceChanged = true;
    }

    // ----------------------------------------------------------------------------------------------------------------
    // State: the whole voice, as 672 hex digits

    void initState(const uint32_t index, State& state) override
    {
        if (index == 1)
        {
            uint8_t o[vzv::kOpLen];
            char hex[2 * vzv::kOpLen + 1];
            vzv::opInit(o);
            vzv::toHex(o, hex, vzv::kOpLen);
            state.key = "operation";
            state.label = "Operation";
            state.description = "The combination: a VZ operation (100 bytes as hex, docs/VZ1-DATA.md)";
            state.defaultValue = hex;
            state.hints = kStateIsHostReadable | kStateIsOnlyForDSP;   // its key: urn:riban:vz-riban#operation
            return;
        }
        if (index != 0)
            return;
        char hex[2 * kVoiceLen + 1];
        vzv::toHex(VZ_BANK_INIT_VOICE[0], hex);
        state.key = "voice";
        state.label = "Voice";
        state.description = "The VZ voice (336 bytes as hex, docs/VZ1-DATA.md)";
        state.defaultValue = hex;
        state.hints = kStateIsHostReadable | kStateIsOnlyForDSP;   // its key: urn:riban:vz-riban#voice
    }

    void setState(const char* const key, const char* const value) override
    {
        if (std::strcmp(key, "operation") == 0)
        {
            uint8_t o[vzv::kOpLen];
            if (vzv::fromHex(value, o, vzv::kOpLen) && fOpHandoff.give(o) && !fActive)
                takePending();   // not running: apply it now
            return;
        }
        if (std::strcmp(key, "voice") != 0)
            return;
        uint8_t v[kVoiceLen];
        if (!vzv::fromHex(value, v))
            return;
        // 0 free, 1 being written, 2 ready for run(), 3 being read by run()
        for (int tries = 0; tries < 100000; ++tries)
        {
            int expected = 0;
            if (fPendingState.compare_exchange_weak(expected, 1))
                break;
            expected = 2;
            if (fPendingState.compare_exchange_weak(expected, 1))
                break;
        }
        if (fPendingState.load() != 1)
            return;
        std::memcpy(fPending, v, kVoiceLen);
        fPendingState.store(2);
        if (!fActive)
            takePending();   // not running: apply it now (no run() to race with)
    }

    String getState(const char* const key) const override
    {
        if (std::strcmp(key, "operation") == 0)
        {
            uint8_t o[vzv::kOpLen];
            char hex[2 * vzv::kOpLen + 1];
            fOpHandoff.read(o);
            vzv::toHex(o, hex, vzv::kOpLen);
            return String(hex);
        }
        if (std::strcmp(key, "voice") != 0)
            return String();
        uint8_t v[kVoiceLen];
        for (;;)
        {
            const uint32_t s1 = fShownSeq.load(std::memory_order_acquire);
            if (s1 & 1u)
                continue;
            std::memcpy(v, fShown, kVoiceLen);
            std::atomic_thread_fence(std::memory_order_acquire);
            if (fShownSeq.load(std::memory_order_relaxed) == s1)
                break;
        }
        char hex[2 * kVoiceLen + 1];
        vzv::toHex(v, hex);
        return String(hex);
    }

    // ----------------------------------------------------------------------------------------------------------------
    // Processing

    void sampleRateChanged(const double sampleRate) override
    {
        fResampler.setRates(kEngineRate, sampleRate);
        fMeterPeriod = static_cast<uint32_t>(sampleRate / kMeterHz);
    }

    void activate() override
    {
        fResampler.reset();
        fBlockPos = VZ_BLOCK;
        fZeroRun = 0;
        fMeterCount = fMeterPeriod;   // the first run publishes the outputs
        if (fEngine != nullptr)
            fEngine->allOff();
        fAt = 0;
        applyMod();
        for (uint32_t c = 0; c < 16; ++c)
            fBendNorm[c] = 0.0f;
        applyBend();
        fActive = true;
    }

    void deactivate() override
    {
        fActive = false;
    }

    void run(const float**, float** const outputs, const uint32_t frames, const MidiEvent* const midiEvents,
             const uint32_t midiEventCount) override
    {
        float* const out = outputs[0];
        if (fEngine == nullptr)   // more instances in this process than engine slots
        {
            std::memset(out, 0, sizeof(float) * frames);
            return;
        }
        takePending();
        if (fVoiceChanged)
            loadVoice();

        auto engineSample = [this]() -> float {
            if (fBlockPos >= VZ_BLOCK)
            {
                fEngine->render(fBlock);
                fBlockPos = 0;
            }
            const float x = fBlock[fBlockPos++];
            fZeroRun = x == 0.0f ? fZeroRun + 1 : 0;
            return x;
        };

        if (midiEventCount == 0 && fZeroRun >= Resampler::kWindow && fEngine->active() == 0)
        {
            // idle: the engine runs on (its LFOs), the filter's window holds only zeros, so the output is zeros
            fResampler.skip(frames, engineSample);
            std::memset(out, 0, sizeof(float) * frames);
        }
        else
        {
            uint32_t ev = 0;
            for (uint32_t i = 0; i < frames; ++i)
            {
                while (ev < midiEventCount && midiEvents[ev].frame <= i)
                    midi(midiEvents[ev++]);
                out[i] = fResampler.next(engineSample);
            }
            while (ev < midiEventCount)
                midi(midiEvents[ev++]);
        }

        // outputs: what the widget and the GUI draw, kMeterHz times a second
        fMeterCount += frames;
        if (fMeterCount >= fMeterPeriod)
        {
            fMeterCount = 0;
            publishMeters();
        }
    }

private:
    // the outputs: notes sounding, each module's envelope level in kMeterStepDb steps (exact powers, so a level
    // that moves within a step does not change the port), and where the notes are in the edited module's envelope
    void publishMeters()
    {
        float lvl[8];
        fEngine->levels(lvl);
        for (uint32_t m = 0; m < 8; ++m)
        {
            float q = 0.0f;
            if (lvl[m] > 0.0f)
            {
                const int k = static_cast<int>(std::lround(-20.0f * std::log10(lvl[m]) / kMeterStepDb));
                q = k <= 0 ? 1.0f : k > kMeterSteps ? 0.0f : fMeterLevel[k];
            }
            fValues[kParamM1Env + m] = q;
        }
        fValues[kParamNotes] = static_cast<float>(fEngine->active());
        // the graphs' playheads: every note's place in the envelope of the module the editor shows, two notes a port
        // (< 2^24: exact), and that module (so a GUI does not draw them on another's envelope)
        const uint32_t target = static_cast<uint32_t>(fValues[kParamModule]);
        uint32_t pos[8];
        fEngine->envPos(target, pos);
        fValues[kParamEnvTarget] = static_cast<float>(target);
        for (uint32_t k = 0; k < 8; ++k)
            fValues[kParamEnvPos1 + k] = static_cast<float>(pos[k]);
    }

    void midi(const MidiEvent& e)
    {
        const uint8_t* const d = e.size > MidiEvent::kDataSize ? e.dataExt : e.data;
        if (d == nullptr || e.size == 0)
            return;
        if (d[0] == 0xF0)
        {
            uint8_t v[kVoiceLen];
            if (vzv::parseVoiceDump(d, e.size, v))
            {
                std::memcpy(fVoice, v, kVoiceLen);
                loadVoice();   // now: a note right after it plays it
                syncParams();
            }
            else if (vzv::parseOpDump(d, e.size, v))
                takeOp(v);
            return;
        }
        const uint8_t status = d[0] & 0xF0, ch = d[0] & 0x0F;
        switch (status)
        {
        case 0x90:
            if (e.size >= 3)
                fEngine->noteOn(ch, d[1] & 0x7F, d[2] & 0x7F);
            break;
        case 0x80:
            if (e.size >= 3)
                fEngine->noteOff(ch, d[1] & 0x7F);
            break;
        case 0xB0:
            if (e.size < 3)
                break;
            switch (d[1])
            {
            case 64: fEngine->sustain(ch, d[2] >= 64); break;
            case 120: case 123: fEngine->allOff(); break;
            case 121: fBendNorm[ch] = 0.0f; applyBend(ch); fAt = 0; applyMod(); fEngine->sustain(ch, 0); break;
            default: break;
            }
            break;
        case 0xD0:   // channel after touch (pressure)
            if (e.size >= 2)
            {
                fAt = d[1] & 0x7F;
                applyMod();
            }
            break;
        case 0xE0:
            if (e.size >= 3)
            {
                const int raw = (d[1] & 0x7F) | ((d[2] & 0x7F) << 7);
                fBendNorm[ch] = static_cast<float>(raw - 8192) / 8192.0f;
                applyBend(ch);
            }
            break;
        default:
            break;
        }
    }

    void applyBend(const uint32_t ch)
    {
        if (fEngine != nullptr)
            fEngine->bend(ch, static_cast<int32_t>(fBendNorm[ch] * fValues[kParamBend] * 4096.0f));
    }

    void applyBend()
    {
        for (uint32_t c = 0; c < 16; ++c)
            applyBend(c);
    }

    // ---- the mode
    // The key assigns (operation byte 0): where patches 1..4 play, and whether they are layered (vz1.c KA[])
    enum Zone : uint8_t { kAll, kLo, kHi, kS1, kS2, kS3, kS4, kOff };
    struct KeyAssign { uint8_t zone[4], layered; };
    static const KeyAssign& keyAssign(const uint8_t o0)
    {
        static const KeyAssign KA[9] = {
            {{kAll, kAll, kOff, kOff}, 1}, {{kLo, kHi, kOff, kOff}, 0}, {{kAll, kAll, kAll, kAll}, 1},
            {{kLo, kLo, kHi, kHi}, 1},     {{kLo, kOff, kHi, kOff}, 0}, {{kLo, kOff, kHi, kHi}, 1},
            {{kLo, kLo, kHi, kOff}, 1},    {{kLo, kLo, kLo, kHi}, 1},   {{kS1, kS2, kS3, kS4}, 0},
        };
        return KA[o0 <= 8 ? o0 : 0];
    }

    // a voice of the memories: 0..63 VZ-riban-1, 64..127 VZ-riban-2 (an operation's byte: bit 6 the second)
    static const uint8_t* memoryVoice(const uint32_t n)
    {
        return n & 64u ? VZ_BANK_CARD_VOICE[n & 63u] : VZ_BANK_PRESET_VOICE[n & 63u];
    }
    static uint8_t opVoice(const uint32_t n) { return static_cast<uint8_t>((n & 64u ? 0x40u : 0u) | (n & 63u)); }
    uint8_t* sd(const uint32_t k) { return fOp + 28 + 18 * k; }   // patch k's sound data in the operation

    // A Mode or Part control: the operation's field it is, then the engine's parts
    void modeSet(const uint32_t index, const float value)
    {
        const int x = static_cast<int>(std::lround(value));
        bool restart = index == kParamMode || index == kParamKeyAssign, opChanged = true;
        if (index == kParamKeyAssign) fOp[0] = static_cast<uint8_t>(x < 0 ? 0 : x > 8 ? 8 : x);
        else if (index == kParamSplit) fOp[16] = static_cast<uint8_t>(x);
        else if (index >= kParamSplit12 && index <= kParamSplit34) fOp[17 + index - kParamSplit12] = static_cast<uint8_t>(x);
        else if (index == kParamP2Voice || index == kParamP3Voice || index == kParamP4Voice)
        {
            sd(index == kParamP2Voice ? 1 : index == kParamP3Voice ? 2 : 3)[0] = opVoice(static_cast<uint32_t>(x));
            restart = true;   // (as the panel: a new voice silences the parts)
        }
        else if (index == kParamP1Level || index == kParamP2Level || index == kParamP3Level || index == kParamP4Level)
            sd(index == kParamP1Level ? 0 : index == kParamP2Level ? 1 : index == kParamP3Level ? 2 : 3)[12] =
                static_cast<uint8_t>(x < 0 ? 0 : x > 99 ? 99 : x);
        else
        {
            opChanged = false;   // the mode, a part's MIDI channel, poly, voice 5..8: not in the operation
            restart = restart || index == kParamP5Voice || index == kParamP6Voice || index == kParamP7Voice ||
                      index == kParamP8Voice;
        }
        if (opChanged)
            fOpHandoff.show(fOp);
        applyMode(restart);
    }

    // An operation (a state restore, a SysEx dump): the Mode and Part controls show it
    void takeOp(const uint8_t* o)
    {
        std::memcpy(fOp, o, vzv::kOpLen);
        if (fOp[0] > 8)
            fOp[0] = 0;
        fOpHandoff.show(fOp);
        fValues[kParamKeyAssign] = fOp[0];
        fValues[kParamSplit] = fOp[16];
        for (uint32_t i = 0; i < 3; ++i)
            fValues[kParamSplit12 + i] = fOp[17 + i];
        static const uint32_t voiceParam[4] = {0, kParamP2Voice, kParamP3Voice, kParamP4Voice};
        static const uint32_t levelParam[4] = {kParamP1Level, kParamP2Level, kParamP3Level, kParamP4Level};
        for (uint32_t k = 0; k < 4; ++k)
        {
            if (k)
                fValues[voiceParam[k]] = static_cast<float>((sd(k)[0] & 0x40u ? 64u : 0u) | (sd(k)[0] & 63u));
            fValues[levelParam[k]] = sd(k)[12] > 99 ? 99.0f : sd(k)[12];
        }
        applyMode(true);
    }

    // a part plays voice src: -1 the plugin's voice, else a voice of the memories (decoded only when it changes)
    void partVoice(const uint32_t k, const int src)
    {
        if (fPartSrc[k] == src)
            return;
        fPartSrc[k] = src;
        fEngine->loadPart(k, src < 0 ? fVoice : memoryVoice(static_cast<uint32_t>(src)));
    }

    // The engine's parts from the mode, the operation and the Part controls (vz1.c perf_setup)
    void applyMode(const bool restart)
    {
        if (fEngine == nullptr)
            return;
        if (restart)
            fEngine->allOff();
        const uint32_t mode = static_cast<uint32_t>(fValues[kParamMode]);
        static const uint32_t voiceParam[8] = {0, kParamP2Voice, kParamP3Voice, kParamP4Voice,
                                               kParamP5Voice, kParamP6Voice, kParamP7Voice, kParamP8Voice};
        if (mode == 1 || mode == 2)   // COMBINATION, OPERATION MEMORY
        {
            const KeyAssign& ka = keyAssign(fOp[0]);
            fEngine->layout(4, fOp + 16);
            for (uint32_t k = 0; k < 4; ++k)
            {
                const uint8_t* s = sd(k);
                partVoice(k, k == 0 && mode == 1 ? -1 : static_cast<int>((s[0] & 0x40u ? 64u : 0u) | (s[0] & 63u)));
                int32_t pitch = (s[14] & 0x7F) * 4096 + (s[13] >> 2) * 64;   // COMBINATION PITCH (MENU 2-08)
                if (!(s[14] & 0x80u))
                    pitch = -pitch;
                fEngine->part(k, ka.zone[k] != kOff, kVZAnyChannel, 16, ka.zone[k], (s[12] > 99 ? 99 : s[12]) * 331,
                              pitch, ka.layered ? s[15] : 1, ka.layered ? s[16] : 127);
            }
        }
        else if (mode == 3)           // MULTI CHANNEL
        {
            fEngine->layout(8, fOp + 16);
            for (uint32_t k = 0; k < 8; ++k)
            {
                const uint32_t level = k ? voiceParam[k] + 3 : kParamP1Level;   // a Part page: voice, ch, poly, level
                const uint32_t ch = level - 2, poly = level - 1;
                partVoice(k, k ? static_cast<int>(fValues[voiceParam[k]]) : -1);
                fEngine->part(k, fValues[poly] > 0.5f, static_cast<uint32_t>(fValues[ch]) - 1,
                              static_cast<uint32_t>(fValues[poly]), kAll, static_cast<int32_t>(fValues[level]) * 331, 0, 1, 127);
            }
        }
        else                          // NORMAL
        {
            fEngine->layout(1, fOp + 16);
            partVoice(0, -1);
            fEngine->part(0, 1, kVZAnyChannel, 16, kAll, 32767, 0, 1, 127);
        }
        applyBend();
    }

    // After touch -> the engine's modulation, as the firmware's part_update (MENU 2-03 AFTER TOUCH): the pressure
    // times the sensitivity (-99..99) acts on the destinations switched on
    void applyMod()
    {
        if (fEngine == nullptr)
            return;
        const int32_t sens = static_cast<int32_t>(fValues[kParamAtSens]);
        int32_t amt = fAt * (sens < 0 ? -sens : sens);   // 0..12573
        if (sens < 0)
            amt = -amt;
        const int32_t mag = amt < 0 ? -amt : amt;
        const int pitch = static_cast<int>(fValues[kParamAtPitch]);
        auto on = [this](const uint32_t p) { return fValues[p] >= 0.5f; };
        fEngine->mod(pitch == 1 ? -mag * 4 : pitch == 2 ? mag * 4 : 0,   // PITCH- / PITCH+: up to ~12 semitones
                     on(kParamAtVibDepth) ? amt / 99 : 0, on(kParamAtVibRate) ? amt / 99 : 0,
                     on(kParamAtTremDepth) ? amt / 99 : 0, on(kParamAtTremRate) ? amt / 99 : 0,
                     on(kParamAtBias) ? amt : 0);
    }

    // ---- the module editor
    uint32_t target() const { return static_cast<uint32_t>(fValues[kParamModule]); }

    void editSet(const uint32_t k, const int32_t x)
    {
        if (vze::set(fVoice, vze::kDyn[k], target(), x))
            loadVoice();   // (now: the outputs show the new value; the sound takes it at once)
    }

    // <sym>_val / _min / _max: each knob's value and range for the module selected (min == max: nothing)
    void publishEdit()
    {
        for (uint32_t k = 0; k < vze::kDynCount; ++k)
        {
            int32_t lo, hi;
            vze::range(fVoice, vze::kDyn[k], target(), lo, hi);
            float* const out = &fValues[vze::valOut(k)];
            out[0] = static_cast<float>(lo == hi ? 0 : vze::get(fVoice, vze::kDyn[k], target()));
            out[1] = static_cast<float>(lo);
            out[2] = static_cast<float>(hi);
        }
    }

    void takePending()
    {
        uint8_t o[vzv::kOpLen];
        if (fOpHandoff.take(o))
            takeOp(o);
        int expected = 2;
        if (!fPendingState.compare_exchange_strong(expected, 3))
            return;
        std::memcpy(fVoice, fPending, kVoiceLen);
        fPendingState.store(0);
        loadVoice();
        syncParams();
    }

    // A whole new voice: the controls show its values (the host reads them back with getParameterValue)
    void syncParams()
    {
        for (uint32_t i = 0; i < vzv::kNumInputs; ++i)
            if (vzv::inVoice(i))
                fValues[i] = vzv::get(fVoice, i);
    }

    // The voice changed: the parts playing it take it, and getState() sees it
    void loadVoice()
    {
        fVoiceChanged = false;
        if (fEngine != nullptr)
            for (uint32_t k = 0; k < 8; ++k)
                if (fPartSrc[k] == -1)
                    fEngine->loadPart(k, fVoice);
        fValues[kParamLayout] = static_cast<float>(vzv::layout(fVoice));
        for (uint32_t i = 0; i < 4; ++i)
            fValues[kParamName1 + i] = static_cast<float>(vzv::namePart(fVoice, i));
        publishEdit();
        fShownSeq.fetch_add(1, std::memory_order_acq_rel);
        std::memcpy(fShown, fVoice, kVoiceLen);
        fShownSeq.fetch_add(1, std::memory_order_release);
    }

    float fValues[kParamCount];
    uint8_t fVoice[kVoiceLen];            // the voice: audio thread
    bool fVoiceChanged = false;
    uint8_t fPending[kVoiceLen];          // from setState()
    std::atomic<int> fPendingState{0};
    uint8_t fShown[kVoiceLen];            // for getState()
    std::atomic<uint32_t> fShownSeq{0};
    bool fActive = false;

    int fSlot = -1;
    const VZSlotApi* fEngine = nullptr;
    float fBlock[VZ_BLOCK] = {};
    uint32_t fBlockPos = VZ_BLOCK;
    Resampler fResampler;
    int32_t fAt = 0;                      // channel after touch, 0..127
    float fBendNorm[16] = {};             // each MIDI channel's pitch bend, -1..1
    uint8_t fOp[vzv::kOpLen];             // the operation (COMBINATION, OPERATION MEMORY): audio thread
    int fPartSrc[8] = {-1, -2, -2, -2, -2, -2, -2, -2};   // what each engine part has loaded (partVoice)

    // the operation's state: setState() hands one to run(); getState() reads the copy run() publishes
    struct OpHandoff
    {
        uint8_t pending[vzv::kOpLen], shown[vzv::kOpLen];
        std::atomic<int> state{0};        // 0 free, 1 being written, 2 ready, 3 being read
        std::atomic<uint32_t> seq{0};
        bool give(const uint8_t* o)       // host thread
        {
            for (int tries = 0; tries < 100000; ++tries)
            {
                int expected = 0;
                if (state.compare_exchange_weak(expected, 1))
                    break;
                expected = 2;
                if (state.compare_exchange_weak(expected, 1))
                    break;
            }
            if (state.load() != 1)
                return false;
            std::memcpy(pending, o, vzv::kOpLen);
            state.store(2);
            return true;
        }
        bool take(uint8_t* o)             // audio thread
        {
            int expected = 2;
            if (!state.compare_exchange_strong(expected, 3))
                return false;
            std::memcpy(o, pending, vzv::kOpLen);
            state.store(0);
            return true;
        }
        void show(const uint8_t* o)       // audio thread
        {
            seq.fetch_add(1, std::memory_order_acq_rel);
            std::memcpy(shown, o, vzv::kOpLen);
            seq.fetch_add(1, std::memory_order_release);
        }
        void read(uint8_t* o) const       // host thread
        {
            for (;;)
            {
                const uint32_t s1 = seq.load(std::memory_order_acquire);
                if (s1 & 1u)
                    continue;
                std::memcpy(o, shown, vzv::kOpLen);
                std::atomic_thread_fence(std::memory_order_acquire);
                if (seq.load(std::memory_order_relaxed) == s1)
                    break;
            }
        }
    } fOpHandoff;
    uint32_t fZeroRun = 0;                // engine samples in a row that were 0
    uint32_t fMeterPeriod = 3200, fMeterCount = 0;
    float fMeterLevel[kMeterSteps + 1];

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VZRibanPlugin)
};

Plugin* createPlugin()
{
    return new VZRibanPlugin();
}

END_NAMESPACE_DISTRHO
