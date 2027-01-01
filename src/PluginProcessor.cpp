/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DROEHNT) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
using namespace drp;
namespace al = dr::alive;

static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[juce::jlimit(0, 3, juce::roundToInt(v))]; }
juce::String drp::shownAs(int p, float v)
{
    if (p == INST) return instName(juce::roundToInt(v));
    if (p == TONE) return toneName(juce::roundToInt(v));
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == OCT) { const char *n[] = { "0", "-1", "-2" }; return n[juce::jlimit(0, 2, juce::roundToInt(v))]; }
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == KIND) return juce::String("PENTA ") + scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, juce::roundToInt(v))].name;
    if (p == ROOT) return noteName(juce::roundToInt(v));
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == RATE) return juce::String(v, 1) + " Hz";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout DroehntProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == RATE ? 1.f : .01f); })));
    }
    return l;
}
DroehntProcessor::DroehntProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "DROEHNT", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", 0)); k != 0) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* it belongs to the way one plays: a new window starts with the one last chosen */
}
bool DroehntProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void DroehntProcessor::prepareToPlay(double sr, int block)
{
    twin = al::Twin(); twin.prepare((float)sr); twin.rock = 0;
    for (auto *q : { &twin.a, &twin.b }) { q->s.mono = true; q->s.sneeze = 0; q->s.warm = .40f; q->s.volume = .26f; q->semis = tuning.semis; }
    right = {}; left = {}; handsNow = value(HANDS) > .5f; droneNow = -1; droneLeft = 0; pedal = false; for (auto &t : tone) t = { false, 0, -1 }; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = exprNow = 1; wheel = press1 = 0; brake.prepare((float)sr, .80f); beatAt = 0; untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    instNow = whole(INST); octNow = whole(OCT); twin.a.across = twin.b.across = true; twin.a.s.inst = twin.b.s.inst = engineOf(instNow); controls(true); tape.prepare((float)sr); tape.set(tapeOf(value(TAPE))); tape.amt = tape.to; tape.tune();
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(brake.look() + dr::Tape::LAG);
}
/* every 32 samples, so nothing steps */
void DroehntProcessor::controls(bool atOnce)
{
    auto g = [atOnce](float &a, float b) { a += (b - a) * (atOnce ? 1.f : .10f); };
    blower.step(); const float turned = blower.wheel() ? 0.f : wheel;      /* (the mod wheel blows: it does nothing else then) */
    g(exprNow, blower.chosen() ? 1.f : juce::jlimit(0.f, 1.f, cc2 * cc11)); tellScale();
    for (auto *q : { &twin.a, &twin.b }) { auto &s = q->s; g(s.air, value(AIR)); g(s.life, value(LIFE)); g(s.vib, value(VIB)); g(s.vibHz, value(RATE)); g(s.wood, value(WOOD)); g(s.reed, value(EDGE)); g(s.room, value(ROOM)); g(s.size, value(SIZE)); s.slide = value(SLIDE); s.sag = value(SAG) / 3.f; }
    tape.set(tapeOf(value(TAPE)));
    twin.a.expr = exprNow; twin.a.pushKey = press1; twin.a.mpe = value(MPE) > .5f; twin.endless = value(HOLD) > .5f; twin.hands = handsNow; twin.b.pushKey = handsNow ? press1 : 0; twin.b.mpe = twin.a.mpe;
    /* one breath for both tubes. HOLD: the drone needs none of its own */
    twin.a.blown = blower.blown(); twin.a.hush = swtd::Breath::fade(twin.a.blown); twin.a.touchOnly = blower.touch(); twin.b.blown = handsNow ? twin.a.blown : -1; twin.b.hush = twin.endless ? 1.f : twin.a.hush; twin.b.touchOnly = handsNow && twin.a.touchOnly;
    g(twin.level, levelOf(instNow, value(DRONE))); g(twin.beat, beatOf(instNow, octNow, value(BEAT))); g(twin.rock, value(WARBLE)); g(twin.wheel, turned);
}
/* which neighbours a finger may brush: the tones of the scale; without one the player goes by what was just played */
void DroehntProcessor::tellScale()
{
    const bool on = value(SCALE) > .5f; const auto &sc = scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, whole(KIND))]; const int root = whole(ROOT);
    twin.a.nSteps = on ? 5 : 0; for (int i = 0; i < 5; i++) twin.a.steps[i] = (float)((root + sc.st[i]) % 12);
}
/* the other flute, or another way to play it: before the block's notes, so that the first one already belongs to it */
void DroehntProcessor::choose() { if (const bool h = value(HANDS) > .5f; h != handsNow) { silence(); handsNow = h; } const int in = whole(INST); if (in != instNow) { silence(); instNow = in; twin.a.s.inst = twin.b.s.inst = engineOf(in); twin.a.woodNow = twin.b.woodNow = -1; twin.level = levelOf(in, value(DRONE)); twin.beat = beatOf(in, octNow, value(BEAT)); }
    octNow = whole(OCT); }      /* (what sounds keeps its tone, the next key is lower; the drone moves at once) */
void DroehntProcessor::silence() { twin.a.allOff(); twin.b.allOff(); droneNow = -1; droneLeft = 0; right = {}; left = {}; for (auto &t : tone) t.on = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* The second tube. It speaks with the first key of a phrase and ends with the last one: a player who only lifts his fingers for a moment does not stop blowing, so it waits a little.
 * HOLD: it goes on until HOLD is off or the DAW stops (`halted`: not every DAW sends "all notes off" then). Another tone, root or flute under it is bound, like the melody's notes.
 * 2 HANDS: the left hand plays it (`play`, `stop`), here it only ends when HOLD goes off. */
void DroehntProcessor::drone(int samples)
{
    const bool goes = value(HOLD) < .5f || halted;
    if (handsNow) { if (droneNow >= 0 && left.n == 0 && goes) { twin.b.noteOff(droneNow); droneNow = -1; } return; }
    const int t = whole(TONE), pipe = scales::pipe(whole(ROOT)), key = droneOf(instNow, octNow) + pipe + (t == T_FIFTH ? 7 : t == T_OCTAVE ? 12 : 0); const float vel = instNow == BASS ? .80f : .74f;
    if (t == T_OFF) { if (droneNow >= 0) twin.b.noteOff(droneNow); droneNow = -1; return; }
    if (right.n > 0) { droneLeft = (int)(.11 * getSampleRate()); if (droneNow < 0) { twin.b.pipe = pipe; twin.b.noteOn(key, vel, tubeFor(instNow, key, pipe)); droneNow = key; } }
    if (droneNow < 0) return;
    if (key != droneNow) { twin.b.pipe = pipe; twin.b.noteOn(key, vel, tubeFor(instNow, key, pipe)); droneNow = key; }
    if (right.n == 0 && goes && (droneLeft -= samples) <= 0) { twin.b.noteOff(droneNow); droneNow = -1; }
}
/* one line for each hand, bound: the last key wins, letting it go returns to the one still held */
void DroehntProcessor::Hand::press(Down d) { lift(d.note); if (n == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; n--; } held[n++] = d; solo = d.note; }
void DroehntProcessor::Hand::lift(int note) { int k = 0; for (int i = 0; i < n; i++) if (held[i].note != note) held[k++] = held[i]; n = k; }
/* SCALE: the key becomes a tone of the scale here, once, when it goes down; what already sounds keeps its tone */
void DroehntProcessor::play(int n, float v, int ch)
{
    if (tuning.skips(n)) return;
    halted = false;
    const bool on = value(SCALE) > .5f, lh = handsNow && n < SPLIT; const int root = whole(ROOT), shift = lh ? 0 : 12 * octNow, bottom = lh ? droneOf(instNow, octNow) : bottomOf(instNow) - shift, lowest = lh ? juce::jmin(28, bottom) + scales::pipe(root) : LOWEST + scales::pipe(root);      /* (lower than that is only a rumble) */
    const auto t = on ? scales::map(n, value(BLACK) > .5f ? scales::BLACK : scales::WHITE, whole(KIND), root, bottom, lowest, lh ? SPLIT - 12 : SPLIT) : scales::map(n - down() - (lh ? bottomOf(FLUTE) - droneOf(FLUTE, octNow) : shift) * (lh && instNow == BASS ? 0 : 1), scales::OFF, 0, 0, 0, lowest); tone[n] = t; if (!t.on) return;
    auto &pipes = lh ? twin.b : twin.a; auto &hand = lh ? left : right; pipes.pipe = scales::pipe(root); hand.press({ n, v, ch }); pipes.noteOn(t.key, v, tubeFor(instNow, t.key, pipes.pipe), ch); if (lh) droneNow = t.key; else drone(0);
}
void DroehntProcessor::stop(int n)
{
    if (!tone[n].on) return;
    tone[n].on = false; const bool lh = handsNow && n < SPLIT; auto &pipes = lh ? twin.b : twin.a; auto &hand = lh ? left : right;
    hand.lift(n); if (n != hand.solo) return;
    if (hand.n > 0) { const auto h = hand.held[hand.n - 1]; hand.solo = h.note; const auto &t = tone[h.note]; if (t.key != tone[n].key) pipes.noteOn(t.key, h.vel, tubeFor(instNow, t.key, pipes.pipe), h.ch); if (lh) droneNow = t.key; return; }
    hand.solo = -1; if (lh && value(HOLD) > .5f) return;      /* the drone stays for the right hand */
    pipes.noteOff(tone[n].key); if (lh) droneNow = -1;
}
void DroehntProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) twin.a.bend[ch] = twin.b.bend[ch] = 48 * x; else twin.a.bendAll = 2 * x; }      /* the melody bends, the drone stands */
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) twin.a.press[ch] = twin.b.press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void DroehntProcessor::render(float *l, float *r, int n)
{
    float a[2][32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int k = juce::jmin(n, untilControls); drone(k); twin.render(a[0], a[1], k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
        for (int i = 0; i < k; i++) {
            float x = a[0][i], y = a[1][i]; tape.run(x, y); vol += (to - vol) * .002f; x *= vol; y *= vol;
            /* both tubes and the room together may be loud: dsp/room.h, Brake. The bend at the top is only the last net */
            brake.run(x, y);
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; brake.clear(); tape.prepare((float)getSampleRate()); } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void DroehntProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    if (auto *h = getPlayHead()) if (const auto at = h->getPosition()) { if (rolls && !at->getIsPlaying()) halted = true; rolls = at->getIsPlaying(); }
    tuning.update(); choose(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); const bool blew = blower.take(m); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1) && !blew) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    /* what the picture shows */
    uint32_t t = 0; int f = -1; float hz = 0; const auto *x = al::Twin::sounding(twin.a), *y = al::Twin::sounding(twin.b); auto blown = [](const al::Solo *q) { return q ? juce::jlimit(0.f, 1.f, q->env * q->curDyn) : 0.f; };
    if (x && x->gate) { t |= 1u << (((x->key % 12) + 12) % 12); f = x->key - twin.a.pipe - bottomOf(instNow); if (f < 0) f = ((f % 12) + 12) % 12; hz = x->f; }
    if (handsNow && y && y->gate) t |= 1u << (((y->key % 12) + 12) % 12);
    const bool both = y && y->gate && twin.level > .02f; if (both && hz <= 0) hz = y->f;
    beatAt += (float)(n / getSampleRate()) * hz * (std::exp2(twin.now / 1200) - 1); beatAt -= std::floor(beatAt);
    tones = t; fingers = f; breathShown[0] = blown(x); breathShown[1] = blown(y) * juce::jmin(1.f, 1.4f * twin.level); beatShown = both ? std::cos(6.2832f * beatAt) : 0.f; droneShown = both;
}
void DroehntProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; bool named[NPARAM] {}; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) { v[s.p] = s.v; named[s.p] = true; }
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p) || named[p]) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void DroehntProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); blower.save(st); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void DroehntProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); blower.load(t); midiLearn.load(t, *this);
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *DroehntProcessor::createEditor() { return new DroehntEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DroehntProcessor(); }
