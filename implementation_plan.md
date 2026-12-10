# Typing Speed Tester Revamp Plan

> This is the working roadmap for rebuilding the current Java/terminal prototypes as a cross-platform C++ desktop application. Work one prompt at a time, commit each accepted task, and keep every intermediate build runnable.

## Goal

Create a windowed typing tutor for Windows, macOS, and Linux, including Linux Wayland compositors such as Hyprland. The app will have separate Practice and Teaching modes, live typing feedback, varied text, saved progress, and optional lightweight personalized practice recommendations.

## Architecture

Use C++20, Qt 6 Widgets, and CMake. Keep domain and application logic independent of Qt so it remains portable and easy to test. The UI receives keyboard events as they happen; a local content library supplies original lessons and practice text. Store user progress locally. Start personalization with transparent key-error statistics, then evaluate an optional small local model or explicit opt-in API provider as a separate learning milestone.

## Stack

- C++20
- Qt 6 Widgets for the desktop interface
- CMake for builds
- Qt Test or another small, CMake-integrated test framework for automated checks
- JSON lesson and practice content, with a versioned local persistence format
- Optional AI integration behind a provider interface; disabled unless configured

## Spec and supporting documents

- Architecture: [`docs/architecture.md`](docs/architecture.md)
- Teaching course: [`docs/teaching-curriculum.md`](docs/teaching-curriculum.md)
- Lightweight personalization and AI: [`docs/personalization-and-ai.md`](docs/personalization-and-ai.md)
- Small implementation prompts: [`docs/prompts/`](docs/prompts/README.md)

## Global Constraints

- Build a windowed desktop app; do not use terminal raw-input APIs such as `termios` for typing capture.
- Keep the C++ implementation in `cpp/` while the existing Java implementation remains in `src/`; remove Java only after the C++ app reaches agreed feature parity.
- Keep Qt types out of the domain layer.
- Practice and teaching are separate modes with separate entry points and result context.
- Typing errors must be visible while the user types, without waiting for Enter or submission.
- Use original lesson instructions, passages, illustrations, and visual design. Typing.com is a reference for course sequencing only; do not copy its protected content or assets.
- Persist local progress without requiring an account or network access.
- AI is optional. The core app and key-based personalized practice must work offline without a model or API key.
- Never send typed passages or performance history to a remote provider without explicit user configuration and a clear disclosure.
- Keep each implementation prompt narrowly scoped, independently reviewable, and suitable for a separate commit.
- Test Linux under a Wayland session, including Hyprland when available; retain XWayland as a fallback, not the only Linux path.

## Review Focus

- Backspace, paste, navigation keys, and IME input must not corrupt the displayed attempt; exercise them in the live-input and UI tasks.
- Empty or near-zero-duration attempts must not divide by zero or produce infinite scores; exercise them in scoring.
- Local save files that are absent, malformed, or from an older schema must not prevent startup; exercise them in persistence.
- Repeated random content should be avoided until the available pool is exhausted; exercise it in content generation.
- AI or network-provider failure must leave the app usable and preserve local statistics; exercise it in the optional AI task.

---

## Project phases

The phases can be done on separate days. Finish and commit each prompt before starting its successor. The prompt files are the task briefs; this section gives the order and stopping points.

### Phase 0 — Establish the C++ desktop foundation

1. `00-cmake-qt-skeleton.md` — create the CMake/Qt app shell in `cpp/` and prove it opens a window.
2. `01-domain-models.md` — add framework-independent attempt, result, and profile types.
3. `02-scoring-rules.md` — define live correctness, WPM, and accuracy consistently.

**Milestone:** a small Qt window launches, domain logic is independent of widgets, and scoring rules have clear checks.

### Phase 1 — Practice mode

4. `03-practice-content-pool.md` — add original, categorized text and non-repeating selection.
5. `04-live-typing-view.md` — capture key events and render correct, incorrect, and upcoming characters live.
6. `05-practice-results.md` — show live metrics and a completed-attempt summary.
7. `06-local-progress.md` — save and restore profile history locally.

**Milestone:** practice runs end to end, produces varied prompts, and gives immediate error feedback.

### Phase 2 — Teaching mode

8. `07-lesson-content-format.md` — define a versioned format and add the first original lesson set.
9. `08-guided-lesson-runner.md` — build the course screen flow and one complete lesson.
10. `09-course-progress-and-retakes.md` — unlock lessons, record completion, and allow repeat practice. **Complete.**

**Milestone:** a learner can take, finish, review, and retake the initial home-row course.

### Phase 3 — Personalization and AI learning

11. `10-key-error-analysis.md` — compute transparent per-key mistake and omission counts. **Complete.**
12. `11-adaptive-practice.md` — create focused exercises from weak keys using local rules. **Complete.**
13. `12-optional-ai-spike.md` — compare a small local model with an opt-in API adapter; document latency, memory, CPU, privacy, and setup before choosing one. **Spike complete; further AI work is on hold pending the user's review.**

**Milestone:** personalized drills work offline; AI remains a replaceable experiment until measurements justify shipping it.

### Phase 4 — Finish and distribute

14. `13-accessibility-and-preferences.md` — add keyboard navigation, readable themes, and user preferences. **Complete.**
15. `14-platform-packaging.md` — package and smoke-check supported desktop targets, including Wayland and Hyprland. **On hold per user; do not start until requested.**
16. `15-documentation-and-release-checklist.md` — update user/developer docs and prepare release notes. **On hold; do not prepare a version release until the AI review is complete and the user resumes release work.**

**Milestone (on hold):** after the user resumes release work, choose supported operating systems and verify their packages.

## Progress snapshot — 2026-12-10

- [x] Prompt 00 — Qt/CMake desktop shell.
- [x] Prompt 01 — UI-independent domain models.
- [x] Prompt 02 — scoring rules.
- [x] Prompt 03 — varied practice content and non-repeat selection.
- [x] Prompt 04 — live typing feedback.
- [x] Prompt 05 — live metrics and practice summary.
- [x] Prompt 06 — local profile, preferences, and practice-history persistence.
- [x] Prompt 07 — versioned lesson format, validator, original home-row lessons, and cumulative review.
- [x] Prompt 08 — guided lesson runner and first Teaching UI flow.
- [x] Prompt 09 — local lesson progress, sequential/review unlocking, and retakes.
- [x] Prompt 10 — persisted, explainable per-key error analysis.
- [x] Prompt 11 — offline focused drills with preview, start/dismiss, and saved results.
- [x] Prompt 12 — measured local model and documented API candidate; local model rejected, API deferred.
- [x] Prompt 13 — keyboard access, text scaling, high contrast, and configurable typing feedback.
- [ ] Prompt 14 — platform packaging (on hold per user).
- [ ] Prompt 15 — release documentation/checklist (on hold per user; no release prep).

This snapshot was checked against the source tree and build. The application builds and all fourteen automated tests pass. Coverage includes offline recommendations and fallback, saved drills and per-key analysis, keyboard access to the main screens and retry, persisted accessibility preferences, text scaling, high contrast, and text-based typing status. Qt UI tests require clearing the local `QT_QPA_PLATFORMTHEME` override when run offscreen in this environment: `env -u QT_QPA_PLATFORMTHEME QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure`.

## Suggested day-sized batches

These are planning suggestions, not deadlines:

- Day 1: prompts 00–02
- Day 2: prompts 03–05
- Day 3: prompts 06–08
- Day 4: prompts 09–11
- Later learning session: review prompt 12 findings before any live API experiment
- Prompts 14–15 and version release: on hold until the user reviews the AI findings and resumes release work.

## Current repository and migration rule

The repository currently contains a Java app under `src/`, one monolithic C++ console prototype at `Typing_Speed_Tester_C++.cpp`, and documentation that describes obsolete terminal behavior. Keep both prototypes available as references during the early migration. The new application lives under `cpp/`; it must not collide with the existing Java `src/` tree. Remove or archive the old code only in a later, separately reviewed cleanup after feature parity and data migration decisions are settled.

## Completion criteria

- The C++ app builds from a clean checkout with documented dependencies.
- Practice provides live feedback, varied original content, saved results, and useful summaries.
- Teaching provides a sequenced keyboard course, short lessons introducing a few keys at a time, cumulative reviews, progress, and repeatable lessons.
- Local key-error analysis can recommend focused practice without network or model dependencies.
- Any shipped AI provider is optional, replaceable, measured on modest hardware, and transparent about external data use.
- Windows, macOS, and Linux release targets are explicitly listed and smoke-checked; Linux is exercised through Wayland, including Hyprland where available.
- README and architecture docs describe the actual shipped build and behavior.
