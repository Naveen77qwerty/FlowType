# Typing Speed Tester

A cross-platform desktop typing tutor built with C++20, Qt 6 Widgets, and CMake. It includes live typing practice, a guided keyboard course, local progress, and offline drills based on keys that need more practice.

## Current status

The C++ desktop app builds and passes its automated tests on the current Linux development machine. Practice and Teaching modes, local progress, adaptive offline drills, keyboard navigation, scalable text, high contrast, and configurable typing feedback are available.

AI integration is on hold while the project owner reviews the spike findings in [`docs/ai-spike-results.md`](docs/ai-spike-results.md). The app does not use a model or send data to an AI service. Platform packaging and release preparation are also on hold. Windows, macOS, Wayland, and Hyprland packages have not yet been verified.

## Build and run on Linux

Install a C++20 compiler, CMake 3.21 or newer, Qt 6 Widgets development files, and Qt 6 Test. From the repository root, configure and build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

If CMake cannot find Qt 6, point it to your Qt installation's CMake package directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
cmake --build build --parallel
```

Launch the app:

```sh
./build/cpp/TypingSpeedTester
```

To test a native Wayland launch when the Qt Wayland platform plugin is installed, run:

```sh
QT_QPA_PLATFORM=wayland ./build/cpp/TypingSpeedTester
```

For an X11/XWayland launch, use `QT_QPA_PLATFORM=xcb` instead.

Choose Practice or Teaching on the home screen. Use **Alt+P**, **Alt+T**, or **Alt+S** to open Practice, Teaching, or Accessibility & Settings. Press **Escape** to go back. In settings, choose a text size, high contrast, visual character feedback, and optional error sounds. Sound is off by default. Practice and lesson results stay in the platform's local application-data directory.

## Run the tests

Run all 14 automated checks:

```sh
ctest --test-dir build --output-on-failure
```

On Linux systems where `QT_QPA_PLATFORMTHEME` points to a desktop theme plugin unavailable in the test environment, use the offscreen Qt platform:

```sh
env -u QT_QPA_PLATFORMTHEME QT_QPA_PLATFORM=offscreen \
  ctest --test-dir build --output-on-failure
```

## Build on Windows and macOS

Install CMake 3.21+, a C++20 compiler, Qt 6 Widgets, and Qt 6 Test. Configure and build from a terminal opened at the repository root:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/compiler-kit
cmake --build build --config Debug --parallel
```

Run the `TypingSpeedTester` executable generated under `build/cpp/` (or open the generated `.app` bundle on macOS). These builds have not yet been smoke-checked or packaged; see the [implementation plan](implementation_plan.md).

## Project files

- [`cpp/include/`](cpp/include/) — public headers organized by domain, application, infrastructure, and UI.
- [`cpp/src/`](cpp/src/) — matching `.cpp` implementation folders and the app entry point.
- [`resources/`](resources/) — lesson and practice content.
- [`tests/`](tests/) — CMake and Qt automated checks.
- [`implementation_plan.md`](implementation_plan.md) — completed work and held tasks.
- [`docs/architecture.md`](docs/architecture.md) — architecture and platform direction.
- [`docs/prompts/README.md`](docs/prompts/README.md) — only the unfinished, currently held task briefs.

The Teaching course uses original content and interface design. Typing.com is a reference for lesson sequencing only.

## License

This repository is licensed under the MIT License. Review any future third-party runtime, content, or model licenses before distribution.
