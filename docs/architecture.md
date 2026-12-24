# Application Architecture

## Product direction

This project is becoming a cross-platform, windowed typing tutor. It has two learning paths:

- **Practice:** varied prose, live correction feedback, speed and accuracy metrics, and history.
- **Teaching:** a repeatable course that introduces a small group of keys, gives hand/finger guidance, practices those keys, then revisits them in cumulative reviews.

Personalization first uses local error statistics. A small model or remote AI provider is a later, optional experiment, not a dependency of the typing experience.

## Platform and framework decision

Use **Qt 6 Widgets** for the desktop UI, **C++20** for application code, and **CMake** for builds. Qt's supported desktop targets include Linux, macOS, and Windows; Qt's CMake workflow supports structured multi-target applications. Qt also documents a Wayland platform plugin. This makes Qt a practical single-codebase choice for the requested OS coverage and Wayland compositors, including Hyprland. Keep XWayland launch as a fallback on Linux, and verify the actual Qt Wayland plugin is present in each Linux package.

Qt is not a promise of compatibility with every OS release or Linux distribution. Before the first public release, choose exact minimum OS versions, architectures, Qt version, and packaging formats based on what can be built and smoke-tested. Prefer Qt Widgets over Qt Quick for the first release: the app is a form-and-text heavy desktop tool, and Widgets keeps the UI stack straightforward.

Reference links:

- [Qt supported platforms](https://doc.qt.io/qt-6/supported-platforms.html)
- [Qt for Wayland requirements](https://doc.qt.io/qt-6/wayland-requirements.html)
- [Qt CMake getting started](https://doc.qt.io/qt-6/cmake-get-started.html)

## Repository layout during migration

```text
FlowType/
├── CMakeLists.txt
├── cpp/
│   ├── CMakeLists.txt
│   ├── include/               # public .h files, grouped by component
│   │   ├── domain/
│   │   ├── application/
│   │   ├── infrastructure/
│   │   └── ui/
│   └── src/                   # .cpp implementations, grouped to match include/
│       ├── app/
│       ├── domain/
│       ├── application/
│       ├── infrastructure/
│       └── ui/
├── resources/
│   ├── lessons/              # original course data
│   └── practice/             # original passage data
├── tests/
│   ├── domain/
│   ├── application/
│   └── ui/
└── docs/
```

The working tree contains the C++ application only; the earlier Java and terminal prototypes have been removed. Add or adjust folders as real features require them; do not pre-build a generic plugin framework.

## Dependency direction

```mermaid
flowchart LR
  UI[Qt UI] --> App[Application use cases]
  App --> Domain[Domain rules]
  Infra[Storage and content adapters] --> App
  App --> Ports[Repository and clock interfaces]
  Ports -. implemented by .-> Infra
```

- **Domain** defines attempt state, character results, score rules, lesson structure, and progress values. It must not include Qt headers or know about disk/network APIs.
- **Application** coordinates flows such as starting practice, applying a keystroke, finishing an attempt, loading a lesson, or creating an adaptive drill.
- **UI** translates keyboard events into application calls and renders state. Qt timers may refresh the display but do not own scoring rules.
- **Infrastructure** reads versioned local JSON, supplies content, and saves progress. Optional AI adapters live here behind a narrow interface.

## Live typing flow

1. The user chooses Practice or a lesson.
2. The application selects a prompt and creates an `Attempt` with a monotonic start time on the first printable input (or explicit start action; decide one consistent rule in the UI task).
3. Each input event is normalized by the UI and passed to the attempt use case. The use case updates per-character status immediately.
4. The UI renders correct, incorrect, current, and not-yet-typed characters without waiting for submission.
5. Backspace follows a single documented policy; the initial recommended policy is to allow correction and retain an error-event count separately from the current corrected state.
6. The attempt ends when the prompt is complete or the user ends it. Results use the same state shown during typing.

Store Unicode text as UTF-8 at persistence boundaries, but treat keyboard events carefully: basic English lessons can score Unicode code points consistently; full grapheme-cluster support is a separate scope decision. Do not assume one UTF-8 byte equals one character.

## Main interfaces

Initial names are guidance; keep each interface small and stable:

- `Attempt`: prompt, current input, per-character status, start/end timestamps, `applyInput(...)`, `backspace()`, `isComplete()`.
- `ScoreCalculator`: derives WPM, accuracy, correct characters, errors, duration, and optional adjusted WPM from an attempt snapshot.
- `ContentRepository`: supplies practice prompts with category/difficulty filters and a no-repeat selection policy.
- `LessonRepository`: supplies validated lessons in curriculum order, independent of their JSON storage format.
- `ProgressRepository`: loads and saves a versioned local profile and results.
- `LessonRunner`: tracks lesson screen, target keys, instructions, completion criteria, retakes, and course progression.
- `KeyErrorAnalyzer`: aggregates wrong, missed, and corrected keys from attempts.
- `AdaptivePracticeGenerator`: writes a personalized drill from the skill model once it has enough evidence; otherwise selects short existing content for the strongest weak-key match and includes keys from completed lessons where available.
- `PracticeCoach`: turns a drill's focus targets into what the learner reads: the evidence, a tip based on where the key sits and what they type instead, and after the drill how each target went.
- `SentenceGenerator`: writes fresh practice passages from sentence frames with choices, numbers and names, by topic and level. It shuffles without repeats, so no sentence or passage comes back within a session.
- `SkillModel`, `SkillAssessor`, `ExerciseGenerator`: the personalization engine. They track keys, letter pairs and triples, rank them, and write a passage within a `KeySet` of allowed keys (see `FlowType_Algorithm_README.md`, section 12).
- `PersonalizationProvider`: optional interface that can return a short explanation or drill suggestion from compact key statistics. Deterministic local logic remains the fallback.

## Local data and privacy

Use local storage with a schema version and atomic writes. Store lesson progress, preferences, and attempt summaries, including aggregate expected-key errors and typed-key substitutions; avoid retaining full typed text unless it is needed for a feature and the user can clear it. Content and history should work offline. Remote AI must be opt-in, show what data is sent, and avoid sending raw passage text by default.

## Content model

Lessons and practice prompts are data, not hardcoded UI strings. Use stable IDs, curriculum order, targeted keys, instruction text, target text, repetition/review relationships, and completion thresholds. Keep content original. See [`teaching-curriculum.md`](teaching-curriculum.md).

## Build, test, and release approach

- Use CMake targets for the application and focused domain/application checks.
- Avoid coupling tests to widget pixels; test core typing and scoring rules separately, then smoke-check the UI.
- Produce one native package per supported platform after choosing the exact release matrix.
- On Linux, test a native Wayland session and an XWayland fallback. Confirm keyboard focus, high-DPI rendering, packaging of Qt platform plugins, and close/reopen behavior on Hyprland when available.
- Keep third-party dependencies few and record their licenses before distribution.

## Decisions still open before first release

- Exact minimum supported Windows, macOS, and Linux versions and CPU architectures.
- Linux packaging targets (for example, AppImage, Flatpak, or distribution packages).
- Supported keyboard layouts and whether first release scores only English/US layout.
- Whether to retain full typed text in history or only aggregate metrics and error counts.
- Whether any AI provider will ship, and if local or remote inference wins after the prompt 12 experiment.
