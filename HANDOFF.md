# HANDOFF - DRÖHNT (drone flute: two tubes, one breath, all calculated)

## State (26.12.2026)
- DRONE FLUTE (inst 1, root E3): sound approved exactly as in listening example 1. It is the default and must stay bit for bit (`tools/demo.py`).
- BASS DRONE FLUTE (inst 2, asked for by the owner as a second, extremely low one): melody from E2, drone E1 (41 Hz). Sound approved (listening example 2, `tools/demo_bass.py`), keep it bit for bit.
- GUI draft 1 (`docs/draft.png`, `docs/draft-bass.png`) waits for the verdict. No plugin, no workflows yet. The owner sent three photos of double flutes for the look (cherry wood with two dark blocks and leather straps; black carved one with golden blocks; dark walnut with both bores open at the end). Foreign photos: templates only, never put them here.

## Decisions so far
- Player from HATSCHI, note changes untouched, no sneeze. Colour: cedar block flute, root E3, minor pentatonic open, other keys cross-fingered.
- `Twin` in `dsp/droehnt.h`: melody tube `a`, drone tube `b`. b takes over a's breath, sag, vibrato and pressure (`share`), `beat` = cents apart, closer when blown harder.
- The drone gets no near-wall reflections (`walls = 0`): on a tone that never moves they swallowed the ground tone by 15 dB.
- WARBLE: the lowest tone rocks into its octave.

## Look (draft 1)
- Cherry double flute from very near on tooled petrol leather; every knob on a slice of a branch, one ring let in with turquoise resin = the value. One glowing colour: turquoise.
- The burnt cells around the disc are the interference of two sources (the two tubes): they shall pulse with the beat of the two tubes. Finger holes show the fingering, sound holes and bores glow with the breath.
- BASS: only the flute's region changes (walnut, golden blocks); leather, slices and straps stay the same.
- Controls: DRONE (big) with OFF ROOT FIFTH OCTAVE; AIR WOOD EDGE LIFE SLIDE VOLUME / BEAT VIBRATO RATE WARBLE ROOM SIZE; SCALE, BLACK KEYS, HOLD, MPE; the disc = scale and root; DRONE FLUTE / BASS on the wood.
- `tools/design`: `scene.py OUT 100 56 look` (about 5 min), `scene.py OUT 100 56 look-bass 0 60 1500 400 _t`, then `draft.py look.exr OUT.png [bass look-bass_t.exr]`. maps.py = wood and slices by numbers. Needs bpy 5.3.1, scipy, opencv, OpenEXR.

## Next
1. Verdict on the draft. 2. Workflows, VERSION and CHANGES.md on main first (plugin standard, section 5). 3. Plugin from HATSCHI's `src/`; one guard behind the sum of both tubes (it peaks at 1.15). 4. Windows test build.
- To build in the engine: DRONE tone (off / root / fifth / octave), HOLD, own scales, warble on the wheel.
