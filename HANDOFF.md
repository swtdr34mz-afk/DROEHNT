# HANDOFF - DRÖHNT (drone flute: two tubes, one breath, all calculated). In the DAW and in files: DROEHNT

## State (26.12.2026)
- Both sounds approved (`tools/demo.py`, `tools/demo_bass.py`), they must stay as they are. Look approved (draft 1), then HOLD, 2 HANDS, SAG and TAPE were asked for and found their places.
- 1.0 is out since 26.12.2026, with homepage card, manual and Discord post. Nothing is open here.
- The words for the manual page lie in the homepage repo (`tools/manuals/content.py`, `M['droehnt']`), its pictures come from `dr_test DIR panel` (play.png).

## Decisions
- INIT = listening example 1. SAG and TAPE start OFF, because the approved sound has neither (the other wind instruments start with MEDIUM / LIGHT). SAG is remembered on the computer (`winsize::kept("sag")`).
- SCALE on: middle C is the flute's lowest tone and the root, white keys tone by tone (BLACK KEYS: the five black ones). The BASS sounds an octave lower on the same keys, also with SCALE off.
- OCT (0, -1, -2; asked for 26.12. as "like LOW SPLIT, but call it OCT"): shifts every key, no split point, because with SCALE on five white keys to the right play the old tones again. The drone goes along down to E1 (`droneOf`). Below E2 the big tube plays (`tubeFor`, `across`), below E1 the overtones are lifted (`deep` in `sheet`). LOWEST = E0.
- The drone speaks with the first key of a phrase and waits 110 ms after the last one, so small gaps do not break it. HOLD: goes on until the switch, "all notes off" or the end of the DAW's transport (`halted`); nothing ever sounds by itself. The wheel's bend moves the melody only.
- 2 HANDS: middle C (60) and above is the melody; below it the left hand plays the second tube, C an octave down = the drone's lowest tone. Then no drone word is lit; a click on one leaves the mode.
- WARBLE: by itself on the lowest tone only, the mod wheel on any tone. No sneeze here.
- BEAT is in cents, the bass gets twice as many (`beatOf`). The drone gets no near-wall reflections (they swallowed its ground tone by 15 dB).

- The brake (`Brake` in `dsp/room.h`): the only limiter, at the very end, 8 ms ahead, holds the loudest peak for 60 ms. A fast one (0.4 ms) cracked at every loud low wave (-25 dB, louder than the tone's own overtones), worst with drone, ROOM and SIZE up. Never put a fast one back, also not inside the engine. TAPE's filters go along while it is OFF, otherwise switching it on cracks. `dr_test` checks both, and turns every knob under a low tone.

## Code
- `dsp/droehnt.h`: HATSCHI's player with a cedar tube, `Twin` at its end ties the second tube to the first one's breath. `dsp/scales.h`, `dsp/tape.h` (from PEQUOD).
- `src/PluginProcessor`: `Hand` (two bound lines), `drone()`, `play()`. `src/PluginEditor`: `Control` (slice and cap stand still in their light; grain, wear and pointer turn), `Lamp` (a light cut out of the lit picture), `Wood` (flute, disc), `Word`, `Bead`.
- Pictures: `tools/design/scene.py` (Blender), all shares by pushing a branch `art/...` (workflow art, about 5 minutes; `gh run download`, copy all .exr into one folder), then `tools/design/assets.py DIR res/gui` writes the four pictures and `src/Keys.h`. Four pictures: panel and lit, and the strip with the walnut flute dark and lit.
- The owner's photos of flutes were templates only, never put them here.

## Tests
- `cmake -B build-tools -G Ninja -DDR_TOOLS=ON -DDR_FORMATS=VST3`, target `dr_test`, `xvfb-run -a .../dr_test DIR` (all) or `DIR panel` (pictures only); `paint_bench` for the drawing time.
- The engine alone: `tools/build.sh`, `demo.py OUT.wav`, `demo_bass.py OUT.wav`.

## BREATH (January 2027)
- What blows: AUTO (as before, same sound), aftertouch, or one CC alone from silence to full, with Learn. Shared code: `common/SwtdBreath.h`, test `common/tools/breath_test.h`. Kept with the project (property `breath`), not a parameter, not part of a sound.
- The switch is burnt into the wood under the finger holes. Both tubes fall silent with it, with HOLD the drone hums on. With a chosen CC the breath does not run out by itself (`ebb`).
- Approved on 1 January 2027, released together with the other seven wind instruments (one shared Discord post).
