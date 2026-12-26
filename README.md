# DRÖHNT

A drone flute plugin: two tubes, one breath. One tube has finger holes and plays the melody, the other hums along and beats against it. Two flutes, one of them a bass whose drone goes down to 31 Hz, eight pentatonic scales, and a mode for two hands. Everything is calculated while you play, there are no samples inside.

VST3 for Windows, VST3 / AU / Standalone for Mac, VST3 / LV2 / Standalone for Linux.

![The panel](docs/panel.png)

Build it: `git clone --recursive`, then `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.

## The fonts

Alegreya Sans SC and Dela Gothic One, both SIL Open Font License (`tools/design/fonts`, `res/gui`).
