<div align="center">
  <img src="assets/incredibles-typing.gif" alt="Project-header" width="100%">
  <h1>Typing Speed Tester</h1>
</div>

A typing tutor project being revamped as a cross-platform, windowed C++ application.

## Current project status

The C++/Qt desktop foundation, Practice mode, the initial Teaching course, local key-error analysis, and adaptive drill selection are implemented under `cpp/`. Practice includes varied prompt selection, character-level live feedback, scoring, attempt summaries, saved per-key error aggregates, and versioned local history. The analyzer ranks keys by error rate with configurable recent-history and exposure thresholds, and reports the counts behind each rank. Learners can preview, start, or dismiss a focused drill selected from existing passages; completed drills are saved with the normal local history. Teaching mode includes hand/finger guidance, live lesson screens, pause/restart, completion review, saved lesson attempts and accuracy, sequential lesson unlocking, cumulative review unlocks, and retakes. Progress is stored locally and restored when the app opens. The original Java implementation under `src/` and standalone C++ terminal prototype remain as migration references.

The approved direction is C++20, Qt 6 Widgets, and CMake, targeting Windows, macOS, and Linux. Linux support includes native Wayland sessions such as Hyprland, with XWayland retained as a fallback. Exact minimum OS versions and release package formats will be set when packaging is implemented and tested.

## Planned experience

- **Practice mode:** varied, original typing material with live character-level error feedback, speed and accuracy, and local history.
- **Teaching mode:** a repeatable course with hand/finger guidance, short lessons introducing a few keys at a time, focused practice, and cumulative reviews.
- **Personalized practice:** local, explainable key-error analysis recommends drills for keys that need more practice.
- **Optional AI experiment:** evaluate a small local model or an explicitly configured API provider. Core typing and personalized drills must work offline without AI.

## Project documents

- [Implementation roadmap](implementation_plan.md)
- [Architecture](docs/architecture.md)
- [Teaching curriculum](docs/teaching-curriculum.md)
- [Personalization and optional AI](docs/personalization-and-ai.md)
- [Small implementation prompts](docs/prompts/README.md)

## Build and run

Install CMake, a C++20 compiler, and Qt 6 Widgets development files for your platform. Then configure and build:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<compiler-kit>
cmake --build build --parallel
```

If Qt 6 is already discoverable by CMake, omit `-DCMAKE_PREFIX_PATH=...`. Run the app with `build/cpp/TypingSpeedTester` on Linux; Windows and macOS use the executable or application bundle produced by their generator.

Run the automated checks with:

```sh
ctest --test-dir build --output-on-failure
```

The project is still under active development. Follow the ordered prompts in `docs/prompts/` for the next implementation steps; the next planned step is the optional AI feasibility spike. The Java and console prototypes are not the target architecture.

## Reference for lesson sequencing

[Typing.com lessons](https://www.typing.com/student/lessons) is a reference for the broad structure of a keyboarding course. This project will use original lesson copy, examples, artwork, and interface design.

## License

This repository is licensed under the MIT License. Review the licenses of any additional libraries or model assets before distributing a release.
