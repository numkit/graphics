# numkit/graphics

[![License: 0BSD](https://img.shields.io/badge/License-0BSD-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B20)

Handle Graphics scene graph (DOM), declarative property schemas, software figure renderer (SVG, EPS, PDF, RGB raster), and C-ABI bindings for **[NumKit](https://github.com/numkit/numkit)**, powered by `keel::font` and `keel::imagefile`.

---

## SAST Tools

[![PVS-Studio](https://img.shields.io/badge/PVS--Studio-SAST%20Verified-01a8e5?style=for-the-badge)](https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source)

[PVS-Studio](https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source) - static code analyzer for Enterprise (C, C++, C#, Go, and Java) and Web (JS and TS) development.

---

## Features

- **Scene Graph & Property Model (`numkit/graphics.hpp`, `graphics_scene.hpp`, `graphics_handle.hpp`, `property_schema.hpp`)**: Model-first Handle Graphics DOM (`GraphicsScene`, `GraphicsNode`, `SceneEvent`) with cascading defaults, paired mode properties, and incremental change events (`NodeCreated`, `NodeDeleted`, `PropertyChanged`, `Reparented`, `CurrentChanged`).
- **Software Figure Renderer (`figure_render.hpp`, `figure_render_state.hpp`)**: Projects scene figures (`projectSceneFigureToRenderState`) into `FigureState` and renders via `renderFigureSvg`, `renderFigureEps`, `renderFigurePdf`, and `renderFigureRgb`, with axis tick calculation (`niceTicks`, `logTicks`) and system font enumeration.
- **Engine & C-ABI Integration (`library.hpp`, `c_api.h`)**: `GraphicsLibrary::install(Engine&)` registers graphics builtins; `numkit_graphics_c` (`numkit::graphics_c`) exports a shared C-ABI (`numkit_gfx_root`, `numkit_gfx_get_prop`, `numkit_gfx_set_prop`, `numkit_gfx_poll_events`).

---

## Building & Testing

CMake targets: `numkit_graphics` (alias `numkit::graphics`, static) and `numkit_graphics_c` (alias `numkit::graphics_c`, shared).
Test binaries: `numkit_graphics_test` (`tests/cpp_api_test.cpp`, `tests/graphics_scene_test.cpp`) and `numkit_graphics_c_test` (`tests/graphics_c_api_test.cpp`).

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

---

## License

This software is released under the **[BSD Zero Clause License (0BSD)](LICENSE)**.
