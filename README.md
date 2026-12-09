<div align="center">
  <img src="assets/incredibles-typing.gif" alt="Project-header" width="100%">
  <h1>Typing Speed Tester</h1>
</div>

A typing tutor project being revamped as a cross-platform, windowed C++ application.

## Current project status

The repository still contains its original Java implementation under `src/` and a standalone C++ terminal prototype in `Typing_Speed_Tester_C++.cpp`. Neither is the planned desktop app yet. The new application is planned under `cpp/` so it can be built alongside the existing code during migration.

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

## Current build instructions

The new C++/Qt app has not been scaffolded yet, so there is no current desktop-app build command. Follow the ordered prompts in `docs/prompts/` when implementation begins. The Java and console prototypes are retained as references during migration and should not be treated as the target architecture.

## Reference for lesson sequencing

[Typing.com lessons](https://www.typing.com/student/lessons) is a reference for the broad structure of a keyboarding course. This project will use original lesson copy, examples, artwork, and interface design.

## License

This repository is licensed under the MIT License. Review the licenses of any additional libraries or model assets before distributing a release.
