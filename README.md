# ESP32-Fireplace

A pocket fireplace for the M5StickC Plus. Sparks drift up through a brick arch as the flames light up two crossed logs.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="Fireplace running in a simulated M5StickC Plus"></p>

[Watch the eight-second loop without the bezel](docs/images/fireplace.gif)

![ESP32](https://img.shields.io/badge/platform-ESP32-orange)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-E8622A)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![Apache 2.0](https://img.shields.io/badge/license-Apache%202.0-green)

## Controls

| Action | M5StickC Plus | Windows |
|---|---|---|
| Stoke the fire for 1.6 seconds | Tap A | Z |
| Cycle through amber, rose and blue | Tap B | X |
| Pause or resume | Hold A | Space |
| Steer the flames and sparks | Tilt sideways | Left / right |
| Adjust flame height | Tilt forward or back | Up / down |

![Amber, rose and blue flames at the same instant](docs/images/themes.png)

## How it works

The ESP32 draws every pixel at runtime. Thirteen tongues of fire sway at different heights. Two travelling waves bend each tongue as it narrows towards the tip. On each scanline the hottest tongue wins, so overlapping flames merge into a single bright core.

A fixed pattern gives the wood its grain and the bricks their rough surface. The light varies over that pattern. Each spark follows its own rising path and cools as it climbs. Tap A to raise the flames and release extra sparks. The preview triggers this at 3.9 seconds.

| Quiet fire | After tapping A |
|---|---|
| ![Resting fire](docs/images/scene.png) | ![Stoked fire](docs/images/action.png) |

The scene advances in 25 ms steps. A 240 × 135 RGB565 frame takes 64,800 bytes. Two eight-row DMA buffers add 7,680 bytes and let the display transfer one strip while the CPU prepares the next.

## Hardware

| Board | Display | Status |
|---|---|---|
| M5StickC Plus | 240 × 135 landscape | Compiled, awaiting hardware test |

No external wiring, storage or network connection is required.

## Getting started

1. In Arduino IDE, add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` to **Preferences → Additional Boards Manager URLs**.
2. Install **esp32 by Espressif Systems** in Boards Manager. The build uses 4.0.0.
3. Install **M5Unified** and **M5GFX** from Library Manager. Both were compiled at 0.3.1.
4. Open [Fireplace.ino](Fireplace/Fireplace.ino). Choose **Tools → Board → esp32 → M5StickCPlus**, select the serial port and upload.

Alternatively, compile with Arduino CLI from the repository root.

~~~sh
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus Fireplace
~~~

## Configuration

[Config.h](Fireplace/Config.h) sets the backlight, landscape rotation, tilt sensitivity, frame interval and DMA strip height. Enable PrintFps to monitor performance at 115200 baud. [Scene.cpp](Fireplace/Scene.cpp) contains the drawing routines and the six heat levels of each palette.

## Simulator

Build with CMake and Visual Studio 2022 on Windows. The desktop app uses the same renderer as the sketch.

~~~powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/Release/Fireplace.exe
~~~

Run [make_images.ps1](tools/simulator/make_images.ps1) with ImageMagick on PATH to regenerate the previews. See the [simulator notes](tools/simulator/README.md) for details.

## License

Made by [Luis Llamas](https://www.luisllamas.es) · [Apache 2.0](LICENSE)
