# HANDOFF - DRÖHNT (drone flute: two tubes, one breath, all calculated)

## State (26.12.2026)
- Sound core and listening example 1 are ready, waiting for the owner's verdict. No plugin, no GUI, no workflows yet.

## Decisions so far (proposals, not approved yet)
- Player from HATSCHI, note changes untouched, no sneeze. Colour: cedar block flute, root E3, minor pentatonic open, other keys cross-fingered.
- `Twin` in `dsp/droehnt.h`: melody tube `a`, drone tube `b`. b takes over a's breath, sag, vibrato and pressure (`share`), `beat` = cents apart, closer when blown harder.
- The drone gets no near-wall reflections (`walls = 0`): on a tone that never moves they swallowed the ground tone by 15 dB.
- WARBLE: the lowest tone rocks into its octave.

## Next
1. Verdict on the sound. 2. Workflows, VERSION and CHANGES.md on main first (see plugin standard, section 5). 3. GUI draft. 4. Plugin from HATSCHI's `src/`.
- Ideas: DRONE tone (root / fifth / octave / off), BEAT, own scales, warble on the wheel.
