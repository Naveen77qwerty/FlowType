# FlowType_

FlowType_ is a windowed typing tutor built with C++20, Qt 6 Widgets, and CMake. It provides live typing practice, a guided keyboard course, local progress, and offline drills based on keys that need more practice.

## Current status

The built-in course has 28 lessons in two parts. **Course 1** teaches every letter, the comma, period, semicolon and Enter, with reviews, personalized practice and a one-minute assessment. **Course 2** covers capital letters, apostrophe and slash, question mark, quotes, colon and Tab, the number row, and shifted symbols, then free-writing practice, a final review and a second assessment. All lesson text is original; Typing.com is a reference for sequencing only. Practice, Teaching, adaptive offline drills, keyboard navigation, scalable text, and configurable typing feedback are available. Progress is saved locally on the device.

AI integration is on hold while the project owner reviews the findings in [`docs/ai-spike-results.md`](docs/ai-spike-results.md). The app does not use a model or send data to an AI service. Platform packaging and release preparation are also on hold. Windows, macOS, Wayland, and Hyprland packages have not yet been verified.

## Build and run on Linux

Install a C++20 compiler, CMake 3.21 or newer, Qt 6 Widgets development files, and Qt 6 Test. From the repository root, configure and build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

If CMake cannot find Qt 6, set `CMAKE_PREFIX_PATH` to your Qt installation's CMake package directory. For example:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
cmake --build build --parallel
```

Launch the app:

```sh
./build/cpp/FlowType
```

To try a native Wayland launch, use this command when the Qt Wayland platform plugin is installed and available in your Qt environment:

```sh
QT_QPA_PLATFORM=wayland ./build/cpp/FlowType
```

For an X11 or XWayland launch, use `QT_QPA_PLATFORM=xcb` instead.

From the home screen, **Alt+P**, **Alt+T**, and **Alt+S** open Practice, Teaching, and Accessibility & Settings. Press **Escape** to go back. Settings include text size, font (including your own font files), color scheme (monochrome by default), keyboard accents per finger, character feedback, and optional error sounds. Sound is off by default.

## Run the checks

The project defines 14 automated CTest checks. Run them with:

```sh
ctest --test-dir build --output-on-failure
```

On Linux systems where the configured Qt desktop theme prevents offscreen UI tests from starting, use:

```sh
env -u QT_QPA_PLATFORMTHEME QT_QPA_PLATFORM=offscreen \
  ctest --test-dir build --output-on-failure
```

## Build on Windows and macOS

Install CMake 3.21 or newer, a C++20 compiler, Qt 6 Widgets, and Qt 6 Test. Configure and build from a terminal at the repository root:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/compiler-kit
cmake --build build --config Debug --parallel
```

Run the generated `FlowType` executable under `build/cpp/`, or open the `.app` bundle generated on macOS. These targets have not yet been smoke-checked or packaged; see the [implementation plan](implementation_plan.md).

## Project files

- [`cpp/include/`](cpp/include/) — headers grouped by domain, application, infrastructure, and UI.
- [`cpp/src/`](cpp/src/) — matching implementations and the application entry point.
- [`resources/`](resources/) — practice passages and lesson content loaded by the app.
- [`tests/`](tests/) — CMake and Qt checks.
- [`implementation_plan.md`](implementation_plan.md) — completed work and held tasks.
- [`docs/architecture.md`](docs/architecture.md) — architecture and platform direction.
- [`docs/teaching-curriculum.md`](docs/teaching-curriculum.md) — Teaching mode structure.
- [`docs/ai-spike-results.md`](docs/ai-spike-results.md) — AI feasibility findings and current decision.

The Teaching course uses original instructions and interface design. Typing.com is a reference for lesson sequencing only.

## License

This repository is licensed under the MIT License. Review third-party runtime, content, or model licenses before distribution.
