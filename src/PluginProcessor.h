/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DROEHNT) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "droehnt.h"
#include "scales.h"
#include "tape.h"
#include "SwtdMidiLearn.h"
#include "SwtdBreath.h"
#include "SwtdTuning.h"

namespace drp {
enum Param { INST, DRONE, TONE, BEAT, AIR, WOOD, EDGE, LIFE, VIB, RATE, WARBLE, SLIDE, ROOM, SIZE, TAPE, OCT, VOL, HOLD, HANDS, SAG, MPE, SCALE, BLACK, KIND, ROOT, NPARAM };
enum { FLUTE, BASS, NINSTR }; enum { T_OFF, T_ROOT, T_FIFTH, T_OCTAVE, NTONES };
inline bool isSwitch(int p) { return p == HOLD || p == HANDS || p == MPE || p == SCALE || p == BLACK; }
inline bool isChoice(int p) { return p == INST || p == TONE || p == TAPE || p == OCT || p >= HOLD; }
inline const char *instName(int i) { return i == BASS ? "BASS" : "DRONE FLUTE"; }
inline const char *toneName(int i) { static const char *const N[NTONES] = { "OFF", "ROOT", "FIFTH", "OCTAVE" }; return N[juce::jlimit(0, NTONES - 1, i)]; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }        /* HOLD, 2 HANDS, SAG, the scale and its root belong to the piece and the way one plays, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
/* the start values = INIT = the first listening example, the approved sound (26.12.2026) */
inline const Def DEF[NPARAM] = {
    { "inst", "FLUTE", 0, NINSTR - 1, FLUTE, "" }, { "drone", "DRONE", 0, 1, .62f, "" }, { "tone", "DRONE TONE", 0, NTONES - 1, T_ROOT, "" }, { "beat", "BEAT", 0, 1, .50f, "" },
    { "air", "AIR", 0, 1, .40f, "" }, { "wood", "WOOD", 0, 1, .50f, "" }, { "edge", "EDGE", 0, 1, .52f, "" }, { "life", "LIFE", 0, 1, .50f, "" }, { "vib", "VIBRATO", 0, 1, .55f, "" }, { "rate", "RATE", 2.5f, 7, 4.6f, "Hz" },
    { "warble", "WARBLE", 0, 1, .50f, "" }, { "slide", "SLIDE", 0, 1, 0, "" }, { "room", "ROOM", 0, 1, .34f, "" }, { "size", "SIZE", 0, 1, .66f, "" }, { "tape", "TAPE", 0, 3, 0, "" }, { "oct", "OCT", 0, 2, 0, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" },
    { "hold", "HOLD", 0, 1, 0, "" }, { "hands", "2 HANDS", 0, 1, 0, "" }, { "sag", "SAG", 0, 3, 0, "" }, { "mpe", "MPE", 0, 1, 1, "" }, { "scale", "SCALE", 0, 1, 1, "" }, { "black", "BLACK KEYS", 0, 1, 0, "" }, { "kind", "SCALE KIND", 0, scales::NSCALES - 1, 0, "" }, { "root", "ROOT", 0, 11, 4, "" } };
/* the two instruments in the engine, their lowest tone, and what differed between the two approved examples */
inline int engineOf(int inst) { return inst == BASS ? dr::alive::BASS_SHAKU : dr::alive::LONG_SHAKU; }
inline int bottomOf(int inst) { return dr::alive::BOTTOM[engineOf(inst)]; }
/* OCT: the melody one or two octaves lower. The drone goes along down to E1 (with the root E: B0 to A#1 with another one) */
inline int droneOf(int inst, int oct) { return inst == BASS ? bottomOf(BASS) - 12 : bottomOf(FLUTE) - 12 * oct; }      /* E3, E2, E1; the bass E1 */
constexpr int LOWEST = 16;      /* E0, with the root E: below that is nothing to hear, there an octave comes back */
inline int tubeFor(int inst, int key, int pipe) { return key - pipe < bottomOf(BASS) ? dr::alive::BASS_SHAKU : engineOf(inst); }      /* what lies below E2 is played by the big tube */
inline float levelOf(int inst, float knob) { return knob / .62f * (inst == BASS ? 1.f : .88f); }
inline float beatOf(int inst, int oct, float knob) { return 24 * knob * knob * (inst == BASS || oct > 0 ? 2.f : 1.f); }      /* cents between the tubes: the bass needs twice as many for the same slow beat */
constexpr int SPLIT = 60;      /* 2 HANDS: middle C and above is the melody, below it the left hand plays the drone, from the C an octave down */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", { { SCALE, 1 } } },
        /* the bass exactly as in its approved example */
        { "LOW THUNDER", { { INST, BASS }, { DRONE, .62f }, { TONE, T_ROOT }, { BEAT, .50f }, { WARBLE, .40f }, { RATE, 4.0f }, { ROOM, .32f }, { SIZE, .70f } } },
        /* one long breath over a wide valley: soft edge, slow deep vibrato, the drone a fifth up, the tubes nearly still */
        { "FOG IN THE VALLEY", { { INST, FLUTE }, { DRONE, .46f }, { TONE, T_FIFTH }, { BEAT, .34f }, { AIR, .60f }, { WOOD, .40f }, { EDGE, .32f }, { LIFE, .42f }, { VIB, .72f }, { RATE, 3.6f }, { WARBLE, .20f }, { SLIDE, .14f }, { ROOM, .50f }, { SIZE, .74f }, { TAPE, 2 } } },
        /* near and dry, the wood speaks, two tubes that quarrel */
        { "BY THE FIRE", { { INST, FLUTE }, { DRONE, .74f }, { TONE, T_ROOT }, { BEAT, .82f }, { AIR, .46f }, { WOOD, .78f }, { EDGE, .70f }, { LIFE, .80f }, { VIB, .40f }, { RATE, 5.1f }, { WARBLE, .92f }, { SLIDE, .04f }, { ROOM, .14f }, { SIZE, .40f }, { TAPE, 1 } } } };
    return p;
}
}
class DroehntProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    DroehntProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DROEHNT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)drp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? drp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    /* for the picture */
    uint32_t sounding() const { return tones.load(); }               /* the tones that sound right now, one bit each, C = 0 */
    int fingered() const { return fingers.load(); }                    /* semitones above the flute's lowest tone, -1: nobody plays */
    float breathOf(int tube) const { return breathShown[tube].load(); } /* how hard each tube is blown: 0 the melody, 1 the drone */
    float beating() const { return beatShown.load(); }                 /* where the two tubes stand to each other, -1 apart .. 1 together */
    int beat() const { return blocks.load(); }                         /* counts the blocks: a host that stops asking for sound leaves everything else as it was */
    bool droning() const { return droneShown.load(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    swtd::Breath blower;      /* what blows: velocity and everything on top, or one chosen controller */
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void play(int note, float vel, int ch); void stop(int note);
    bool twoHands() const { return handsNow; }
    int down() const { return instNow == drp::BASS ? 12 : 0; }      /* SCALE off: the bass sounds an octave below the keys */
    void drone(int samples);      /* brings the second tube to what it should do now */
    void silence(); void choose(); void controls(bool atOnce = false); void render(float *, float *, int);
    void tellScale();
    dr::alive::Twin twin; dr::Tape tape; pk::Brake brake; swtd::Tuning tuning; scales::Tone tone[128] {}; std::atomic<uint32_t> tones { 0 };
    struct Down { int note = 0; float vel = 0; int ch = 1; };
    struct Hand { Down held[32]; int n = 0, solo = -1; void press(Down); void lift(int note); } right, left;      /* the keys that are down, the last one sounds */
    bool handsNow = false, pedal = false, waits[128] {}, isDown[128] {}; int instNow = 0, octNow = 0;
    int droneNow = -1, droneLeft = 0;      /* the drone's key, and how long it still waits for the next phrase */
    float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, exprNow = 1, beatAt = 0; bool halted = false, rolls = false; int untilControls = 0;
    juce::RangedAudioParameter *params[drp::NPARAM] {}; std::atomic<float> *raw[drp::NPARAM] {};
    std::atomic<float> breathShown[2] {}, beatShown { 0 }; std::atomic<int> blocks { 0 }, fingers { -1 }; std::atomic<bool> droneShown { false };
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DroehntProcessor)
};
