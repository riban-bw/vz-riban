/*
 * VZ-riban - DSP: the VZ-riban firmware's engine (firmware/src/vz_engine.h) playing one VZ voice from MIDI.
 *
 * - The voice (336 bytes, docs/VZ1-DATA.md) is the plugin's state ("voice"). The controls edit its fields
 *   (vz_voice.hpp); a voice dump (SysEx Tone Data 1, as VZ Editor sends it) replaces it whole.
 * - The engine runs at 44.1 kHz as on the FM-1, in blocks of VZ_BLOCK frames; Resampler.hpp converts to the host's
 *   rate. MIDI events take effect at the block they fall in.
 * - The Edit pages (vz_edit.hpp): Edit, Edit page and Step choose a field of the voice for each of the four Edit
 *   knobs. Each knob follows zynthian's dynamic range convention: edit_N_val / _min / _max (outputs) say what it
 *   sets now, edit_N_set (an input the host fires, then rests at -1000) sets it, and edit_N itself is a nudge
 *   (+1 / -1: a step up / down) for a host that can't use the rest.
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
        : Plugin(kParamCount, 0, 1)  // parameters, programs, states (the voice)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kParams[i].def;
        std::memcpy(fVoice, VZ_BANK_INIT_VOICE[0], kVoiceLen);
        std::memcpy(fShown, fVoice, kVoiceLen);
        fSlot = vzSlotClaim();
        fEngine = fSlot >= 0 ? kVZSlotApi[fSlot] : nullptr;
        loadVoice();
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
        else if (index == kParamEditTarget || index == kParamEditPage || index == kParamEditStep)
            publishEdit();
        else if (index >= kParamEdit1 && index <= kParamEdit4)
        {
            const uint32_t k = index - kParamEdit1;   // a nudge: +1 / -1 steps the field (0: the rest)
            if (value > 0.5f || value < -0.5f)
                editSet(k, static_cast<int32_t>(fValues[kParamEdit1Val + 3 * k]) + (value > 0.0f ? 1 : -1));
        }
        else if (index >= kParamEdit1Set && index <= kParamEdit4Set)
        {
            if (value > -999.5f)                      // (-1000: the rest)
                editSet(index - kParamEdit1Set, static_cast<int32_t>(std::lround(value)));
        }
        else if (vzv::set(fVoice, index, value))
            fVoiceChanged = true;
    }

    // ----------------------------------------------------------------------------------------------------------------
    // State: the whole voice, as 672 hex digits

    void initState(const uint32_t index, State& state) override
    {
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
    // the outputs: notes sounding, and each module's envelope level in kMeterStepDb steps (exact powers, so a level
    // that moves within a step does not change the port)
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
            return;
        }
        const uint8_t status = d[0] & 0xF0;
        switch (status)
        {
        case 0x90:
            if (e.size >= 3)
                fEngine->noteOn(d[1] & 0x7F, d[2] & 0x7F);
            break;
        case 0x80:
            if (e.size >= 3)
                fEngine->noteOff(d[1] & 0x7F);
            break;
        case 0xB0:
            if (e.size < 3)
                break;
            switch (d[1])
            {
            case 64: fEngine->sustain(d[2] >= 64); break;
            case 120: case 123: fEngine->allOff(); break;
            case 121: fBendNorm = 0.0f; applyBend(); fAt = 0; applyMod(); fEngine->sustain(0); break;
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
                fBendNorm = static_cast<float>(raw - 8192) / 8192.0f;
                applyBend();
            }
            break;
        default:
            break;
        }
    }

    void applyBend()
    {
        if (fEngine != nullptr)
            fEngine->bend(static_cast<int32_t>(fBendNorm * fValues[kParamBend] * 4096.0f));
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

    // ---- the Edit pages
    vze::Kind editKind(const uint32_t k) const
    {
        return vze::kind(static_cast<uint32_t>(fValues[kParamEditTarget]), static_cast<uint32_t>(fValues[kParamEditPage]), k);
    }

    void editSet(const uint32_t k, const int32_t x)
    {
        if (vze::set(fVoice, static_cast<uint32_t>(fValues[kParamEditTarget]), editKind(k),
                     static_cast<uint32_t>(fValues[kParamEditStep]), x))
            loadVoice();   // (now: the outputs show the new value; the sound takes it at once)
    }

    // edit_N_val / _min / _max: what each Edit knob sets now (min == max: nothing)
    void publishEdit()
    {
        const uint32_t target = static_cast<uint32_t>(fValues[kParamEditTarget]);
        for (uint32_t k = 0; k < vze::kKnobs; ++k)
        {
            const vze::Kind kind = editKind(k);
            int32_t lo, hi;
            vze::range(kind, target, lo, hi);
            fValues[kParamEdit1Val + 3 * k] = static_cast<float>(lo == hi ? 0 : vze::get(fVoice, target, kind,
                                                                     static_cast<uint32_t>(fValues[kParamEditStep])));
            fValues[kParamEdit1Min + 3 * k] = static_cast<float>(lo);
            fValues[kParamEdit1Max + 3 * k] = static_cast<float>(hi);
        }
    }

    void takePending()
    {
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

    // The voice changed: the engine takes it, and getState() sees it
    void loadVoice()
    {
        fVoiceChanged = false;
        if (fEngine != nullptr)
            fEngine->load(fVoice);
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
    float fBendNorm = 0.0f;
    int32_t fAt = 0;                      // channel after touch, 0..127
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
