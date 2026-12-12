# qt6c

Standalone C11 bindings and C++17 shims for **Qt 6** across 11 modules (`QtCore`, `QtGui`, `QtWidgets`, `QtOpenGL`, `QtOpenGLWidgets`, `QtSvg`, `QtSvgWidgets`, `QtMultimedia`, `QtMultimediaWidgets`, `QtWebEngineCore`, `QtWebEngineWidgets`), generated from [`qute`](/mnt/data/Projects/go/qute)'s audited Qt 6.12 IR and ownership specs.

Designed to be used directly from C11 and from the **Lumen** `qt6` library.

## Features
- **Real Clang AST spec** — generated via `qutegen` from `qute`'s `spec/ir/`, `spec/classes/`, and `spec/overlays/` (~554 classes, 12,286 methods, 237 subclassable classes).
- **Strict C11 headers** — fixed-width C11 types (`int32_t`, `int64_t`, `uint8_t`, `ptrdiff_t`, `bool`) verified with `clang -std=c11 -Wall -Wextra -Werror`.
- **Direct typed C callbacks** — signals, `std::function` parameters, and per-method virtual overrides take typed C function pointers + `void *userdata` + optional `void (*destroy)(void *)` cleanup callbacks (automatically invoked on disconnect or object destruction).
- **Modular libraries** — one shared library per Qt module (`libqt6c_rt.so`, `libqt6c_qtcore.so`, `libqt6c_qtgui.so`, `libqt6c_qtwidgets.so`, `libqt6c_qtwebenginewidgets.so`, etc.), so apps link only what they use.
- **Optional generational handles (`qt6c_handle`)** — `libqt6c_rt` tracks `QObject::destroyed` and non-QObject shim destructors so host languages (like Lumen) trap cleanly on use-after-free instead of segfaulting.

## Regenerating from `qute`

```bash
cd /mnt/data/projects/go/qute
go run ./cmd/qutegen -root . \
  -c-out /mnt/data/projects/c/qt6c \
  -lumen-out /mnt/data/projects/lumen/lumen/libs/qt6
```

Use `-modules qtcore,qtgui,qtwidgets` to regenerate a subset during iteration.

## Building

```bash
make
```

Run `make help` to see all targets (`debug`, `static`, `module-<name>`, `test`, `check-headers`, `install`, `clean`).

Or invoke CMake directly:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Running Tests (Headless)

```bash
make test
```

Or compile and run manually:

```bash
# C11 test
clang -std=c11 -Wall -Wextra -Werror -Iinclude tests/test_c_widgets.c \
  -Lbuild -Wl,-rpath,$PWD/build \
  -lqt6c_qtwidgets -lqt6c_qtgui -lqt6c_qtcore -lqt6c_rt \
  -lQt6Widgets -lQt6Gui -lQt6Core -lstdc++ -o build/test_c_widgets
QT_QPA_PLATFORM=offscreen ./build/test_c_widgets
```
