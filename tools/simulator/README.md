# Desktop simulation

Run these commands from the repository root with CMake and a C++17 compiler.

~~~sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/scene_sim tools/simulator/frames
~~~

Multi-configuration builds put scene_sim under Release. The executable takes an optional output directory. With default settings it visits each tab for 1.6 seconds and cycles its selection after 900 ms. It saves 160 PPM frames, five enlarged screens, a device mock-up and a palette strip. The display bezel is added only by the simulator.

On Windows, run ./tools/simulator/make_images.ps1 from PowerShell with ImageMagick 7 on PATH to build, simulate and regenerate the GIF and PNGs.
