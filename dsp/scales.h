/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of the scale come out of the keyboard. All have five tones, like the open holes of the flute. Semitones from the root.
 * The flute follows the root: players take a longer or shorter one for another key, so the root always is the tone with all holes closed, and the drone sits on it. */
#pragma once
namespace scales
{
enum { OFF, WHITE, BLACK };   /* every key its own tone / the white keys are the scale, tone by tone / the five black keys are the five tones */
struct Scale { const char *name; int st[5]; };
static const Scale SCALES[] = {
    {"MINOR", {0, 3, 5, 7, 10}},    /* exactly the open holes */
    {"MAJOR", {0, 2, 4, 7, 9}},
    {"OPEN",  {0, 2, 5, 7, 10}},    /* neither major nor minor: floats over the drone */
    {"DORIC", {0, 3, 5, 7, 9}},     /* minor with a bright sixth */
    {"DARK",  {0, 3, 5, 8, 10}},    /* no fifth, it leans on the drone */
    {"BLUES", {0, 3, 5, 6, 10}},
    {"EAST",  {0, 1, 5, 7, 8}},
    {"COLD",  {0, 2, 3, 7, 8}},
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0]));
struct Tone { bool on; int key; int degree; };
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
/* how much longer (-) or shorter (+) than the usual flute in E, semitones: root 0..11 (C..B) -> -5..+6 */
inline int pipe(int root) { const int d = ((root - 4) % 12 + 12) % 12; return d > 6 ? d - 12 : d; }
/* bottom = the flute's lowest tone: `first`, middle C (or the black key beside it), plays it; the left hand starts an octave further down. Nothing below `floor`: there an octave comes back */
inline Tone map(int key, int mode, int scale, int root, int bottom, int floor = 0, int first = 60) {
    auto up = [floor](int k) { while (k < floor) k += 12; return k; };
    if (mode == OFF) return {true, up(key), -1};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const Scale &s = SCALES[scale]; const int oct = floorDiv(key, 12), c = floorDiv(first, 12), base = bottom + pipe(root), n = (mode == WHITE ? W : B)[key - 12 * oct]; if (n < 0) return {false, key, -1};
    if (mode == BLACK) return {true, up(base + 12 * (oct - c) + s.st[n]), n};
    const int step = 7 * (oct - c) + n, o = floorDiv(step, 5); return {true, up(base + 12 * o + s.st[step - 5 * o]), step - 5 * o};
}
}
