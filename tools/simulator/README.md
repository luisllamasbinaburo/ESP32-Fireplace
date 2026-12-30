# Fireplace simulator

Build from the repository root with CMake and a C++17 compiler.

~~~powershell
cmake -S . -B build
cmake --build build --config Release
./build/tools/simulator/Release/scene_sim.exe tools/simulator/frames
~~~

On Windows, Fireplace.exe opens the interactive scene. Press Z to stoke, X to change colour, Space to pause, the arrows to tilt and Esc to quit.

For the full export, run the following command from the root with ImageMagick 7 on PATH.

~~~powershell
./tools/simulator/make_images.ps1
~~~

- The exporter advances the firmware renderer by 50 ms per frame.
- It tilts the fire from side to side between 1.2 and 3.6 seconds and simulates a tap on A at 3.9 seconds.
- It converts RGB565 to RGB888 and adds a simulated enclosure.
- ImageMagick encodes demo.gif and fireplace.gif and converts the four stills to PNG in docs/images.
