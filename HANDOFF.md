# HANDOFF - DRÖHNT (drone flute: two tubes, one breath, all calculated)

## State (26.12.2026)
- DRONE FLUTE (inst 1, root E3): sound approved exactly as in listening example 1. It is the default and must stay bit for bit (`tools/demo.py`).
- BASS DRONE FLUTE (inst 2, asked for by the owner as a second, extremely low one): melody from E2, drone E1 (41 Hz). Listening example 2 (`tools/demo_bass.py`) waits for the verdict.
- No plugin, no GUI, no workflows yet. The owner sent three photos of double flutes for the look (cherry wood with two dark blocks and leather straps; black carved one with golden blocks; dark walnut with both bores open at the end). Foreign photos: templates only, never put them here.

## Decisions so far
- Player from HATSCHI, note changes untouched, no sneeze. Colour: cedar block flute, root E3, minor pentatonic open, other keys cross-fingered.
- `Twin` in `dsp/droehnt.h`: melody tube `a`, drone tube `b`. b takes over a's breath, sag, vibrato and pressure (`share`), `beat` = cents apart, closer when blown harder.
- The drone gets no near-wall reflections (`walls = 0`): on a tone that never moves they swallowed the ground tone by 15 dB.
- WARBLE: the lowest tone rocks into its octave.

## Next
1. Verdict on the bass. One guard behind the sum of both tubes in the plugin (the sum peaks at 1.15). 2. Workflows, VERSION and CHANGES.md on main first (see plugin standard, section 5). 3. GUI draft. 4. Plugin from HATSCHI's `src/`.
- Ideas: DRONE tone (root / fifth / octave / off), BEAT, own scales, warble on the wheel.
