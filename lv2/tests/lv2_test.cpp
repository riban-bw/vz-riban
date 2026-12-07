// SPDX-License-Identifier: GPL-3.0-only
// VZ-riban LV2: the built bundle (bin/vz_riban.lv2) in a small offline LV2 host (lilv), no audio system needed.
//   tests/run.sh                 (builds this and the firmware's voice renderer, then runs it)
//   lv2_test RENDER MEMORY1.syx MEMORY2.syx     RENDER: build/host/vz_voice_render (the firmware's engine, 44.1 kHz)
// Checks: the output at 44.1 kHz is the firmware engine's, bit for bit; a voice dump (SysEx) replaces the voice;
// the controls edit the right bytes; the state saves and restores the voice; at 48 kHz the pitch is right; two
// instances in one process don't share an engine; silence when idle.

#include <lilv/lilv.h>
#include <lv2/atom/atom.h>
#include <lv2/atom/forge.h>
#include <lv2/atom/util.h>
#include <lv2/buf-size/buf-size.h>
#include <lv2/midi/midi.h>
#include <lv2/options/options.h>
#include <lv2/parameters/parameters.h>
#include <lv2/presets/presets.h>
#include <lv2/state/state.h>
#include <lv2/urid/urid.h>
#include <lv2/worker/worker.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static const char* URI = "urn:riban:vz-riban";
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL  "); } else printf("ok    "); printf(__VA_ARGS__); printf("\n"); } while (0)

// ---- URID map
static std::vector<std::string> gUris;
static LV2_URID mapUri(LV2_URID_Map_Handle, const char* uri)
{
    for (size_t i = 0; i < gUris.size(); ++i)
        if (gUris[i] == uri) return static_cast<LV2_URID>(i + 1);
    gUris.push_back(uri);
    return static_cast<LV2_URID>(gUris.size());
}
static const char* unmapUri(LV2_URID_Unmap_Handle, LV2_URID u) { return u && u <= gUris.size() ? gUris[u - 1].c_str() : nullptr; }
static LV2_URID_Map gMap = {nullptr, mapUri};
static LV2_URID_Unmap gUnmap = {nullptr, unmapUri};

// ---- a synchronous worker (offline: the work runs at once, its response before the next run())
struct Worker
{
    LilvInstance** inst;
    std::vector<std::vector<uint8_t>> responses;
};
static LV2_Worker_Status workRespond(LV2_Worker_Respond_Handle h, uint32_t size, const void* data)
{
    static_cast<Worker*>(h)->responses.emplace_back(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
    return LV2_WORKER_SUCCESS;
}
static LV2_Worker_Status scheduleWork(LV2_Worker_Schedule_Handle h, uint32_t size, const void* data)
{
    Worker* w = static_cast<Worker*>(h);
    const LV2_Worker_Interface* wi = static_cast<const LV2_Worker_Interface*>(lilv_instance_get_extension_data(*w->inst, LV2_WORKER__interface));
    if (!wi) return LV2_WORKER_ERR_UNKNOWN;
    return wi->work(lilv_instance_get_handle(*w->inst), workRespond, w, size, data);
}

static LilvWorld* gWorld;
static const LilvPlugin* gPlugin;
static const uint32_t kBlock = 256;

struct Host
{
    LilvInstance* inst = nullptr;
    std::vector<float> controls;
    std::map<std::string, uint32_t> index;     // control symbol -> port
    size_t inputs = 0;
    std::vector<float> out;
    alignas(8) uint8_t midiBuf[16384];
    alignas(8) uint8_t dummyAtom[4096];
    LV2_Atom_Forge forge;
    uint32_t midiPort = 0;
    int32_t maxBlock = kBlock, minBlock = 1;
    float rate = 44100.0f;
    std::vector<LV2_Options_Option> options;
    Worker worker{&inst, {}};
    LV2_Worker_Schedule schedule{&worker, scheduleWork};

    Host(double sr)
    {
        rate = static_cast<float>(sr);
        const LV2_URID atomInt = mapUri(nullptr, LV2_ATOM__Int), atomFloat = mapUri(nullptr, LV2_ATOM__Float);
        options = {
            {LV2_OPTIONS_INSTANCE, 0, mapUri(nullptr, LV2_BUF_SIZE__maxBlockLength), sizeof(int32_t), atomInt, &maxBlock},
            {LV2_OPTIONS_INSTANCE, 0, mapUri(nullptr, LV2_BUF_SIZE__minBlockLength), sizeof(int32_t), atomInt, &minBlock},
            {LV2_OPTIONS_INSTANCE, 0, mapUri(nullptr, LV2_PARAMETERS__sampleRate), sizeof(float), atomFloat, &rate},
            {LV2_OPTIONS_INSTANCE, 0, 0, 0, 0, nullptr}};
        static LV2_Feature fMap = {LV2_URID__map, &gMap}, fUnmap = {LV2_URID__unmap, &gUnmap};
        LV2_Feature fOpts = {LV2_OPTIONS__options, options.data()};
        LV2_Feature boundedBlock = {LV2_BUF_SIZE__boundedBlockLength, nullptr};
        LV2_Feature fWork = {LV2_WORKER__schedule, &schedule};
        const LV2_Feature* features[] = {&fMap, &fUnmap, &fOpts, &boundedBlock, &fWork, nullptr};
        inst = lilv_plugin_instantiate(gPlugin, sr, features);
        if (!inst) return;
        const uint32_t n = lilv_plugin_get_num_ports(gPlugin);
        controls.assign(n, 0.0f);
        out.assign(kBlock, 0.0f);
        std::vector<float> mins(n), maxs(n), defs(n);
        lilv_plugin_get_port_ranges_float(gPlugin, mins.data(), maxs.data(), defs.data());
        LilvNode* audio = lilv_new_uri(gWorld, LV2_CORE__AudioPort);
        LilvNode* control = lilv_new_uri(gWorld, LV2_CORE__ControlPort);
        LilvNode* input = lilv_new_uri(gWorld, LV2_CORE__InputPort);
        LilvNode* atom = lilv_new_uri(gWorld, LV2_ATOM__AtomPort);
        for (uint32_t i = 0; i < n; ++i)
        {
            const LilvPort* p = lilv_plugin_get_port_by_index(gPlugin, i);
            const std::string sym = lilv_node_as_string(lilv_port_get_symbol(gPlugin, p));
            if (lilv_port_is_a(gPlugin, p, control))
            {
                controls[i] = std::isnan(defs[i]) ? 0.0f : defs[i];
                index[sym] = i;
                if (lilv_port_is_a(gPlugin, p, input)) inputs++;
                lilv_instance_connect_port(inst, i, &controls[i]);
            }
            else if (lilv_port_is_a(gPlugin, p, audio))
                lilv_instance_connect_port(inst, i, out.data());
            else if (lilv_port_is_a(gPlugin, p, atom))
            {
                if (lilv_port_is_a(gPlugin, p, input)) { midiPort = i; lilv_instance_connect_port(inst, i, midiBuf); }
                else lilv_instance_connect_port(inst, i, dummyAtom);
            }
        }
        lilv_node_free(audio); lilv_node_free(control); lilv_node_free(input); lilv_node_free(atom);
        lv2_atom_forge_init(&forge, &gMap);
        lilv_instance_activate(inst);
    }
    ~Host() { if (inst) { lilv_instance_deactivate(inst); lilv_instance_free(inst); } }

    void set(const char* sym, float v) { controls[index.at(sym)] = v; }
    float get(const char* sym) const { return controls[index.at(sym)]; }
    std::string name() const
    {
        std::string n;
        for (int k = 1; k <= 4; ++k)
        {
            const uint32_t x = static_cast<uint32_t>(get(("name_" + std::to_string(k)).c_str()));
            for (int c = 2; c >= 0; --c) n += static_cast<char>((x >> (7 * c)) & 0x7F);
        }
        return n;
    }

    // one block; msgs: MIDI messages at frame 0
    void run(const std::vector<std::vector<uint8_t>>& msgs = {})
    {
        lv2_atom_forge_set_buffer(&forge, midiBuf, sizeof midiBuf);
        LV2_Atom_Forge_Frame frame;
        lv2_atom_forge_sequence_head(&forge, &frame, 0);
        const LV2_URID midiEvent = mapUri(nullptr, LV2_MIDI__MidiEvent);
        for (const auto& m : msgs)
        {
            lv2_atom_forge_frame_time(&forge, 0);
            lv2_atom_forge_atom(&forge, static_cast<uint32_t>(m.size()), midiEvent);
            lv2_atom_forge_write(&forge, m.data(), static_cast<uint32_t>(m.size()));
        }
        lv2_atom_forge_pop(&forge, &frame);
        reinterpret_cast<LV2_Atom*>(dummyAtom)->size = sizeof dummyAtom - sizeof(LV2_Atom);
        lilv_instance_run(inst, kBlock);
        if (!worker.responses.empty())
        {
            const LV2_Worker_Interface* wi = static_cast<const LV2_Worker_Interface*>(lilv_instance_get_extension_data(inst, LV2_WORKER__interface));
            for (const auto& r : worker.responses) wi->work_response(lilv_instance_get_handle(inst), static_cast<uint32_t>(r.size()), r.data());
            worker.responses.clear();
        }
    }

    std::vector<float> play(double seconds, const std::vector<std::vector<uint8_t>>& first = {})
    {
        std::vector<float> all;
        const uint32_t blocks = static_cast<uint32_t>(seconds * rate) / kBlock;
        for (uint32_t b = 0; b < blocks; ++b)
        {
            run(b == 0 ? first : std::vector<std::vector<uint8_t>>{});
            all.insert(all.end(), out.begin(), out.end());
        }
        return all;
    }

    // the "voice" state, through the plugin's LV2 state interface
    std::string saveVoice() { return saveKey("#voice"); }
    void restoreVoice(const std::string& hex) { restoreKey("#voice", hex); }

    // a state (key: "#voice", "#operation"), through the plugin's LV2 state interface
    std::string saveKey(const char* want)
    {
        const LV2_State_Interface* si = static_cast<const LV2_State_Interface*>(lilv_instance_get_extension_data(inst, LV2_STATE__interface));
        if (!si) return "";
        struct Ctx { std::string voice; const char* want; } ctx{"", want};
        auto store = [](LV2_State_Handle h, uint32_t key, const void* value, size_t size, uint32_t, uint32_t) -> LV2_State_Status {
            const char* k = unmapUri(nullptr, key);
            Ctx* c = static_cast<Ctx*>(h);
            if (k && std::strstr(k, c->want)) c->voice.assign(static_cast<const char*>(value), strnlen(static_cast<const char*>(value), size));
            return LV2_STATE_SUCCESS;
        };
        static LV2_Feature fMap = {LV2_URID__map, &gMap};
        const LV2_Feature* f[] = {&fMap, nullptr};
        si->save(lilv_instance_get_handle(inst), store, &ctx, LV2_STATE_IS_POD | LV2_STATE_IS_PORTABLE, f);
        return ctx.voice;
    }

    void restoreKey(const char* want, const std::string& hex)
    {
        const LV2_State_Interface* si = static_cast<const LV2_State_Interface*>(lilv_instance_get_extension_data(inst, LV2_STATE__interface));
        struct Ctx { std::string hex; LV2_URID string; const char* want; } ctx{hex, mapUri(nullptr, LV2_ATOM__String), want};
        auto retrieve = [](LV2_State_Handle h, uint32_t key, size_t* size, uint32_t* type, uint32_t* flags) -> const void* {
            Ctx* c = static_cast<Ctx*>(h);
            const char* k = unmapUri(nullptr, key);
            if (!k || !std::strstr(k, c->want)) return nullptr;
            *size = c->hex.size() + 1; *type = c->string; *flags = LV2_STATE_IS_POD;
            return c->hex.c_str();
        };
        static LV2_Feature fMap = {LV2_URID__map, &gMap};
        const LV2_Feature* f[] = {&fMap, nullptr};
        si->restore(lilv_instance_get_handle(inst), retrieve, &ctx, 0, f);
    }
};

// ---- helpers
static std::vector<std::vector<uint8_t>> readBank(const char* path)
{
    std::vector<std::vector<uint8_t>> voices;
    FILE* f = std::fopen(path, "rb");
    if (!f) return voices;
    std::vector<uint8_t> d;
    int c;
    while ((c = std::fgetc(f)) != EOF) d.push_back(static_cast<uint8_t>(c));
    std::fclose(f);
    for (size_t i = 0; i + 6 < d.size(); ++i)
        if (d[i] == 0xF0 && d[i + 1] == 0x44 && d[i + 5] == 0x74)
        {
            for (size_t k = 0; k < 64; ++k)
            {
                std::vector<uint8_t> v(336);
                const size_t at = i + 6 + k * 673;
                for (size_t q = 0; q < 336; ++q) v[q] = static_cast<uint8_t>(d[at + 2 * q] << 4 | d[at + 2 * q + 1]);
                voices.push_back(v);
            }
            break;
        }
    return voices;
}

static std::vector<uint8_t> voiceDump(const std::vector<uint8_t>& v)
{
    std::vector<uint8_t> m = {0xF0, 0x44, 0x03, 0x00, 0x70, 0x00, 0x40};
    uint32_t sum = 0;
    for (uint8_t b : v) { m.push_back(b >> 4); m.push_back(b & 15); sum += b; }
    m.push_back(static_cast<uint8_t>((128 - sum % 128) % 128));
    m.push_back(0xF7);
    return m;
}

static std::vector<uint8_t> opDump(const std::vector<uint8_t>& o)   // Operation Data 1
{
    std::vector<uint8_t> m = {0xF0, 0x44, 0x03, 0x00, 0x70, 0x01, 0x40};
    uint32_t sum = 0;
    for (uint8_t b : o) { m.push_back(b >> 4); m.push_back(b & 15); sum += b; }
    m.push_back(static_cast<uint8_t>((128 - sum % 128) % 128));
    m.push_back(0xF7);
    return m;
}

static std::vector<float> firmware(const char* render, const std::vector<uint8_t>& v, double seconds, int note)
{
    char tmp[] = "/tmp/vz_lv2_test_XXXXXX";
    const int fd = mkstemp(tmp);
    if (fd < 0) return {};
    FILE* f = fdopen(fd, "wb");
    std::fwrite(v.data(), 1, v.size(), f);
    std::fclose(f);
    char cmd[512];
    std::snprintf(cmd, sizeof cmd, "%s %s %g 0,%d,100", render, tmp, seconds, note);
    FILE* p = popen(cmd, "r");
    std::vector<float> out;
    float x;
    while (std::fread(&x, sizeof x, 1, p) == 1) out.push_back(x);
    pclose(p);
    std::remove(tmp);
    return out;
}

static double rms(const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; size_t n = 0;
    for (size_t i = a; i < b && i < x.size(); ++i, ++n) s += double(x[i]) * x[i];
    return n ? std::sqrt(s / n) : 0.0;
}

static double frequency(const std::vector<float>& x, size_t a, size_t b, double sr)   // by upward zero crossings
{
    double first = -1, last = -1; int n = 0;
    for (size_t i = a + 1; i < b && i < x.size(); ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0) first = t; else n++;
            last = t;
        }
    return n > 0 ? n * sr / (last - first) : 0.0;
}

static std::vector<uint8_t> note(int on, int key, int vel) { return {static_cast<uint8_t>(on ? 0x90 : 0x80), static_cast<uint8_t>(key), static_cast<uint8_t>(vel)}; }

// fire a module editor knob's <sym>_set as zynthian does: the value, then the rest (-1000)
static void fire(Host& h, const std::string& sym, const double value)
{
    h.set((sym + "_set").c_str(), static_cast<float>(value)); h.run();
    h.set((sym + "_set").c_str(), -1000); h.run();
}

int main(int argc, char** argv)
{
    if (argc < 4) { std::fprintf(stderr, "usage: lv2_test RENDER MEMORY1.syx MEMORY2.syx\n"); return 2; }
    const char* render = argv[1];
    const auto bank = readBank(argv[2]);
    CHECK(bank.size() == 64, "a bank of 64 voices from %s", argv[2]);

    gWorld = lilv_world_new();
    lilv_world_load_all(gWorld);
    LilvNode* uri = lilv_new_uri(gWorld, URI);
    gPlugin = lilv_plugins_get_by_uri(lilv_world_get_all_plugins(gWorld), uri);
    CHECK(gPlugin != nullptr, "the plugin %s is on LV2_PATH", URI);
    if (!gPlugin) return 1;

    {   // INIT, 44.1 kHz: silence, then the firmware's sound bit for bit
        Host h(44100);
        CHECK(h.inst != nullptr, "instantiates at 44.1 kHz");
        if (!h.inst) return 1;
        CHECK(h.inputs == 174 && h.index.size() == 362, "119 controls + 55 hidden, 188 outputs (%zu, %zu)", h.inputs, h.index.size() - h.inputs);
        // jalv leaves notOnGUI ports out of its controls (unless -s) and ignores values sent to them: a <sym>_set
        // port zynthian fires must not be one (zynthian hides them itself)
        LilvNode* notOnGui = lilv_new_uri(gWorld, "http://lv2plug.in/ns/ext/port-props#notOnGUI");
        int hidden = 0;
        for (uint32_t i = 0; i < lilv_plugin_get_num_ports(gPlugin); ++i)
            hidden += lilv_port_has_property(gPlugin, lilv_plugin_get_port_by_index(gPlugin, i), notOnGui) ? 1 : 0;
        lilv_node_free(notOnGui);
        CHECK(hidden == 0, "no notOnGUI ports: jalv takes every control zynthian sets (%d)", hidden);
        const auto idle = h.play(0.1);
        CHECK(rms(idle, 0, idle.size()) == 0.0, "silent with no notes");
        CHECK(h.name() == "INIT VOICE  " && h.get("notes") == 0, "outputs: name \"%s\", no notes", h.name().c_str());
        const auto x = h.play(1.0, {note(1, 69, 100)});
        CHECK(h.get("notes") == 1 && h.get("m1_env") > 0.1f && h.get("m2_env") == 0.0f,
              "outputs: 1 note, M1 sounding (%.3f), M2 not", h.get("m1_env"));
        CHECK(static_cast<uint32_t>(h.get("layout")) == (1u << 11), "outputs: layout: lines MIX, no EXT, M1 on (%u)", static_cast<uint32_t>(h.get("layout")));
        std::vector<uint8_t> init(336);
        const std::string hex = h.saveVoice();
        for (size_t i = 0; i < 336 && hex.size() == 672; ++i) init[i] = static_cast<uint8_t>(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
        CHECK(hex.size() == 672 && std::string(init.begin() + 322, init.begin() + 334) == "INIT VOICE  ", "the state holds the INIT voice");
        const auto fw = firmware(render, init, 1.0, 69);
        size_t diff = 0, n = std::min(fw.size(), x.size());
        for (size_t i = 0; i < n; ++i) if (fw[i] != x[i]) { diff = i + 1; break; }
        CHECK(n > 40000 && diff == 0, "INIT, A4: the firmware's samples, bit for bit (%zu compared%s)", n, diff ? ", differ" : "");
        const double f = frequency(x, 4410, 40000, 44100);
        CHECK(std::fabs(f - 442.0) < 0.5, "A4 = 442 Hz as the VZ-1 (%.2f Hz)", f);
    }

    {   // a voice dump; voices without shared LFOs match the firmware bit for bit, the others closely
        int exact = 0, close = 0, tested = 0;
        for (size_t k = 0; k < bank.size(); k += 4)
        {
            Host h(44100);
            const auto& v = bank[k];
            const auto x = h.play(1.0, {voiceDump(v), note(1, 60, 100)});
            if (h.name() != std::string(reinterpret_cast<const char*>(v.data() + 322), 12)) printf("      name output \"%s\"\n", h.name().c_str());
            const std::string hex = h.saveVoice();
            std::vector<uint8_t> got(336);
            for (size_t i = 0; i < 336 && hex.size() == 672; ++i) got[i] = static_cast<uint8_t>(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
            const auto fw = firmware(render, v, 1.0, 60);
            const size_t n = std::min(fw.size(), x.size());
            bool same = n > 40000 && got == v;
            double err = 0, ref = 0;
            for (size_t i = 0; i < n; ++i) { if (fw[i] != x[i]) same = false; err += double(fw[i] - x[i]) * (fw[i] - x[i]); ref += double(fw[i]) * fw[i]; }
            const bool sharedLfo = (v[315] && !(v[314] & 8)) || (v[319] && !(v[318] & 8));
            tested++;
            if (same) exact++;
            else if (sharedLfo && got == v && err < 0.05 * ref) close++;
            else printf("      %.12s: differs (err/ref %.3g)\n", reinterpret_cast<const char*>(v.data() + 322), ref ? err / ref : 0.0);
        }
        CHECK(exact + close == tested, "voice dumps: %d of %d voices bit for bit, %d with a shared LFO close", exact, tested, close);
    }

    {   // controls edit the voice; state restore
        Host h(44100);
        h.play(0.05);
        h.set("level", 80); h.set("octave", -1); h.set("line_b", 2); h.set("ext_bc", 1);
        h.set("vib_rate", 99);
        h.set("module", 1); h.run();   // M2
        fire(h, "mod_level", 50); fire(h, "mod_wave", 3);
        h.set("module", 2); h.run();   // M3
        fire(h, "mod_coarse", -7); fire(h, "mod_fine", 21);
        h.play(0.05);
        const uint32_t lay = static_cast<uint32_t>(h.get("layout"));
        CHECK(((lay >> 2) & 3) == 2 && (lay & (2u << 8)) && (lay & (3u << 11)) == (3u << 11), "outputs: layout follows the controls (%u)", lay);
        const std::string hex = h.saveVoice();
        std::vector<uint8_t> v(336);
        for (size_t i = 0; i < 336 && hex.size() == 672; ++i) v[i] = static_cast<uint8_t>(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
        CHECK(v[174] == 19, "level 80 -> TOTAL LEVEL byte 19 (%d)", v[174]);
        CHECK((v[314] & 0xE0) == 0x20, "octave -1 (%02x)", v[314]);
        CHECK((v[2] >> 6) == 2 && (v[0] & 2), "line B RING, EXT B>C");
        CHECK(v[176] == 49 && ((v[1] >> 3) & 7) == 3, "M2: depth 50 on (%d), SAW3", v[176]);
        CHECK(v[10] == 7 && (v[9] >> 2) == 21, "M3 detune -7 semitones, fine 21 (%02x %02x)", v[10], v[9]);
        CHECK(v[316] == 127, "vibrato rate 99 -> 127");
        h.set("module", 1); h.run(); fire(h, "mod_level", 0); h.play(0.05);
        const std::string off = h.saveVoice();
        CHECK(off.size() == 672 && std::stoi(off.substr(2 * 176, 2), nullptr, 16) == 0xFF, "level 0: M2 OFF");
        std::string ipd;
        { char b[3]; for (uint8_t x : bank[0]) { std::snprintf(b, sizeof b, "%02x", x); ipd += b; } }
        h.restoreVoice(ipd);
        h.play(0.05);
        CHECK(h.saveVoice() == ipd, "state restore: the voice is IPD GRAND's, saved back the same");
        CHECK(h.name() == "IPD GRAND   ", "state restore: name output \"%s\"", h.name().c_str());
    }

    {   // channel after touch (MENU 2-03): off at sensitivity 0; PITCH + at 99: up ~12.3 semitones at full pressure
        Host h(44100);
        const std::vector<uint8_t> press = {0xD0, 127};
        auto x = h.play(1.0, {note(1, 69, 100), press});
        double f = frequency(x, 4410, 40000, 44100);
        CHECK(std::fabs(f - 442.0) < 0.5, "after touch, sensitivity 0: no effect (%.2f Hz)", f);
        h.set("at_sens", 99); h.set("at_pitch", 2);
        h.run();
        x = h.play(1.0, {press});
        f = frequency(x, 4410, 40000, 44100);
        const double want = 442.0 * std::pow(2.0, 127.0 * 99 * 4 / 4096.0 / 12.0);
        CHECK(std::fabs(f - want) < 2.0, "after touch 127, sensitivity 99, PITCH +: %.1f Hz (%.1f)", f, want);
        x = h.play(1.0, {{0xD0, 0}});
        f = frequency(x, 4410, 40000, 44100);
        CHECK(std::fabs(f - 442.0) < 0.5, "after touch released: back to A4 (%.2f Hz)", f);
        h.set("at_pitch", 0); h.set("at_vib_depth", 1);
        h.run();
        x = h.play(1.0, {press});
        double lo = 1e9, hi = 0;
        for (size_t w = 4410; w + 4410 <= 44100; w += 2205) { const double g = frequency(x, w, w + 4410, 44100); lo = std::fmin(lo, g); hi = std::fmax(hi, g); }
        CHECK(hi - lo > 2.0, "after touch to VIB DEPTH: vibrato (%.1f..%.1f Hz)", lo, hi);
        h.set("level", 50);
        h.run();
        CHECK(h.get("at_sens") == 99 && h.get("at_vib_depth") == 1, "a voice control leaves the after touch settings");
    }

    {   // env_target, env_pos_1..8: where each note is in the edited module's envelope (vz_slot.inc slot_env_pos)
        Host h(44100);
        auto fields = [&h]() {   // the notes' fields, in voice order (0: none)
            std::vector<uint32_t> f;
            for (int k = 1; k <= 8; ++k)
            {
                const uint32_t x = static_cast<uint32_t>(h.get(("env_pos_" + std::to_string(k)).c_str()));
                f.push_back(x & 0xFFF);
                f.push_back(x >> 12);
            }
            return f;
        };
        auto notes = [](const std::vector<uint32_t>& f) {
            std::vector<uint32_t> n;
            for (uint32_t x : f) if (x) n.push_back(x);
            return n;
        };
        auto desc = [](const std::vector<uint32_t>& n, char* s) {
            int o = std::snprintf(s, 160, "%zu:", n.size());
            for (uint32_t x : n) if (o < 140) o += std::snprintf(s + o, 160 - o, " p%u s%u %u", x >> 10 & 3, x >> 7 & 7, x & 127);
            return s;
        };
        auto phase = [](uint32_t x) { return x >> 10 & 3; };
        auto step = [](uint32_t x) { return x >> 7 & 7; };
        auto frac = [](uint32_t x) { return x & 127; };
        char a[160];
        h.set("module", 0); h.run();   // M1: a slow attack to 99, down to 50 held, then a slow release to 0 (3 steps)
        fire(h, "env_rate_1", 25); fire(h, "env_level_1", 99); fire(h, "env_rate_2", 90); fire(h, "env_level_2", 50);
        fire(h, "env_rate_3", 20); fire(h, "env_level_3", 0); fire(h, "env_sustain", 2); fire(h, "env_end", 3);
        h.play(0.1);
        CHECK(notes(fields()).empty() && h.get("env_target") == 0, "env_pos: no notes, module M1 (%s)", desc(notes(fields()), a));
        h.play(0.15, {note(1, 69, 100)});
        auto n1 = notes(fields());
        h.play(0.15);
        auto n2 = notes(fields());
        CHECK(n1.size() == 1 && phase(n1[0]) == 0 && step(n1[0]) == 0 && frac(n1[0]) > 0 && frac(n1[0]) < 127,
              "env_pos: one note, in step 1's attack (%s)", desc(n1, a));
        CHECK(n2.size() == 1 && phase(n2[0]) == 0 && (step(n2[0]) > 0 || frac(n2[0]) > frac(n1[0])), "  and on, later (%s)", desc(n2, a));
        h.play(0.15, {note(1, 72, 100)});   // a second note, later: behind the first
        auto n3 = notes(fields());
        CHECK(n3.size() == 2 && step(n3[1]) == 0 && (step(n3[0]) > 0 || frac(n3[0]) > frac(n3[1])),
              "  two notes, the second behind the first, each in its voice's field (%s)", desc(n3, a));
        h.play(4.0, {note(1, 76, 100)});
        auto n4 = notes(fields());
        CHECK(n4.size() == 3 && phase(n4[0]) == 1 && phase(n4[1]) == 1 && phase(n4[2]) == 1 && step(n4[2]) == 1,
              "  three notes, held at the sustain, step 2 (%s)", desc(n4, a));
        h.set("module", 1); h.run(); h.play(0.1);
        CHECK(notes(fields()).empty() && h.get("env_target") == 1, "  M2 (off): none, module M2 (%s)", desc(notes(fields()), a));
        h.set("module", 0); h.run();
        h.play(0.1, {note(0, 72, 0)});   // (the outputs: every 1/15 s)
        auto n5 = notes(fields());
        int held = 0, released = 0;
        for (uint32_t x : n5) { held += phase(x) == 1; released += phase(x) == 0 && step(x) == 2; }
        CHECK(n5.size() == 3 && held == 2 && released == 1, "  one released: in step 3, two held (%s)", desc(n5, a));
        h.play(20.0, {note(0, 69, 0), note(0, 76, 0)});
        CHECK(notes(fields()).empty(), "  all ended: none (%s)", desc(notes(fields()), a));
    }

    {   // an edit under a sounding note: its envelope follows the new shape (vz_engine.h env_retarget)
        Host h(44100);
        h.set("module", 0); h.run();   // M1: one step to 99, no sustain, the end there: held for ever
        fire(h, "env_sustain", 0); fire(h, "env_end", 1); fire(h, "env_rate_1", 90); fire(h, "env_level_1", 99);
        h.play(0.5, {note(1, 69, 100)});
        const float held = h.get("m1_env");
        CHECK(held > 0.5f, "envelope edit: end at 99, key held: held there (%.3f)", held);
        fire(h, "env_level_1", 0);
        h.play(1.0);
        CHECK(h.get("m1_env") == 0.0f && h.get("notes") == 1, "  the end set to 0: decays to 0, key still held (%.3f)", h.get("m1_env"));
        fire(h, "env_level_1", 99);
        h.play(0.5);
        CHECK(h.get("m1_env") > 0.5f, "  and back to 99: up again (%.3f)", h.get("m1_env"));
        fire(h, "env_rate_1", 50);   // a slow step: released before the end, then held there for ever
        h.play(1.0, {note(0, 69, 0)});
        h.play(0.05, {note(1, 72, 100)});
        h.play(0.05, {note(0, 72, 0)});
        h.play(3.0);
        CHECK(h.get("notes") == 1 && h.get("m1_env") > 0.5f, "  released mid-step: still sounding 3 s on (%.3f)", h.get("m1_env"));
        fire(h, "env_rate_1", 90); fire(h, "env_level_1", 0);
        h.play(1.0);
        CHECK(h.get("notes") == 0 && h.get("m1_env") == 0.0f, "  the end set to 0: decays and ends (%g notes)", h.get("notes"));
    }

    {   // the module editor: Module selects M1..M8 or PITCH; each knob's outputs say its value and range there
        // (zynthian's dynamic range: _val, _min, _max), <sym>_set sets it, <sym> nudges it
        Host h(44100);
        auto voice = [&h]() {
            const std::string hex = h.saveVoice();
            std::vector<uint8_t> v(336);
            for (size_t i = 0; i < 336 && hex.size() == 672; ++i) v[i] = static_cast<uint8_t>(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
            return v;
        };
        h.run({voiceDump(bank[0])});   // IPD GRAND
        auto v = voice();
        h.set("module", 1); h.run();   // M2
        const int rate = static_cast<int>(h.get("env_rate_3_val")), lvl = static_cast<int>(h.get("env_level_3_val"));
        const int wantRate = (v[21 + 18 * 2 + 1] & 0x7F) >= 127 ? 99 : ((v[21 + 18 * 2 + 1] & 0x7F) * 99 + 63) / 127;
        const int wantLvl = (v[30 + 18 * 2 + 1] & 0x7F) > 28 ? (v[30 + 18 * 2 + 1] & 0x7F) - 28 : 0;
        CHECK(rate == wantRate && lvl == wantLvl && h.get("env_rate_3_min") == 0 && h.get("env_rate_3_max") == 99,
              "M2 envelope step 3: rate %d (%d), level %d (%d), range 0..99", rate, wantRate, lvl, wantLvl);
        CHECK(h.get("env_end_min") == 1 && h.get("env_end_max") == 8 && h.get("env_end_val") == ((v[166] >> 4) & 7) + 1,
              "  end step (%g)", h.get("env_end_val"));
        CHECK(h.get("mod_wave_val") == ((v[1] >> 3) & 7) && h.get("mod_wave_max") == 7, "  wave %g", h.get("mod_wave_val"));
        fire(h, "env_rate_3", 50);
        v = voice();
        CHECK((v[21 + 18 * 2 + 1] & 0x7F) == 64 && h.get("env_rate_3_val") == 50, "  env_rate_3_set 50: the rate byte 64 (%d), shown 50", v[21 + 18 * 2 + 1] & 0x7F);
        fire(h, "env_level_3", 99);
        h.set("env_level_3", -1); h.run(); h.set("env_level_3", 0); h.run();
        v = voice();
        CHECK((v[30 + 18 * 2 + 1] & 0x7F) == 98 + 28 && h.get("env_level_3_val") == 98, "  level 99, then a nudge down: 98 (%g)", h.get("env_level_3_val"));
        fire(h, "env_sustain", 3);
        v = voice();
        int sus = -1;
        for (int st = 0; st < 8; ++st) if (v[30 + 18 * st + 1] & 0x80) { sus = st; break; }
        CHECK(sus == 2 && h.get("env_sustain_val") == 3, "  sustain at step 3 (the first marked: step %d)", sus + 1);
        fire(h, "env_vel_rate", 0x05);
        v = voice();
        CHECK((v[21 + 1] & 0x80) && !(v[21 + 18 + 1] & 0x80) && (v[21 + 36 + 1] & 0x80) && h.get("env_vel_rate_val") == 5,
              "  vel rate on steps 1 and 3");
        CHECK(h.get("env_range_min") == h.get("env_range_max"), "  a module has no pitch range (min == max)");
        fire(h, "mod_fixed", 1);
        CHECK(h.get("mod_coarse_min") == 0 && h.get("mod_coarse_max") == 127 && h.get("mod_fix_range_max") == 1,
              "  fixed: coarse is the key 0..127, fix range x1 / x16");
        fire(h, "mod_fixed", 0);
        CHECK(h.get("mod_coarse_min") == -127 && h.get("mod_fix_range_min") == h.get("mod_fix_range_max"),
              "  not fixed: coarse -127..127, no fix range");
        h.set("module", 8); h.run();   // PITCH
        CHECK(h.get("kf_level_2_min") == 0 && h.get("kf_level_2_max") == 63 && h.get("kf_key_1_min") == 12 && h.get("kf_key_1_max") == 120 &&
              h.get("env_level_1_min") == -63 && h.get("mod_level_max") == 63,
              "PITCH: key follow key 12..120, level 0..63; envelope -63..63; level (depth) 0..63");
        CHECK(h.get("mod_wave_min") == h.get("mod_wave_max") && h.get("mod_coarse_min") == h.get("mod_coarse_max") &&
              h.get("env_range_max") == 1, "  no wave, no detune; a pitch range");
        fire(h, "kf_level_2", 40);
        v = voice();
        CHECK(v[280 + 2 * 1 + 1] == 63 - 40, "  key follow point 2 level 40: DCO KF byte %d", v[280 + 2 * 1 + 1]);
        fire(h, "mod_level", 20);
        CHECK(h.get("pitch_depth") >= 0 && (voice()[183] & 0x3F) == 63 - 20, "  level 20: DCO ENV DEPTH");
        h.set("module", 0); h.run();   // M1
        fire(h, "vel_sens", 31);
        v = voice();
        CHECK((v[304] & 0x1F) == 31, "M1 velocity sens 31 (%d)", v[304] & 0x1F);
        fire(h, "kfr_rate_2", 99);
        CHECK(voice()[292 + 3] == 127, "rate key follow point 2: rate 99 -> 127 (the voice's, any module)");
        h.run({voiceDump(bank[8])});
        h.run();
        v = voice();
        CHECK(h.get("module") == 0 && h.get("vel_sens_val") == (v[304] & 0x1F) && h.get("mod_level_val") == (v[175] & 0x80 ? 0 : 99 - (v[175] & 0x7F)),
              "a voice dump: the module stays, the knobs show the new voice (%g)", h.get("vel_sens_val"));
    }

    {   // the modes (Mode page): COMBINATION layers / splits the operation's patches, OPERATION MEMORY plays an
        // operation as written, MULTI CHANNEL plays the parts by MIDI channel; the 16 voices are shared
        const auto& organ = bank[8];   // 1B-1 ROCK ORGAN
        auto level = [](const std::vector<float>& x) { return rms(x, 4410, 30000); };
        auto alone = [&](const std::vector<uint8_t>& v, int key) {   // a voice by itself in NORMAL
            Host n(44100);
            n.run({voiceDump(v)});
            return n.play(0.8, {note(1, key, 100)});
        };
        {
            Host h(44100);
            h.set("mode", 1); h.run();   // COMBINATION, KEY ASSIGN 1+2: the voice and 1A-2 on every key
            std::vector<std::vector<uint8_t>> keys;
            for (int k = 0; k < 9; ++k) keys.push_back(note(1, 48 + k, 100));
            h.play(0.2, keys);
            CHECK(h.get("notes") == 16, "COMBINATION 1+2: 9 keys, 16 voices sounding (%g): 8 notes, 2 voices a note", h.get("notes"));
        }
        {
            Host h(44100);
            h.run({voiceDump(organ)});
            h.set("mode", 1); h.set("key_assign", 1); h.set("split", 64); h.set("p2_voice", 17); h.run();   // 1/2, 1C-2
            const auto lo = h.play(0.8, {note(1, 57, 100)});
            CHECK(h.get("notes") == 1, "COMBINATION 1/2 split E4: one voice below (%g)", h.get("notes"));
            const double a = level(lo), b = level(alone(organ, 57));
            CHECK(std::fabs(20 * std::log10(a / b)) < 0.1, "  below: patch 1, the plugin's voice (%.2f dB from it alone)", 20 * std::log10(a / b));
            h.run({{0xB0, 123, 0}}); h.play(0.3);
            const auto hi = h.play(0.8, {note(1, 69, 100)});
            const double c = level(hi), d = level(alone(bank[17], 69));
            CHECK(h.get("notes") == 1 && std::fabs(20 * std::log10(c / d)) < 0.1,
                  "  above: patch 2, voice 1C-2 (%.2f dB from it alone)", 20 * std::log10(c / d));
        }
        {
            Host h(44100);
            std::vector<uint8_t> op(100, 0);   // an operation: 1/2 split C4, patch 1 1B-1, patch 2 2C-6, levels 99
            std::memcpy(op.data() + 1, "TEST OPERATE", 12);
            op[0] = 1; op[16] = 60; op[17] = 52; op[18] = 68; op[19] = 84;
            const uint8_t voices[4] = {8, 0x40 | 21, 2, 3};
            for (int k = 0; k < 4; ++k)
            {
                uint8_t* sd = op.data() + 28 + 18 * k;
                sd[0] = voices[k]; sd[1] = 0x10; sd[3] = 0x82; sd[12] = 99; sd[14] = 0x80; sd[15] = 1; sd[16] = 127;
            }
            h.set("mode", 2); h.run({opDump(op)});   // OPERATION MEMORY
            std::string hex;
            { char x[3]; for (uint8_t b : op) { std::snprintf(x, sizeof x, "%02x", b); hex += x; } }
            CHECK(h.saveKey("#operation") == hex, "OPERATION MEMORY: an Operation Data dump is the operation state");
            const auto x = h.play(0.8, {note(1, 57, 100)});
            const double a = level(x), b = level(alone(organ, 57));
            CHECK(std::fabs(20 * std::log10(a / b)) < 0.1, "  patch 1 plays the operation's voice 1B-1, not the plugin's (%.2f dB)", 20 * std::log10(a / b));
            Host r(44100);
            r.restoreKey("#operation", hex); r.set("mode", 2); r.run();
            const auto y = r.play(0.8, {note(1, 57, 100)});
            CHECK(r.saveKey("#operation") == hex && std::fabs(20 * std::log10(level(y) / b)) < 0.1, "  the operation state restores it");
        }
        {
            Host h(44100);
            h.run({voiceDump(organ)});
            h.set("mode", 3); h.run();   // MULTI CHANNEL: part k on channel k, 2 notes each
            h.play(0.3, {{0x90, 60, 100}, {0x90, 64, 100}, {0x90, 67, 100}});
            CHECK(h.get("notes") == 2, "MULTI CHANNEL: 3 keys on channel 1, part 1 POLY 2: 2 notes (%g)", h.get("notes"));
            h.run({{0xB0, 123, 0}}); h.play(0.3);
            const auto x = h.play(0.8, {{0x91, 69, 100}});
            const double c = level(x), d = level(alone(bank[1], 69));
            CHECK(h.get("notes") == 1 && std::fabs(20 * std::log10(c / d)) < 0.1,
                  "  channel 2: part 2, its voice 1A-2 (%.2f dB from it alone)", 20 * std::log10(c / d));
            h.run({{0xB0, 123, 0}}); h.play(0.3);
            h.play(0.3, {{0x9F, 60, 100}});
            CHECK(h.get("notes") == 0, "  channel 16: no part, silent (%g)", h.get("notes"));
            h.set("p2_poly", 0); h.run();
            h.play(0.3, {{0x91, 60, 100}});
            CHECK(h.get("notes") == 0, "  part 2 POLY 0: off (%g)", h.get("notes"));
        }
        {
            Host h(44100);
            h.set("mode", 3); h.run(); h.set("mode", 0); h.run();   // back to NORMAL: the voice on every channel
            const auto x = h.play(1.0, {{0x95, 69, 100}});
            const double f = frequency(x, 4410, 40000, 44100);
            CHECK(h.get("notes") == 1 && std::fabs(f - 442.0) < 0.5, "NORMAL again: any channel, A4 = %.2f Hz", f);
        }
    }

    {   // 48 kHz: resampled, same pitch, no sound idle
        Host h(48000);
        CHECK(h.inst != nullptr, "instantiates at 48 kHz");
        if (!h.inst) return 1;
        const auto x = h.play(1.0, {note(1, 69, 100)});
        const double f = frequency(x, 4800, 44000, 48000);
        CHECK(std::fabs(f - 442.0) < 0.5, "48 kHz: A4 = 442 Hz (%.2f Hz)", f);
        Host h44(44100);
        const auto y = h44.play(1.0, {note(1, 69, 100)});
        const double a = rms(x, 4800, 44000), b = rms(y, 4410, 40000);
        CHECK(std::fabs(20 * std::log10(a / b)) < 0.1, "48 kHz: the same level (%.3f dB)", 20 * std::log10(a / b));
    }

    {   // two instances at once: separate engines
        Host a(44100), b(44100);
        a.run({note(1, 69, 100)});
        const auto xb = b.play(0.2);
        CHECK(rms(xb, 0, xb.size()) == 0.0, "a note on one instance is not heard on another");
    }

    {   // the presets: 16 banks of 8; each restores its voice exactly (its port values agree with its voice)
        const auto bank2 = readBank(argv[3]);
        LilvNode* presetClass = lilv_new_uri(gWorld, LV2_PRESETS__Preset);
        LilvNode* bankClass = lilv_new_uri(gWorld, LV2_PRESETS__Bank);
        LilvNodes* banks = lilv_plugin_get_related(gPlugin, bankClass);
        CHECK(lilv_nodes_size(banks) == 16, "16 preset banks (%u)", lilv_nodes_size(banks));
        lilv_nodes_free(banks);
        LilvNodes* presets = lilv_plugin_get_related(gPlugin, presetClass);
        CHECK(lilv_nodes_size(presets) == 128, "128 presets (%u)", lilv_nodes_size(presets));
        Host h(44100);
        int good = 0, n = 0;
        LILV_FOREACH(nodes, it, presets)
        {
            const LilvNode* preset = lilv_nodes_get(presets, it);
            const std::string u = lilv_node_as_uri(preset);   // ...#preset-1A1
            const size_t at = u.find("#preset-");
            const int mem = u[at + 8] - '1', b = u[at + 9] - 'A', k = u[at + 10] - '1';
            const auto& want = (mem == 0 ? bank : bank2)[static_cast<size_t>(b * 8 + k)];
            lilv_world_load_resource(gWorld, preset);
            LilvState* st = lilv_state_new_from_world(gWorld, &gMap, preset);
            if (!st) { printf("      %s: no state\n", u.c_str()); continue; }
            auto setPort = [](const char* sym, void* data, const void* value, uint32_t size, uint32_t type) {
                Host* hh = static_cast<Host*>(data);
                if (size == sizeof(float) && type == mapUri(nullptr, LV2_ATOM__Float)) hh->set(sym, *static_cast<const float*>(value));
            };
            static LV2_Feature fMap = {LV2_URID__map, &gMap};
            const LV2_Feature* f[] = {&fMap, nullptr};
            lilv_state_restore(st, h.inst, setPort, &h, 0, f);
            h.run();
            std::string hex;
            { char x[3]; for (uint8_t c : want) { std::snprintf(x, sizeof x, "%02x", c); hex += x; } }
            const std::string label = lilv_state_get_label(st) ? lilv_state_get_label(st) : "";
            const std::string name = std::string(reinterpret_cast<const char*>(want.data() + 322), 12);
            if (h.saveVoice() == hex && label.find(name.substr(0, name.find_last_not_of(' ') + 1)) == 4) good++;
            else
            {
                const std::string got = h.saveVoice();
                std::string where;
                for (size_t q = 0; q < 336 && got.size() == 672; ++q)
                    if (got.compare(2 * q, 2, hex, 2 * q, 2) != 0 && where.size() < 60)
                        where += " " + std::to_string(q) + ":" + got.substr(2 * q, 2) + "/" + hex.substr(2 * q, 2);
                printf("      %s \"%s\": voice differs (byte:got/want)%s\n", u.c_str(), label.c_str(), where.c_str());
            }
            n++;
            lilv_state_free(st);
        }
        CHECK(n == 128 && good == 128, "every preset restores its voice exactly (%d of %d)", good, n);
        lilv_nodes_free(presets);
        lilv_node_free(presetClass);
        lilv_node_free(bankClass);
    }

    lilv_node_free(uri);
    lilv_world_free(gWorld);
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
