/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DROEHNT) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace dr_ui; using namespace drp; using juce::Colour;

/* the layout is that of tools/design/scene.py and assets.py */
namespace {
const Colour RESIN(0xff2fe0cc), HOT(0xff8ff7ea), GOLD(0xffe6cb94), PALE(0xff9c7c55), NIGHT(0xff05090a);      /* one light for everything that shines: turquoise resin; what is written is gold */
constexpr int rowK[13] = { AIR, WOOD, EDGE, LIFE, SLIDE, VOL, BEAT, VIB, RATE, WARBLE, ROOM, SIZE, DRONE };
const juce::Rectangle<int> DISPLAY(1162, 38, 294, 42), PREV(1162, 38, 46, 42), NEXT(1364, 38, 38, 42), SAVE(1400, 38, 56, 42), NAME(1208, 38, 156, 42);
const juce::Rectangle<float> DISC = juce::Rectangle<float>(250, 250).withCentre({ DISC_X, DISC_Y });
constexpr float RNOTE = 82.5f, RGLASS = 61, RDISC = 129;
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
inline void tap(const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; }
/* cuts one light out: `weight` says where it is its own (panel units); y0 = where the pictures begin */
template <class F> juce::Image cut(const pics::Rgb &a, const pics::Rgb &b, float s, float y0, juce::Rectangle<float> r, juce::Rectangle<float> &box, F weight)
{
    const int off = juce::roundToInt(y0 * s); const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, off, a.w, a.h }); auto im = pics::blank(juce::jmax(1, q.getWidth()), juce::jmax(1, q.getHeight())); box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
        const size_t i = (size_t)(((y + q.getY() - off) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue;
        const float on = sm(2, 22, (float)most) * weight(((float)(x + q.getX()) + .5f) / s, ((float)(y + q.getY()) + .5f) / s); const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); if (A8 < 1) continue;
        ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
    return im;
}
/* smooth noise for the grain of the caps */
inline float hash(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; }
inline float noise(float x, float y) { const float fx = std::floor(x), fy = std::floor(y), p = x - fx, q = y - fy, u = p * p * (3 - 2 * p), v = q * q * (3 - 2 * q); const int i = (int)fx, j = (int)fy; return (hash(i, j) * (1 - u) + hash(i + 1, j) * u) * (1 - v) + (hash(i, j + 1) * (1 - u) + hash(i + 1, j + 1) * u) * v; }
}
void Lamp::draw(juce::Graphics &g, float l, int w) const { if (l >= .004f && light[w].isValid()) exact(g, light[w], box.getPosition(), box.getWidth(), juce::jmin(1.0f, l)); }
bool Lamp::towards(float to, float dt, float up, float down)
{
    v += (to - v) * juce::jmin(1.0f, dt * (to > v ? up : down)); if (std::abs(v - to) < 0.004f) v = to;
    if (std::abs(v - shown) > 0.008f || (v == to && shown != to)) { shown = v; return true; } return false;
}

/* ---- the knobs */
Control::Shape Control::shape(int i)
{
    if (i == 12) return { BIG_X, BIG_Y, AXIS_X[12], AXIS_Y[12], 172, 118.8f, 70.6f, 24.3f, 60.6f, 4.8f, 372 };
    return { KNOB_X[i % 6], KNOB_Y[i / 6], AXIS_X[i], AXIS_Y[i], 74, 49.2f, 29.0f, 10.2f, 24.6f, 2.4f, 158 };
}
Control::Control(Panel &p, int i, int pr) : is(shape(i)), param(pr), panel(p), index(i) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ (float)is.side * .5f, (float)is.side * .5f }) < is.slice - 2; }
/* The slice and the cap stand still in their light, as rendered. What turns with the cap is what belongs to it: the grain of the wood, the wear, the pointer. The resin burns as far as the value goes. */
void Control::make(float v)
{
    drawn = v; madeFor = panel.px; const auto &S = panel.dark, &B = panel.lit; const int n = juce::roundToInt(is.side * panel.px); if (n < 4 || S.w < 4 || B.w < 4) return;
    constexpr float FLAT = .974f;      /* the camera looks down a little from the front: circles are that much lower than wide */
    const float half = (float)is.side * .5f, u = (float)is.side / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 960, turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), ax = is.ax - is.x, ay = is.ay - is.y, any = sm(0, .02f, v), big = is.cap / 29.0f, top = (is.to + is.from) * .5f, len = (is.to - is.from) * .5f;
    struct Hair { float x, y, c, s, l, a; } hair[9]; juce::Random r(param * 7919 + 13); for (auto &h : hair) { const float q = is.cap * .92f * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), (4 + 9 * r.nextFloat()) * big, .4f + .6f * r.nextFloat() }; }
    const float s1 = r.nextFloat() * 90, s2 = r.nextFloat() * 90, shade = .95f + .10f * r.nextFloat(), film = .5f + .5f * r.nextFloat(), k1 = 1 / std::pow(big, .55f); auto b = pics::blank(n, n);
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half, d = std::sqrt(dx * dx + dy * dy); if (d > half) continue;
            float k[3], q0[3], l[3]; const float X = (is.x + dx) * sx - .5f, Y = (is.y + dy) * sy - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
            const float cx = dx - ax, cy = (dy - ay) / FLAT, cd = std::sqrt(cx * cx + cy * cy); float mark = 0;
            if (cd < is.cap + 1) {
                const float qx = cx * cs + cy * sn, qy = cy * cs - cx * sn, on = 1 - sm(is.cap - 2.2f, is.cap, cd);
                const float g = .62f * noise(qx * .050f * k1 + s1 + .5f * noise(qy * .10f, s2), qy * .42f * k1 + s2) + .38f * noise(qx * .11f + s2, qy * 1.1f * k1 + s1); float m = shade * (1 + .24f * g), worn = 7 * juce::jmax(0.0f, g + .15f);
                for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, w = zx * h.c + zy * h.s, e = zy * h.c - zx * h.s; if (w > 0 && w < h.l) worn += 24 * h.a * std::exp(-e * e * 9) * (1 - w / h.l); }
                const float grease = noise(qx * .09f / big + s2, qy * .09f / big + s1); worn += 7 * film * grease * grease; const float tint[3] = { 1, .78f, .60f }; for (int z = 0; z < 3; z++) k[z] += (k[z] * m + worn * tint[z] - k[z]) * on;
                /* the pointer: a bar of resin let into the wood, bright in its middle */
                const float along = juce::jmax(0.0f, std::abs(-qy - top) - (len - is.half)), sd = std::sqrt(qx * qx + along * along) - is.half; mark = 1 - sm(-.45f, .45f, sd); const float rim = (1 - sm(.3f, 1.7f, sd)) * (1 - mark), core = sm(0, is.half * 1.1f, -sd); for (int z = 0; z < 3; z++) k[z] *= 1 - .6f * rim * on;
                const float deep[3] = { 14, 176, 158 }, hot[3] = { 128, 250, 234 }, halo = .30f * std::exp(-juce::jmax(0.0f, sd) / (2.6f * std::sqrt(big))) * on; const float throwOn[3] = { 6, 150, 134 }; for (int z = 0; z < 3; z++) { k[z] += throwOn[z] * halo; k[z] += (deep[z] + (hot[z] - deep[z]) * core - k[z]) * mark; } }
            /* the resin: from the lower left round to the value, a clean end in the ring itself, soft where its light only falls on the wood */
            const float at = (std::atan2(dx, -dy / FLAT) * 57.29578f + 135) / 270, away = std::abs(std::sqrt(dx * dx + dy * dy / (FLAT * FLAT)) - is.ring), soft = (.8f + 17 * sm(4 * big, 26 * big, away)) / (is.ring * 4.712f), on = any * sm(-soft, soft, v - at) * sm(-.06f, -.012f, at) * (1 - sm(half - 6, half - 1, d)) * (1 - mark);
            float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * on; most = juce::jmax(most, e); k[z] += e; }
            if (index == 12) for (int i = 3; i < 5; i++) { const float w = sm(30, 48, std::hypot(is.x + dx - BEAD_X[i], is.y + dy - BEAD_Y[i])); most *= w; if (w < 1 && d > is.slice) for (int z = 0; z < 3; z++) k[z] = q0[z] + (k[z] - q0[z]) * w; }      /* (the light of the two switches beside it is not its own) */
            const float A = juce::jmax(1 - sm(is.cap * 1.5f, is.cap * 1.5f + 2, d), juce::jmin(1.0f, most / 14)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); }
    }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.px) make(n);
    if (body.isValid()) exact(g, body, {}, (float)is.side, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(is.slice * 2, is.slice * 2), 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int i, int pr, int w) : index(i), param(pr), panel(p) { setBounds((int)BEAD_X[i] - 20, (int)BEAD_Y[i] - 20, w, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Bead::step(float dt) { if (lamp.towards(on() ? .95f : 0.0f, dt, 16, 16)) repaint(); }
bool Bead::on() const { return panel.proc.value(param) > .5f; }
void Bead::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown, 0); }
    const auto c = juce::Point<float>(BEAD_X[index] - (float)getX(), BEAD_Y[index] + 1 - (float)getY()); if (isMouseOver()) { g.setColour(GOLD.withAlpha(.60f)); g.drawEllipse(c.x - 13, c.y - 13, 26, 26, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

Word::Word(Panel &p, int i, int pr, int v) : index(i), param(pr), value(v), panel(p)
{
    static const int w[12] = { 62, 82, 84, 106, 60, 82, 106, 88, 60, 82, 80, 76 }; setBounds(juce::Rectangle<int>(w[i], 44).withCentre({ (int)WORD_X[i], (int)WORD_Y })); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[pr].name) + " " + shownAs(pr, (float)v)); }
bool Word::on() const { return panel.proc.whole(param) == value && !(param == TONE && panel.proc.value(HANDS) > .5f); }      /* (2 HANDS: the left hand says which tone) */
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) repaint(); }
void Word::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown, 0); }
    if (isMouseOver() && !on()) { g.setColour(RESIN.withAlpha(.55f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 26, 1.6f).translated(0, 14), .8f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(4), 6, 2); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } if (param == TONE && panel.proc.value(HANDS) > .5f) panel.choose(HANDS, 0); panel.choose(param, value); if (param == SAG) winsize::keep("sag", value); }

/* ---- the flute. There are two pictures of each: everything dark, and everything alight. */
/* the light around a word: round at its ends and thinning out, never a box */
static float shine(float x, float y, float hw, float hh, float soft) { const float d = std::hypot(juce::jmax(0.0f, std::abs(x) - hw), juce::jmax(0.0f, std::abs(y) - hh)), q = 1 - sm(1.5f, soft, d); return q * std::sqrt(q); }
void Wood::fit()
{
    const float s = (float)panel.dark.w / 1500.0f; struct Made { juce::Image im; juce::Rectangle<float> box; }; std::vector<Made> made((size_t)(2 * LAMPS));
    pics::each(2 * LAMPS, [&](int job) {
        const int l = job / 2, w = job % 2; auto &m = made[(size_t)job];
        const auto &a = w ? panel.bass : panel.dark, &b = w ? panel.bassLit : panel.lit; const float y0 = w ? STRIP_Y : 0;
        auto round = [&](float x, float y, float r0, float r1) { m.im = cut(a, b, s, y0, juce::Rectangle<float>(2 * r1, 2 * r1).withCentre({ x, y }), m.box, [=](float X, float Y) { return 1 - sm(r0, r1, std::hypot(X - x, Y - y)); }); };
        if (l < HOLES) round(DROP_X[l], DROP_Y[l], 14, 27);
        else if (l < MOUTHS) round(HOLE_X[l - HOLES], HOLE_Y[l - HOLES], 23, 37);
        else if (l < BORES) round(MOUTH_X[l - MOUTHS], MOUTH_Y[l - MOUTHS], 32, 54);
        else if (l < CELLS) round(BORE_X[l - BORES], BORE_Y[l - BORES], 46, 66);
        else if (l == CELLS) m.im = cut(a, b, s, y0, { 404, 100, 640, 290 }, m.box, [](float X, float Y) {
            float q = sm(125, 130, std::hypot(X - DISC_X, (Y - DISC_Y) / .974f)) * (1 - sm(1000, 1040, X)) * sm(404, 414, X); for (int i = 0; i < 3; i++) q *= sm(22, 28, std::hypot(X - HOLE_X[i], Y - HOLE_Y[i])); const float nx = std::abs(X - NAME_X[0]), ny = std::abs(Y - NAME_Y); return q * juce::jmax(sm(84, 100, nx), sm(16, 26, ny)); });
        else { const bool name = l < OCTS; const float x = name ? NAME_X[l - NAMES] : OCT_X[l - OCTS], y = name ? NAME_Y : OCT_Y, hw = l == NAMES ? 80.0f : name ? 32.0f : 13.0f, soft = name ? 18.0f : 12.0f; m.im = cut(a, b, s, y0, juce::Rectangle<float>(2 * (hw + soft) + 4, name ? 64.0f : 48.0f).withCentre({ x, y }), m.box, [=](float X, float Y) { return shine(X - x, Y - y, hw, name ? 11.0f : 9.0f, soft); }); } });
    for (int i = 0; i < LAMPS; i++) for (int w = 0; w < 2; w++) if (auto &m = made[(size_t)(2 * i + w)]; m.im.isValid()) { lamp[i].light[w] = pics::finished(m.im); lamp[i].box = m.box; }
    strip = pics::finished(pics::image(panel.bass));
    for (auto *b : panel.beads) { const float x = BEAD_X[b->index], y = BEAD_Y[b->index]; b->lamp.light[0] = pics::finished(cut(panel.dark, panel.lit, s, 0, juce::Rectangle<float>(40, 40).withCentre({ x, y }), b->lamp.box, [=](float X, float Y) { return 1 - sm(11, 19.5f, std::hypot(X - x, Y - y)); })); }
    for (auto *w : panel.words) { const float x = WORD_X[w->index], hw = (float)w->getWidth() * .5f; w->lamp.light[0] = pics::finished(cut(panel.dark, panel.lit, s, 0, w->getBounds().toFloat(), w->lamp.box, [=](float X, float Y) { return shine(X - x, Y - WORD_Y, hw - 14, 6, 13); })); }
}
int Wood::who(juce::Point<int> p) { if (std::abs((float)p.y - NAME_Y) > 21) return -1; if (std::abs((float)p.x - NAME_X[0]) < 88) return 0; return std::abs((float)p.x - NAME_X[1]) < 40 ? 1 : -1; }
int Wood::octave(juce::Point<int> p) { if (std::abs((float)p.y - OCT_Y) > 21) return -1; for (int i = 0; i < 3; i++) if (std::abs((float)p.x - OCT_X[i]) < 23.5f) return i; return -1; }
/* six holes, opened from the open end up: E none, G one, A two, B three, D five, the octave all; what lies between is a hole covered by half */
float Wood::open(int semi, int hole) { static const float O[13] = { 0, .45f, .75f, 1, 1.5f, 2, 2.5f, 3, 3.5f, 4.3f, 5, 5.5f, 6 }; const int q = semi > 0 && semi % 12 == 0 ? 12 : ((semi % 12) + 12) % 12; return juce::jlimit(0.0f, 1.0f, O[q] - (float)(5 - hole)); }
Wood::Place Wood::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - DISC_X, y = ((float)p.y - DISC_Y) / .974f, r = std::hypot(x, y); if (r < RGLASS) return GLASS; if (r > RDISC) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Wood::set(int pr, int v) { panel.choose(pr, v); }
void Wood::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int h = at == NOWHERE ? (octave(e.getPosition()) >= 0 ? 10 + octave(e.getPosition()) : who(e.getPosition())) : at == GLASS ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say(shownAs(KIND, panel.proc.value(KIND)), 900); else if (h >= 10) panel.say("OCT   " + shownAs(OCT, (float)(h - 10)), 900); else if (h >= 0) panel.say(instName(h), 900);
}
void Wood::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Wood::menu()
{
    juce::PopupMenu m; const int now = panel.proc.whole(KIND); for (int i = 0; i < scales::NSCALES; i++) { juce::String t; for (int c : scales::SCALES[i].st) t << noteName(panel.proc.whole(ROOT) + c) << " "; juce::PopupMenu::Item it(shownAs(KIND, (float)i)); it.itemID = 1 + i; it.isTicked = i == now; it.shortcutKeyDescription = t.trim(); m.addItem(it); }
    juce::Component::SafePointer<Wood> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)DISC_X, (int)DISC_Y }))), [me](int r) { if (me != nullptr && r > 0) me->set(KIND, r - 1); });
}
void Wood::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == GLASS ? KIND : at == RING ? ROOT : octave(e.getPosition()) >= 0 ? OCT : INST)); return; }
    if (at == GLASS) menu(); else if (at == RING) set(ROOT, root); else if (const int o = octave(e.getPosition()); o >= 0) set(OCT, o); else if (const int i = who(e.getPosition()); i >= 0) set(INST, i);
}
void Wood::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == GLASS ? KIND : ROOT, n = pr == KIND ? scales::NSCALES : 12; set(pr, ((panel.proc.whole(pr) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Wood::light(int i, float to, float dt, float up, float down) { if (lamp[i].towards(to, dt, up, down)) repaint(lamp[i].box.getSmallestIntegerContainer().expanded(1)); }
void Wood::step(float dt)
{
    const bool alive = panel.quiet < .6f; const int inst = panel.proc.whole(INST), f = alive ? panel.proc.fingered() : -1, root = panel.proc.whole(ROOT); const auto &sc = scales::SCALES[panel.proc.whole(KIND)]; const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = alive ? panel.proc.sounding() : 0; uint32_t in = 0;
    if (mix < 0) mix = (float)inst; else if (std::abs(mix - (float)inst) > 1e-4f) { mix = inst ? juce::jmin(1.0f, mix + dt * 4.5f) : juce::jmax(0.0f, mix - dt * 4.5f); repaint(0, (int)STRIP_Y - 1, 1500, (int)STRIP_H + 2); }      /* one flute becomes the other */
    for (int c : sc.st) in |= 1u << ((root + c) % 12);
    for (int i = 0; i < 12; i++) light(DROPS + i, (now >> i & 1) ? 1.0f : (in >> i & 1) ? (on ? (i == root ? .86f : .70f) : 0.10f) : 0.0f, dt, 22, 6);
    float br[2]; for (int i = 0; i < 2; i++) br[i] = alive ? panel.proc.breathOf(i) : 0.0f; const float most = juce::jmax(br[0], br[1]);
    for (int i = 0; i < 6; i++) light(HOLES + i, f < 0 ? 0.0f : open(f, i) * juce::jmin(1.0f, .45f + .75f * br[0]), dt, 26, 9);
    for (int i = 0; i < 2; i++) { const float to = juce::jmin(1.0f, 1.25f * br[i]); light(MOUTHS + i, to, dt, 24, 7); light(BORES + i, to, dt, 14, 5); }
    const float pulse = alive && panel.proc.droning() ? .5f + .5f * panel.proc.beating() : .45f; light(CELLS, juce::jmin(1.0f, most * (.22f + 1.05f * pulse)), dt, 18, 9);
    for (int i = 0; i < 2; i++) light(NAMES + i, i == inst ? 1.0f : 0.0f, dt, 14, 8);
    for (int i = 0; i < 3; i++) light(OCTS + i, i == panel.proc.whole(OCT) ? 1.0f : 0.0f, dt, 14, 8);
    const int d = root + 16 * panel.proc.whole(KIND) + (on ? 4096 : 0); if (d != seenDisc) { seenDisc = d; repaint(DISC.getSmallestIntegerContainer()); }
}
void Wood::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); const float w = juce::jlimit(0.0f, 1.0f, mix);
    if (w > .002f && strip.isValid() && clip.getBottom() > STRIP_Y && clip.getY() < STRIP_Y + STRIP_H) { const float k = (float)panel.dark.w / 1500.0f; exact(g, strip, { 0, (float)juce::roundToInt(STRIP_Y * k) / k }, 1500, w); }
    for (int i = 0; i < LAMPS; i++) { auto &l = lamp[i]; if (l.shown < 0.004f || !clip.toFloat().intersects(l.box)) continue; if (w < .998f) l.draw(g, l.shown * (1 - w), 0); if (w > .002f) l.draw(g, l.shown * w, 1); }
    if (!clip.toFloat().intersects(DISC)) return;
    /* on the disc: the scale's tones bright, the others pale, a ring around the root */
    const auto &sc = scales::SCALES[panel.proc.whole(KIND)]; const int root = panel.proc.whole(ROOT); const bool on = panel.proc.value(SCALE) > .5f; uint32_t in = 0; for (int c : sc.st) in |= 1u << ((root + c) % 12); auto place = [](int i) { const float a = (float)i * juce::MathConstants<float>::twoPi / 12; return juce::Point<float>(DISC_X + RNOTE * std::sin(a), DISC_Y - RNOTE * .974f * std::cos(a)); };
    auto gold = [&](const juce::String &t, juce::Point<float> c, float h, float kern, Colour col, float most = 1e6f) { g.setColour(juce::Colours::black.withAlpha(.55f * col.getFloatAlpha())); panel.write(g, t, c.translated(-.7f, -.8f), h, kern, most); g.setColour(col); panel.write(g, t, c, h, kern, most); };      /* let into the wood: its upper edge lies in the shade */
    for (int i = 0; i < 12; i++) { const bool yes = !on || (in >> i & 1); gold(noteName(i), place(i), yes ? 17.5f : 15.5f, .01f, yes ? GOLD.brighter(.25f).withMultipliedAlpha(on ? 1.0f : .80f) : PALE.withAlpha(.85f)); }
    { const auto c = place(root); const float r = juce::String(noteName(root)).length() > 1 ? 14.5f : 12.5f; g.setColour(GOLD.brighter(.2f)); g.drawEllipse(c.x - r, c.y - r, 2 * r, 2 * r, 1.6f); }
    panel.hotText(g, on ? "PENTA" : "ALL", { DISC_X, DISC_Y - 13 }, 31, .045f, 1, 104); gold(on ? sc.name : "TWELVE", { DISC_X, DISC_Y + 12 }, 18, .075f, GOLD.brighter(.25f), 100); gold("ON " + juce::String(noteName(root)), { DISC_X, DISC_Y + 32 }, 16, .05f, GOLD.brighter(.25f));
}

Breath::Breath(Panel &p) : swtd::BreathKey(p.proc.blower, "WHAT BLOWS THE FLUTE"), panel(p) {}
void Breath::draw(juce::Graphics &g, const juce::String &says, float level, bool over)
{
    const auto f = panel.font(23, .05f); const float a = juce::GlyphArrangement::getStringWidth(f, "BREATH"), b = juce::GlyphArrangement::getStringWidth(f, says), gap = 12, x = ((float)getWidth() - a - gap - b) * .5f, y = 16;
    g.setColour(Colour(0xff1a0f08).withAlpha(over ? 1.f : .92f)); for (float d : { -.3f, .3f }) panel.write(g, "BREATH", { x + a * .5f + d, y }, 23, .05f); panel.hotText(g, says, { x + a + gap + b * .5f, y }, 23, .05f, 1, b);
    if (level >= 0) thread(g, { (float)getWidth() * .5f - 90, y + 17, 180, 2 }, level, Colour(0xff1a0f08).withAlpha(.45f), RESIN, HOT);
}
Panel::Panel(DroehntProcessor &p) : proc(p), wood(*this), blows(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("AlegreyaDroehnt_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    wood.setBounds(0, 0, W, (int)(STRIP_Y + STRIP_H) + 2); addAndMakeVisible(wood);
    auto bead = [&](int pr, int w) { addAndMakeVisible(beads.add(new Bead(*this, beads.size(), pr, w))); }; bead(SCALE, 92); bead(BLACK, 142); bead(MPE, 80); bead(HOLD, 88); bead(HANDS, 112);
    for (int i = 0; i < 13; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); const auto s = Control::shape(i); c->setBounds(juce::roundToInt(s.x) - s.side / 2, juce::roundToInt(s.y) - s.side / 2, s.side, s.side); addAndMakeVisible(c); }
    for (int i = 0; i < 12; i++) addAndMakeVisible(words.add(new Word(*this, i, i < 4 ? TONE : i < 8 ? SAG : TAPE, i % 4)));
    help.withZoom().withManual(kManual, juce::String::fromUTF8("DR\xc3\x96HNT")); help.setBounds(318, 45, 28, 28); addAndMakeVisible(help); kofi.setBounds(354, 45, 28, 28); addAndMakeVisible(kofi);
    blows.setBounds(1097 - 150, 334, 300, 44); addAndMakeVisible(blows);
    entry.setBounds(NAME.reduced(2, 5)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", RESIN.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff071312)); entry.setColour(juce::TextEditor::outlineColourId, RESIN.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, RESIN); entry.setColour(juce::TextEditor::textColourId, HOT); entry.setColour(juce::TextEditor::highlightColourId, RESIN.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); entry.toFront(false);
    startTimerHz(60);
}
/* the drone, and the knobs in four groups: a click on their names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v { { { 24, 446, 374, 488 }, { 156, 456, 108, 34 } } }; for (int row = 0; row < 2; row++) for (int q = 0; q < 6; q += 3) { const float x = KNOB_X[q] - 79, w = KNOB_X[q + 2] - KNOB_X[q] + 158, y = KNOB_Y[row]; v.push_back({ { x, y - 112, w, 196 }, { x + 4, y - 108, w - 8, 25 } }); }
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H), sh = at(STRIP_H);
    pics::each(4, [&](int i) { if (i == 0) dark = pics::sized("panel_jpg", w, h); else if (i == 1) lit = pics::sized("lit_jpg", w, h); else if (i == 2) bass = pics::sized("bass_jpg", w, sh); else bassLit = pics::sized("basslit_jpg", w, sh); });
    wood.fit(); back = pics::finished(pics::image(dark)); for (auto *k : controls) k->drawn = -1; repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .318f * h); a.draw(g);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float level, float most) const
{
    const float w0 = juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; if (w0 > most) h *= most / w0; const float w = juce::jmin(w0, most);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 18; const juce::String key = t + "/" + juce::String(h, 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((w + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setColour(juce::Colours::white); write(q, t, { (float)gw / k * .5f, (float)gh / k * .5f }, h, kern); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> o((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)o.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += o[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : o) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += o[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += o[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .60f : .85f); } }; blur(1.8f * k); blur(5.2f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 14 / 255), (uint8_t)(v * 190 / 255), (uint8_t)(v * 172 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(c));
    g.setColour(HOT.withAlpha(level)); write(g, t, c, h, kern, w + 1);
}
void Panel::paint(juce::Graphics &g)
{
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(NIGHT);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().getCentre(), 24, 0.06f, 1, (float)NAME.getWidth() - 4);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(RESIN.withAlpha(.040f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(HOT); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat().getCentre().translated(-3, 0), 17, 0.03f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int pr, int v)
{
    auto *p = proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    say(pr == INST || pr == KIND ? shownAs(pr, (float)v) : (pr == TONE ? juce::String("DRONE") : juce::String(DEF[pr].name)) + "   " + shownAs(pr, (float)v));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are gold like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(RESIN.withAlpha(.30f)); g.fillEllipse(c); }
    g.setColour(GOLD.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) p->write(g, "?", c.getCentre(), 18, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(RESIN.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(GOLD.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    if (const int b = proc.beat(); b != beatSeen) { beatSeen = b; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    wood.step(dt); blows.tick(); for (auto *w : words) w->step(dt); for (auto *b : beads) b->step(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

DroehntEditor::DroehntEditor(DroehntProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, HOT, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "droehnt", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<dr_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<dr_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (auto *w = dynamic_cast<dr_ui::Word *>(&c)) f.label = DEF[w->param].name;
        else if (&c == &panel.wood) f.label = Wood::onDisc(at) != Wood::NOWHERE ? "THE DISC" : Wood::octave(at) >= 0 ? "OCT" : "THE FLUTE";
        else if (&c == &panel.blows) f.label = "BREATH";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("DROEHNT", false);
    if (welcome::pending("DROEHNT")) {
        welcome::Card::Info i; i.plugin = "DROEHNT"; i.title = juce::String::fromUTF8("DR\xc3\x96HNT"); i.signature = { "LOW THUNDER", "FOG IN THE VALLEY", "BY THE FIRE" }; i.glow = RESIN;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<DroehntEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
DroehntEditor::~DroehntEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double DroehntEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void DroehntEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void DroehntEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
