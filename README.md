# diamondRain

Reverb plug-in with a shimmer loop and a rain of tuned glints, by Eric Tripper. AU + VST3 on macOS (10.13 or later, Intel and Apple Silicon), VST3 on Windows.

- `engine/DiamondEngine.h`: the C++17 engine, the only DSP code. Used as is by the plug-in, compiled to WebAssembly for the browser version.
- `src/`: interface, factory presets, `bridge.js` (link between the page and the plug-in).
- `plugin/`: JUCE project. `installer/`: macOS package. `tests/HostTest.cpp`: loads the VST3 like a DAW.
- `tools/build.sh`: browser page (`out/index.html`) and plug-in page. `tools/build-plugin-ui.js`: plug-in page only.
- `tools/presets.js`, `harsh.js`, `render.cpp`, `stress.cpp`: preset levels and engine measurements.
- `manual/`: the manual (English) and its generator.

Build: `node tools/build-plugin-ui.js && cd plugin && cmake -B build && cmake --build build --config Release`
