# FlowType Implementation Plan

> This is the working roadmap for the cross-platform C++ desktop application. Completed prompt briefs are removed; only unfinished briefs remain under `docs/prompts/`. Keep each task independently reviewable and runnable.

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
- Keep the C++ application, domain, and UI code in `cpp/`.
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

The phases can be done on separate days. Completed tasks remain in this roadmap; prompt files are kept only for unfinished work.

### Phase 0 — Establish the C++ desktop foundation

1. Desktop foundation — **complete.**
2. Domain models — **complete.**
3. Scoring rules — **complete.**

**Milestone:** a small Qt window launches, domain logic is independent of widgets, and scoring rules have clear checks.

### Phase 1 — Practice mode

4. Practice content pool — **complete.**
5. Live typing view — **complete.**
6. Practice results — **complete.**
7. Local progress — **complete.**

**Milestone:** practice runs end to end, produces varied prompts, and gives immediate error feedback.

### Phase 2 — Teaching mode

8. Lesson content format — **complete.**
9. Guided lesson runner — **complete.**
10. Course progress and retakes — **complete.**

**Milestone:** a learner can take, finish, review, and retake the initial home-row course.

**Course content update:** the six-lesson starter course was replaced by a 28-lesson course that follows the sequence recorded in `docs/Learn the Keys 1.md` and `docs/Learn the Keys 2.md`, with original text. The lesson format gained Enter/Tab typing, timed tests, free-response screens, personalized-practice screens, chapters, key-finding (`targetKey`) screens and a `presentation` hint. Deferred: AI-written personalized text (personalized screens use a built-in passage; Practice mode still offers local weak-key drills), saving free-response answers, and the printable certificate.

**UI refinement:** shared style tokens in `Theme.h` (one card, type scale and centred 720 px column; pages scroll instead of squeezing at small windows or 150% text), a lesson list with chapter headings, status glyphs and 0-3 stars (`LessonListDelegate`, `application::starsFor`), and three typing presentations drawn by `TypingCanvas` (tiles, falling letters, falling words) from the same `Attempt`, so scoring is unchanged. Every state has a non-colour cue. Animations sit behind `kAnimationsEnabled`. Known gap: `settings_view_tests` and `main_window_accessibility_tests` fail on focus/visibility assertions (they also fail on the commit before this work).

### Phase 3 — Personalization and AI learning

11. Key-error analysis — **complete.**
12. Adaptive practice — **complete.**
13. Optional AI feasibility spike — **complete; findings are in [`docs/ai-spike-results.md`](docs/ai-spike-results.md). The [provider decision task](docs/prompts/ai-review-and-provider-decision.md) is on hold pending the owner's review.**

**Milestone:** personalized drills work offline; AI remains a replaceable experiment until measurements justify shipping it.

### Phase 4 — Finish and distribute

14. Accessibility and preferences — **complete.**
15. [`14-platform-packaging.md`](docs/prompts/14-platform-packaging.md) — package and smoke-check supported desktop targets, including Wayland and Hyprland. **On hold per owner; do not start until requested.**
16. [`15-documentation-and-release-checklist.md`](docs/prompts/15-documentation-and-release-checklist.md) — update user/developer docs and prepare release notes. **On hold; do not prepare a version release until the owner resumes release work.**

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
- [ ] Prompt 14 — platform packaging (on hold).
- [ ] Prompt 15 — release documentation/checklist (on hold; no release prep).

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

The repository now contains the C++ desktop application, its resources, tests, and project documentation. The old Java and terminal prototypes, compiled Java output, and obsolete Java diagram/assets were removed during cleanup.

## Completion criteria

- The C++ app builds from a clean checkout with documented dependencies.
- Practice provides live feedback, varied original content, saved results, and useful summaries.
- Teaching provides a sequenced keyboard course, short lessons introducing a few keys at a time, cumulative reviews, progress, and repeatable lessons.
- Local key-error analysis can recommend focused practice without network or model dependencies.
- Any shipped AI provider is optional, replaceable, measured on modest hardware, and transparent about external data use.
- Windows, macOS, and Linux release targets are explicitly listed and smoke-checked; Linux is exercised through Wayland, including Hyprland where available.
- README and architecture docs describe the actual shipped build and behavior.
