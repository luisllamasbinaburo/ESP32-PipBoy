# ESP32-PipBoy

A Pip-Boy-inspired wrist terminal for M5StickC Plus and Core2. Check a little survey robot, browse its pack, read field logs, trace a route and tune a simulated radio. All artwork and lettering are drawn in C++.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="Five tabs on the simulated M5StickC Plus"></p>

## Controls

| Gesture | Action |
|---|---|
| Tap A | Advance to the next tab |
| Tap B | Cycle the three choices within the current tab |
| Hold A | Switch between green, amber and ice blue |
| Hold B | Freeze or resume animation. HOLD appears while frozen |

Selections are remembered independently until restart. The terminal runs offline. All values, locations and stations are fictional. The radio displays a synthesized waveform and produces no audio.

![Status panel](docs/images/scene.png)

| Tab | What B changes |
|---|---|
| STAT | Vitals, armor and power gauges |
| INV | Cell, water or tool kit |
| DATA | Lost Signal, Dust Front or Base Camp log |
| MAP | Route to relay, ridge or camp |
| RADIO | Station, tuning needle and waveform |

| Inventory | Field log |
|---|---|
| ![Pack](docs/images/inventory.png) | ![Log](docs/images/logs.png) |
| ![Map](docs/images/map.png) | ![Radio](docs/images/radio.png) |

## Rendering

The renderer draws brightness values into a 240 by 135 canvas. A second pass adds horizontal bloom, a moving scan band and alternating scanlines while converting the same buffer to RGB565. The canvas takes 64,800 bytes. Two eight-row DMA strips transfer the image to the display.

![Phosphor colors](docs/images/themes.png)

## Hardware and setup

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [PipBoy.ino](PipBoy/PipBoy.ino), select your serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

With Git, Arduino CLI and m5stack:esp32 2.0.8 installed, these commands compile a fresh checkout with local library copies.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified PipBoy
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified PipBoy
~~~

Physical display timing and button behaviour still need testing on a device.

## Configuration

Edit [Config.h](PipBoy/Config.h) and rebuild. InitialMode and InitialTheme select the starting mode and palette. InitialMode accepts 0 through 4 and InitialTheme accepts 0 through 2. Brightness controls the backlight. MinFrameMs defaults to 25, which caps refresh at 40 FPS.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
PipBoy/
├── PipBoy.ino    Display, DMA, buttons and serial output
├── Config.h          Shared settings
└── Scene.h / .cpp    Animation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) by [Luis Llamas](https://www.luisllamas.es).
