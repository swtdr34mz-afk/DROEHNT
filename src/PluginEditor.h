/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DROEHNT) */
/* A double flute from very near, on dark tooled leather: thirteen knobs on slices of a branch, one ring of each let in with turquoise resin; the disc of the scales; two flutes, cherry and walnut.
 * Everything is one rendered picture (tools/design/scene.py); light from inside shows what sounds and what is set: the finger holes, the breath in both tubes,
 * and the burnt cells around the disc, which pulse as the two tubes beat against each other. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace dr_ui {
class Panel;
/* one light: cut out of the lit picture, laid over the dark one, as strong as it shines; twice, if it lies on the flute (there are two flutes) */
struct Lamp { juce::Image light[2]; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level, int which) const; bool towards(float to, float dt, float up, float down); };
class Control : public juce::Component      /* a knob, and the resin in its slice, alight as far as it is turned */
{
public:
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    struct Shape { float x, y, ax, ay, slice, ring, cap, from, to, half; int side; };      /* the middle of the slice and of the cap, their radii, the pointer; panel units */
    static Shape shape(int index); const Shape is; const int param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; const int index; float start = 0; bool open = false; swtd::Grip grip; juce::Image body; double madeFor = 0;
};
class Bead : public juce::Component         /* a switch: a drop of resin, alight when it is on */
{
public:
    Bead(Panel &p, int index, int param, int width);
    void paint(juce::Graphics &) override; void step(float dt);
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int index, param; Lamp lamp;
private:
    Panel &panel;
};
class Word : public juce::Component         /* the drone's tone, SAG, TAPE: one of four words glows */
{
public:
    Word(Panel &p, int index, int param, int value);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt);
    bool on() const; const int index, param, value; Lamp lamp;
private:
    Panel &panel;
};
class Wood : public juce::Component         /* the flute with its disc: what is clicked, what is lit */
{
public:
    explicit Wood(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return who({ x, y }) >= 0 || octave({ x, y }) >= 0 || onDisc({ x, y }) != NOWHERE; }
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit();                              /* cuts out every light, at the screen's pixels */
    static int who(juce::Point<int>);        /* the flute's name there: 0 DRONE FLUTE, 1 BASS, -1: beside them */
    static int octave(juce::Point<int>);     /* OCT: 0, 1, 2 octaves down, -1: beside the figures */
    enum Place { NOWHERE, GLASS, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    enum { DROPS = 0, HOLES = 12, MOUTHS = 18, BORES = 20, CELLS = 22, NAMES = 23, OCTS = 25, LAMPS = 28 };
    float lampAt(int i) const { return lamp[i].v; }
    float other() const { return mix; }      /* 0: cherry, 1: walnut */
    static float open(int semitone, int hole);                   /* how far a finger hole is open for this tone, 0 to 1 */
private:
    void menu(); void set(int param, int v); void light(int i, float to, float dt, float up, float down);
    Panel &panel; Lamp lamp[LAMPS]; juce::Image strip; float mix = -1; int hover = -1, seenDisc = -1;
};
class Breath : public swtd::BreathKey      /* what blows the flute: burnt into the wood under the finger holes, and a thread of light as long as the breath that comes in */
{
public:
    explicit Breath(Panel &);
private:
    void draw(juce::Graphics &, const juce::String &says, float level, bool over) override;
    Panel &panel;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(DroehntProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int param, int v);
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float level, float most = 1e6f) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    DroehntProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads; juce::OwnedArray<Word> words;
    Wood wood;
    float quiet = 0;                                                    /* seconds since the host last asked for sound */
    Breath blows;
    Cup kofi; Help help { "droehnt" };
    juce::Image back; pics::Rgb dark, lit, bass, bassLit; double px = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; int beatSeen = -1;
};
}
class DroehntEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DroehntEditor(DroehntProcessor &);
    ~DroehntEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff05090a)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    dr_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    DroehntProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DroehntEditor)
};
