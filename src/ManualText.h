/* the offline manual of DROEHNT */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A drone flute: two tubes, one breath. One tube has finger holes and plays the melody, the other has none and hums along. Everything is calculated while you play.", "" },
    { 'H', "Your first drone in 10 seconds", "" },
    { 'R', "STEP 1 SCALE is on", "Middle C is the flute's lowest tone and the root. The white keys above it play the scale, tone by tone. Five white keys further it comes round again. The black keys are silent. Switch SCALE off for all twelve tones." },
    { 'R', "STEP 2 Hold a key", "Both tubes speak. The drone stays on its tone while you play on, and ends when you let go of everything." },
    { 'R', "STEP 3 Bind the notes", "Hold a key and press the next one: a finger opens or closes a hole. SLIDE makes it glide." },
    { 'R', "STEP 4 Go down to the root", "Now both tubes play the same tone and beat against each other. BEAT sets how fast. The burnt cells around the disc pulse with it." },
    { 'R', "STEP 5 Warble", "Hold the lowest tone: it rocks into its octave. WARBLE sets how much, the mod wheel does it on any tone." },
    { 'R', "STEP 6 Breathe", "BREATH under the finger holes: click it and choose what blows, aftertouch, mod wheel, breath controller (CC 2), CC 11, or Learn any other. Then it alone decides, from silence to full. AUTO: velocity, with pressure, CC 2 and CC 11 on top. Both tubes follow." },
    { 'H', "The drone", "" },
    { 'R', "OFF ROOT FIFTH OCTAVE", "What the second tube plays. Change it while it sounds." },
    { 'R', "HOLD", "The drone goes on without you. Switch it off, or stop your DAW, and it ends." },
    { 'R', "2 HANDS", "Your left hand plays the drone, your right hand the melody. From middle C up it is the melody, below it the drone, and the C an octave down is its lowest tone. HOLD keeps the left hand's last tone, so the hand is free again." },
    { 'H', "Breath and tape", "" },
    { 'R', "SAG", "The breath that has to build up first: off, light, medium, heavy. Every note comes a little late and in its own way. It remembers your choice." },
    { 'R', "TAPE", "Recorded on tape: warmer, darker, loud moments bend softly. No hiss, no crackle." },
    { 'H', "Two flutes", "" },
    { 'P', "Click DRONE FLUTE or BASS on the wood. The bass plays an octave lower and its drone is an E1, 41 Hz, and moves with the root. Small speakers only give you half of it.", "" },
    { 'R', "OCT", "0, -1 or -2: everything you play sounds that many octaves lower. With SCALE on nothing gets lost at the top, it only moves five white keys to the right for each octave. The drone goes down too, as far as the bass flute's." },
    { 'H', "Scale and root", "" },
    { 'P', "Click the middle of the disc for the scale, a tone around it for the root. The flute gets longer or shorter with the root, and the drone goes with it.", "" },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. The melody bends, the drone stands still.", "" },
    { 'H', "Another tuning", "" },
    { 'P', "DROEHNT follows M1CR0 and every other MTS-ESP master.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
