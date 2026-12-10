# FlowType UI/UX Specification (fitted to the existing C++20 / Qt 6 Widgets code)

This replaces the earlier generic spec ("Typing Trainer UI-UX Spec.md"). It was rewritten after reading the FlowType repository (`Naveen77qwerty/FlowType`, commit `011a791`). Every component below is mapped to a class, signal or data field that already exists, or is listed as a clearly marked addition.

Interaction ideas come from studying Learn the Keys 1 and 2 on Typing.com (key-finding prompt, tile drill, falling letters, result card, live WPM). The repository's own rule is that lesson wording, illustrations and visual design must be original. So this spec uses **its own copy, palette and finger-zone keyboard diagram**, and drops the hands, the laptop mascot and the Typing.com phrases.

---

## 1. What the backend already gives the UI

| Backend piece                 | What it means for the UI                                                                                                                                                                                                                                                           |
| ----------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `domain::Attempt`           | One attempt over one UTF-8 prompt. **Wrong keys advance the cursor** and are marked `Incorrect`. **Backspace is allowed** (removes the last character, keeps `errorEvents`). Has `pause()`, `resume()`, `finish()`. Time starts on the first accepted input. |
| `domain::CharacterStatus`   | `Pending`, `Current`, `Correct`, `Incorrect`. Every visual below is a function of this per-character status.                                                                                                                                                               |
| `domain::ScoreCalculator`   | WPM, raw WPM, accuracy, errors, corrected characters. The UI never computes its own scores.                                                                                                                                                                                        |
| `application::LessonRunner` | Lesson, screen index, `completeCurrentScreen(accuracy)` returns `Advanced`, `RetryRequired` or `Completed`. Lessons unlock in sequence; reviews unlock after their `reviewOf` lessons.                                                                                   |
| Lesson JSON                   | Screen kinds: `instruction`, `typing`, `reflection`. Each lesson has `targetKeys` (e.g. `"f"`, `"space"`, `"semicolon"`), `fingerGuidance`, and `completion.minimumAccuracyPercent` (80 to 85 in the current data).                                              |
| `ProgressService`           | Stores attempts, best and latest accuracy per lesson, and preferences. There is **no** XP, no star count and no timer-test record.                                                                                                                                           |
| `AdaptivePracticeGenerator` | Weak-key drills with an explanation. UI shows a preview with Start and Dismiss.                                                                                                                                                                                                    |
| `ProfilePreferences`        | `textScalePercent` (100, 125, 150), `highContrast`, `showCharacterFeedback`, `soundEnabled`. Applied in `MainWindow::applyPreferences()`.                                                                                                                                |

Rules that constrain the UI:

- Domain and application code stay Qt-free. New logic that is not drawing goes in `application/` or `domain/` and is unit-tested without widgets.
- `LiveTypingWidget` ignores Return/Enter and control characters. **Lesson text is therefore single-line text with spaces**. The earlier `⏎` idea is dropped.
- Paste, Ctrl/Alt/Meta shortcuts and navigation keys are blocked while typing.
- Errors must be visible while typing, **not by colour alone** (underline, strike-through and weight are already used and must stay).

---

## 2. Design principles

1. **One source of truth.** Every typing visual (text, tiles, falling letters, word game, on-screen keyboard) renders from the same `domain::Attempt`. Switching visual never changes scoring.
2. **Keep the public API of existing widgets.** `LiveTypingWidget`, `TeachingView`, `PracticeView` keep their signals, public methods and `objectName`s, so the 14 existing tests keep passing.
3. **Palette-driven colours.** `MainWindow::applyPreferences()` swaps the `QPalette` for high contrast and scales fonts per widget. Custom-painted widgets must read colours from `palette()` and sizes from `font()`. Hard-coded hex values would ignore high contrast and text scaling.
4. **No QSS `font-size`.** A stylesheet font size overrides `setFont()` and breaks the text-scale setting. Use QSS only for colour, border, radius and padding.
5. **Original look.** FlowType gets its own colours, copy and illustrations.

---

## 3. Window and navigation

Existing structure stays: `MainWindow` has a `QStackedWidget` with pages Home, `PracticeView`, `TeachingView`, `SettingsView`. Shortcuts stay: **Alt+P**, **Alt+T**, **Alt+S**, **Esc** goes back one level.

Changes:

| Item           | Current                                | Spec                                                                                                                                                                                                                                                                     |
| -------------- | -------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Window size    | 860 x 560, minimum 600 x 420           | Default **960 x 700**, minimum **720 x 560** (the keyboard diagram needs about 290 px height)                                                                                                                                                                |
| Content column | Full width                             | A centred column, **max width 720 px**; extra width is margin                                                                                                                                                                                                      |
| Home page      | Two group boxes and a settings button  | Two large "mode cards" side by side (Practice, Teaching) with a one-line description, a primary button and the shortcut label; settings stays a secondary button under them. Object names stay (`homePracticeButton`, `homeTeachingButton`, `homeSettingsButton`). |
| Header         | None; each view builds its own top bar | Shared slim **header row** per view: Back button (left), title, then context (right): `Screen 3 of 6 · Practice`. Reuse the existing back buttons and object names.                                                                                             |
| Progress       | Text "Screen N of M"                   | Add a **3 px progress line** under the header (`QProgressBar`, text hidden) showing `typedLength / promptLength` of the current screen.                                                                                                                        |

Home page copy stays as it is today. Only layout changes.

---

## 4. Design tokens (`ui/Theme.h`, new, UI layer only)

The palette is FlowType's own: a calm dark-slate base with a teal accent, and a light variant. A token resolves from `QPalette` plus an `isDark` check (the same pattern `LiveTypingWidget::renderPrompt()` uses today).

| Token             | Dark                               | Light                               | High contrast                          |
| ----------------- | ---------------------------------- | ----------------------------------- | -------------------------------------- |
| surface           | `#1C2127`                        | `#F6F7F9`                         | palette `Base` (black)               |
| card              | `#242B33`                        | `#FFFFFF`                         | palette `Base` + 2 px `Mid` border |
| keyCap            | `#2E3640`                        | `#FFFFFF`                         | black, `Mid` border                  |
| keyText           | `#C9D1D9`                        | `#3B4350`                         | palette `ButtonText`                 |
| target            | `#2FB5A3` (teal)                 | `#0E8C7C`                         | palette `Highlight` (cyan)           |
| correct fg        | `QColor(125,226,150)`            | `QColor(17,110,47)`               | white                                  |
| incorrect fg / bg | `(255,138,138)` / `(90,28,28)` | `(175,25,25)` / `(255,224,224)` | yellow / `(55,55,0)`                 |
| pending fg        | `(175,182,194)`                  | `(95,102,114)`                    | palette `Text`                       |

The correct/incorrect/pending colours are copied from the existing `renderPrompt()` so the new widgets match the current text view.

Shape: card radius 14 px, key radius 6 px, spacing 8 / 16 px. Fonts: UI font is the system font (unchanged); typing text and key caps use a monospace font (`QFont::Monospace` style hint, as now), 16 pt base for the prompt (existing), 11 pt for key caps. Sizes always derive from `font()` so text scale applies.

Finger-zone tints (keyboard diagram only; always paired with a text label, see 5.2):

| Finger | Hue         |
| ------ | ----------- |
| Pinky  | `#B07AA1` |
| Ring   | `#4E79A7` |
| Middle | `#59A14F` |
| Index  | `#EDC948` |
| Thumb  | `#9C755F` |

Tints are drawn at about 20% opacity under the key cap. They are decorative; the finger name is always given in text too.

---

## 5. On-screen keyboard (`ui/KeyboardWidget`, new)

A `QWidget` painted with `QPainter`; no focus (`Qt::NoFocus`), so it never steals keys from the typing widget. It replaces the Typing.com hand overlay with a **finger-zone diagram**, which is what `teaching-curriculum.md` asks for ("compact keyboard diagram with target keys and suggested fingers").

### 5.1 Layout

US QWERTY, 5 rows, unit = 1 key. Row widths: number row 13 keys plus backspace 2u; top row Tab 1.5u, `Q`..`P`, `[ ] \`; home row Caps 1.75u, `A`..`;`, `'`, Enter 2.25u; bottom row Shift 2.25u, `Z`..`/`, Shift 2.75u; space row with the space bar 6.25u. Two-symbol keys show the shifted symbol small above the base symbol.

Size: about 640 x 230 px at 100% text scale; scales with `font()`. If the available height is under 230 px (small windows), the widget hides itself and the finger line (5.2) is shown instead. A "Show keyboard" toggle is optional (see 11).

### 5.2 Key states

| State            | Look                                                   | Trigger                                             |
| ---------------- | ------------------------------------------------------ | --------------------------------------------------- |
| Normal           | keyCap, thin border, keyText                           | default                                             |
| Zone tint        | finger tint under the cap                              | always, if guide is on                              |
| **Target** | `target` fill, inverted text, **2 px outline** | expected key of the current character               |
| Shift target     | the opposite-hand Shift key also gets Target           | expected character is uppercase or a shifted symbol |
| Pressed          | 120 ms lighter fill                                    | physical key press                                  |
| Wrong            | 200 ms red outline plus a small "x" glyph on the key   | wrong character was accepted into the Attempt       |
| Lesson key       | slightly brighter cap                                  | key is in the lesson's `targetKeys`               |

Target and Wrong are never colour-only: outline and glyph carry the meaning.

**Finger line** under the keyboard, plain text: `Next: F · left index finger`. This text is also the widget's `accessibleDescription`, updated on every character, so screen readers get the same help.

### 5.3 Data it needs (Qt-free, testable)

New header `application/KeyboardLayout.h` (no Qt):

```cpp
namespace typing::application {
enum class Hand { Left, Right, Either };
enum class Finger { Pinky, Ring, Middle, Index, Thumb };

struct KeyInfo {
    char32_t base;          // 'f', ';', ' ' ...
    char32_t shifted;       // 'F', ':', 0 if none
    Hand hand;
    Finger finger;
    int row;                // 0..4
    double xCenter;         // 0.0 .. 1.0 across the keyboard width (used by falling letters)
};

class KeyboardLayout {
public:
    static const KeyboardLayout& usQwerty();
    [[nodiscard]] const KeyInfo* find(char32_t typed) const noexcept;   // 'F' and 'f' both find the F key
    [[nodiscard]] bool needsShift(char32_t typed) const noexcept;
    [[nodiscard]] std::string keyId(char32_t typed) const;              // "f", "space", "semicolon" (same ids as lesson JSON)
    [[nodiscard]] std::string fingerLabel(char32_t typed) const;        // "left index finger"
};
}
```

Key ids deliberately match lesson `targetKeys` (`"space"`, `"semicolon"`), so "lesson key" highlighting is a direct lookup. Only US QWERTY is supported, which matches the architecture doc's open decision about layouts.

### 5.4 API

```cpp
namespace typing::ui {
class KeyboardWidget final : public QWidget {
    Q_OBJECT
public:
    explicit KeyboardWidget(QWidget *parent = nullptr);
    void setLessonKeys(const std::vector<std::string>& keyIds);
    void setTarget(char32_t expected);        // 0 clears
    void flashPressed(char32_t typed);
    void flashWrong(char32_t typed);
    void setGuideVisible(bool visible);       // preference
    QSize sizeHint() const override;
};
}
```

Wiring: `LiveTypingWidget` gains one signal, `keyJudged(char32_t typed, char32_t expected, bool correct)`, emitted from `applyCommittedText()` where the correct/incorrect decision is already made, and a `currentExpected()` helper that returns the code point at `typedLength()` (or 0 when complete). The owning view connects both to `KeyboardWidget`. Domain code is untouched.

---

## 6. `LiveTypingWidget` (restyle, same API)

Keep: `setPrompt`, `restart`, `setPaused`, `setAccessibilityPreferences`, `attempt()`, `lastNotice()`, signals `attemptUpdated`, `attemptCompleted`; the focus, IME and Backspace rules.

Restyle only:

- Prompt card: rounded `QTextEdit` as today, 14 px radius, focus border uses `Highlight` (already so). Keep the 2 px border.
- Per-character formats stay exactly as in `renderPrompt()`: Correct = green, semi-bold, single underline; Incorrect = red, background, strike-through, wave underline; Current = highlight background, bold, dash underline; Pending = muted. **These cues must not be removed**, because they satisfy the "not by colour alone" rule and the existing accessibility tests.
- Add a visible **Space marker**: a pending or incorrect space renders as a faint `·` only when the user is on a space or has typed a wrong one, so "a space was expected" is clear. Implement with a format on the character, not by changing the prompt string (scoring needs the real text).
- The legend label and status banner stay, but the banner becomes a single line under the card; legend text is shortened.
- Add a small **idle hint**: after 6 seconds without input while `InProgress`, show a quiet note "Paused: start typing to continue" and call `attempt_->pause()`; the next accepted key calls `resume()`. This uses the backend's existing `pause/resume`. Controlled by a constant for now (see 11).
- New optional property `setPresentation(Presentation)` (section 7). `Presentation::Text` is the default, so current screens do not change.

---

## 7. Typing presentations

Every presentation is a read-only **view of the same `Attempt`**. Input still goes only through `LiveTypingWidget`.

```cpp
enum class Presentation { Text, Tiles, FallingLetters, FallingWords };
```

Internally `LiveTypingWidget` holds a small `QStackedLayout`: the existing `QTextEdit` plus one painter widget per presentation. After every `renderPrompt()` it asks the visible view to `update()` with the new `statuses()` and `typedLength()`.

### 7.1 Text (default)

Existing behaviour (see section 6). Used for sentences, drills and all Practice-mode passages.

### 7.2 Tiles (short drills, 12 characters or fewer)

For first-contact drills like `j j j j` or `fff jjj`:

- One square tile per code point (spaces are narrower tiles), centred, 6 px gap.
- Tile states follow `CharacterStatus`: Pending = card colour; Current = `target` fill with outline; Correct = green tint + check glyph; Incorrect = red tint + "x" glyph.
- Because Attempt advances on a wrong key, a wrong tile **stays red** and the cursor moves on. (Typing.com's tiles ignored wrong keys; FlowType's backend does not.) Backspace removes the last tile's state.
- First-contact hint: while nothing is typed, show "Start typing" above the first tile; it disappears on the first accepted key.

### 7.3 Falling letters (key-position training)

- Four horizontal lanes stacked above the keyboard, lowest lane = current character, the three above = the next three.
- Each tile's x position is `KeyboardLayout::find(ch)->xCenter * widgetWidth`, so it sits directly above its key. Space sits above the space bar. Shifted characters use the base key's x and show a small "Shift" tag.
- Typing the correct key: the lowest tile disappears and the stack drops one lane in 150 ms (`QVariantAnimation`).
- Wrong key: the lowest tile shakes for 200 ms and shows the "x" glyph; because the Attempt advances, the tile still leaves, and the miss is counted by the backend as usual.
- With "reduce motion" off (default) animations run; see 10 for a static fallback.
- No time pressure: letters do not fall on a clock.

### 7.4 Falling words (the simple game that replaces the platform game)

The platform game's job is word practice with a bit of fun. FlowType's version is deliberately simple:

- The screen's `text` is split on spaces into words; a play area about 640 x 220 px shows the **current word** large, centred, with up to 2 upcoming words smaller and fading above it (they appear to "fall" into place when the current word is cleared).
- The current word shows per-character state exactly like text mode. A small progress dots row shows words done / total.
- When the last character of a word and the following space are typed, the word does a short pop (scale 1.0 to 1.1 to 0, 200 ms) and the next word slides down.
- No lives, no game over, no timers. A background tint is picked per lesson from the lesson id hash (decorative only).
- Used in the middle and end of lessons (for example in the review lesson), chosen by data (section 9).

Both falling presentations still scroll with `statuses()`, so `ScoreCalculator` results are identical to text mode.

---

## 8. Result card and lesson flow

### 8.1 `ResultCard` (new, replaces the feedback label and button swap)

Today a finished typing screen sets `screenFeedbackLabel_` text and toggles `continueButton_`. The card keeps that logic (`onTypingScreenCompleted()` and `continueCurrentScreen()` are unchanged) and presents it better:

```
  ┌──────────────────────────────────────────────┐
  │  Screen complete                      ★ ★ ☆  │
  │  44 WPM   ·   96.0% accuracy   ·   3 errors  │
  │  Needed 80% to continue.                     │
  │  [ Restart screen ]            [ Next screen ]│
  └──────────────────────────────────────────────┘
```

- Values come from `ScoreCalculator::evaluate(*attempt)`: `wpm`, `accuracy`, `incorrectCharacters`, `correctedCharacters`.
- **Pass** means `accuracy >= lesson->completion.minimumAccuracyPercent` (the existing rule). On fail the card shows "You reached 72%. This screen needs 80%. Restart it and try again." with Continue disabled; existing text is kept.
- **Stars** are derived on the fly from accuracy, not stored (no schema change, since `bestAccuracy` is already saved): 1 star at the pass threshold, 2 stars at 95%, 3 stars at 98%. These cut-offs are a **proposal** based on what Typing.com showed (88% gave 1 star, 99 to 100% gave 3); they live in a pure function `application::starsFor(accuracy, passThreshold)` so they are easy to tune and unit-test.
- Tone follows the curriculum doc: actionable, never shaming, and not speed-only. A small line names the keys with the most errors on this screen when `keyErrors` has data ("Most missed: F, J").
- Stars always have a text label ("2 of 3 stars") for screen readers.
- Enter activates the primary button, matching the app's keyboard-first design.

### 8.2 Course page (`TeachingView::buildCoursePage`)

Keep `QListWidget` (object name `lessonList`) for keyboard access and tests, but show richer rows:

- Row text stays `"%order · %title — %state"`, where state is `Locked`, `Ready`, or `Complete · N attempts · best X%`.
- Add the star count (derived from `bestAccuracy`) and the lesson's keys as small tags via a custom `QStyledItemDelegate`, painting from the existing `Qt::UserRole + 1` data (`lessonKeysLabel`).
- The details label under the list keeps its text; add finger guidance as its own paragraph.

### 8.3 Lesson page (`TeachingView::buildLessonPage`)

Top to bottom, replacing the current stack of labels:

1. Header: Back, lesson title, `Screen N of M · Learn | Practice | Review`.
2. Progress line (section 3).
3. Instruction card: `screenInstructionLabel_` text, plus the lesson `instruction` and `fingerGuidance` in a collapsible "Hand and finger help" section (collapsed after the first screen of a lesson).
4. Typing area: `LiveTypingWidget` with the screen's presentation.
5. `KeyboardWidget` (hidden on instruction and reflection screens only if there is no key to show).
6. Result card or action row: Pause / Restart screen / Continue (existing object names `lessonPauseButton`, `lessonRestartButton`, `lessonContinueButton`).

**Instruction screens** get a "key found" interaction in place of a video: if the screen declares a `targetKey` (section 9), the card says "Press the **F** key with your left index finger"; any wrong key turns the key box red and keeps it red; the right key turns it green, shows a short confirmation and enables Continue. This is a UI-only interaction on an instruction screen; it does not change `LessonRunner` (instruction screens still complete with 100%).

**Completion page** keeps the title, review text, Repeat lesson and Return to lessons (object names unchanged) and adds the lesson's best star rating and best accuracy from `LessonProgress`.

### 8.4 Practice mode (`PracticeView`)

Existing controls remain (category and difficulty combos, New Prompt, Restart, live metrics, summary box, history label, Clear History, adaptive group). Restyle:

- Live metrics row: four compact cards (WPM, Accuracy, Errors, Time) in one line; same labels and update timer (100 ms). Texts stay `WPM: 42.0`, `Accuracy: 96.0%`, `Errors: 2`, `Time: 31.2s` because tests read them.
- Typing area uses `Presentation::Text`, with the on-screen keyboard below it and the same finger line.
- Summary: use the `ResultCard` layout, but with Retry Prompt and New Prompt as actions (object names `summaryRetryButton`, `summaryNewPromptButton`) and stars hidden (stars are for lessons).
- "Personalized practice" group box becomes a card: shows the selected weak keys as key-cap chips and the generator's `explanation` text; Start drill and Dismiss keep their object names.

---

## 9. Lesson data additions (backward compatible)

Current schema: screens have `id`, `kind`, `instruction`, `text`. Add **optional** fields only, so `foundation.json` still validates unchanged:

```json
{
  "id": "find-f",
  "kind": "instruction",
  "instruction": "Place your left index finger on the F key and press it.",
  "targetKey": "f"
},
{
  "id": "index-drill",
  "kind": "typing",
  "instruction": "Reach for F and J, then return to the home position.",
  "text": "fff jjj fj jf f j",
  "presentation": "tiles"
}
```

| Field                                          | Allowed values                                            | Default      | Notes                                                                             |
| ---------------------------------------------- | --------------------------------------------------------- | ------------ | --------------------------------------------------------------------------------- |
| `presentation` (typing screens)              | `text`, `tiles`, `fallingLetters`, `fallingWords` | `text`     | `tiles` only when `text` has 12 code points or fewer (loader error otherwise) |
| `targetKey` (instruction screens)            | a key id such as `"f"`, `"space"`                     | none         | enables the key-found interaction                                                 |
| `completion.starAccuracyPercents` (optional) | `[t2, t3]`                                              | `[95, 98]` | overrides the star cut-offs per lesson                                            |

Code changes: `domain/Lesson.h` (`enum class TypingPresentation`, two new fields on `LessonScreen`/`LessonCompletionCriteria`); `JsonLessonContentRepository.cpp` (parse and validate, with the same error style `label + " ..."`); `resources/lessons/lesson.schema.json` (add the properties; keep `schemaVersion` at 1 because the change is additive. Check that the loader does not reject unknown properties in older builds). Add a loader test in `tests/application/JsonLessonRepositoryTest.cpp`.

Suggested use in the existing course (data only, no code): first screen of "Find F, J, and Space" uses a `targetKey` of `f` then `j`; the index drill uses `tiles`; the later drills use `fallingLetters`; `home-row-review` ends with a `fallingWords` screen built from words that use only learned keys.

---

## 10. Accessibility, preferences and edge cases

| Concern                                            | Spec                                                                                                                                                                                                                                                    |
| -------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Text scale (100/125/150)                           | `MainWindow::applyPreferences()` already scales every child by its `baseFontPointSize` property. New widgets derive geometry from `fontMetrics()` and must be created before `applyPreferences()` runs or get the property set on construction. |
| High contrast                                      | All colours come from `Theme` tokens resolved against the active `QPalette`. Finger tints are hidden in high contrast.                                                                                                                              |
| Character feedback off (`showCharacterFeedback`) | Text view already drops formats. Tiles, falling views and keyboard "Wrong" flash must also stop colouring; they only show a neutral state.                                                                                                              |
| Sound                                              | Existing `QApplication::beep()` on an incorrect key; no new audio dependency.                                                                                                                                                                         |
| Reduce motion                                      | Add a constant `kAnimationsEnabled`. When off (for example under `QT_QPA_PLATFORM=offscreen` tests, or a future setting), views snap with no animation. Tests should run with animations off.                                                       |
| Focus                                              | Only `LiveTypingWidget` takes keyboard focus. Keyboard and card widgets are `Qt::NoFocus`. Tab order stays Back, typing area, Pause, Restart, Continue.                                                                                             |
| Screen readers                                     | Keyboard widget `accessibleName` = "On-screen keyboard"; its description is the finger line. Stars have text. The status banner is updated on every key (existing).                                                                                   |
| Paste, shortcuts, IME                              | Unchanged (blocked or handled in `LiveTypingWidget`).                                                                                                                                                                                                 |
| Backspace                                          | Allowed. UI shows the removed character returning to Pending and the keyboard target moving back.                                                                                                                                                       |
| Very small windows                                 | Keyboard hides below its minimum height; the finger line stays.                                                                                                                                                                                         |
| Wayland / XWayland                                 | No platform-specific code; everything is plain Widgets painting.                                                                                                                                                                                        |

---

## 11. Optional backend additions (each is its own small task)

These are only needed if you want the matching UI feature; none is required for sections 3 to 10.

| Feature                       | Backend change                                                                                                                                                                                                                   |
| ----------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| "Show keyboard guide" setting | New bool on `domain::ProfilePreferences`, load/save in `JsonProgressRepository` (versioned), a checkbox in `SettingsView` (object name `keyboardGuideCheck`), and one line in `applyPreferences()`.                    |
| Idle auto-pause delay         | Constant first; later an int on `ProfilePreferences`.                                                                                                                                                                          |
| Timed 1-minute test           | `Attempt::finish(now)` already ends an attempt early. Add a `QTimer` in `PracticeView` that calls `finish()` after 60 s and shows a countdown; `ScoreCalculator` already handles partial attempts. No new domain code. |
| Saved stars                   | Not needed (derived from `bestAccuracy`). Only add storage if stars should be awarded per screen.                                                                                                                              |

---

## 12. Build and file changes

New UI files go in `cpp/include/ui/` and `cpp/src/ui/`, and must be added to the `qt_add_executable(typing_speed_tester ...)` list in `cpp/CMakeLists.txt`. Qt-free files go into the `typing_application` static library list. No new Qt module is needed (Widgets only; the app still sets `CMAKE_CXX_STANDARD 20`).

```
cpp/include/application/KeyboardLayout.h      cpp/src/application/KeyboardLayout.cpp   (typing_application)
cpp/include/application/StarRating.h          cpp/src/application/StarRating.cpp       (typing_application)
cpp/include/ui/Theme.h
cpp/include/ui/KeyboardWidget.h               cpp/src/ui/KeyboardWidget.cpp
cpp/include/ui/ResultCard.h                   cpp/src/ui/ResultCard.cpp
cpp/include/ui/TypingViews.h                  cpp/src/ui/TypingViews.cpp               (tiles, falling letters, falling words)
cpp/include/ui/LessonListDelegate.h           cpp/src/ui/LessonListDelegate.cpp
tests/application/KeyboardLayoutTest.cpp      tests/application/StarRatingTest.cpp
tests/ui/KeyboardWidgetTest.cpp               tests/ui/ResultCardTest.cpp
```

Existing files touched: `LiveTypingWidget` (signal, presentation, idle pause), `TeachingView` (lesson page layout, result card, key-found interaction), `PracticeView` (metric cards, keyboard, summary card), `MainWindow` (home cards, window size, header), `domain/Lesson.h`, `JsonLessonContentRepository.cpp`, `lesson.schema.json`, `tests/*/CMakeLists.txt`.

Tests to keep green (object names and strings they rely on): `lessonList`, `lessonStartButton`, `lessonContinueButton`, `lessonPauseButton`, `lessonRestartButton`, `returnToLessonsButton`, `repeatLessonButton`, `lessonTypingWidget`, `backToCourseListButton`, `practiceBackButton`, `summaryRetryButton`, `summaryNewPromptButton`, `adaptiveRecommendButton`, `adaptiveStartButton`, `adaptiveDismissButton`, `settingsBackButton`, `textScaleCombo`, `highContrastCheck`, `visualFeedbackCheck`, `soundFeedbackCheck`, `saveSettingsButton`, `typingStatusLegend`, plus the metric strings `WPM:`, `Accuracy:`, `Errors:`, `Time:`.

Unit tests for the new Qt-free code: `KeyboardLayoutTest` (finger and hand for every letter, shift detection for `F`, `:`, `!`, space centre), `StarRatingTest` (boundaries 79.9 / 80 / 94.9 / 95 / 97.9 / 98, a custom threshold). UI tests run offscreen with animations off, as the README already describes.

---

## 13. Suggested implementation order

1. `KeyboardLayout`, `StarRating` plus tests (Qt-free, no UI risk).
2. `Theme.h` and `KeyboardWidget`; wire `keyJudged` and `currentExpected()` in `LiveTypingWidget`; show the keyboard in `TeachingView` and `PracticeView`.
3. `ResultCard` in `TeachingView`, then in `PracticeView`.
4. Lesson data fields, loader and schema changes, then the Tiles presentation and the `targetKey` interaction.
5. Falling letters, then falling words.
6. Home page cards, window size, course list delegate, progress line.
7. Optional items from section 11.

Each step can be committed and tested on its own, matching the repository's "small, independently reviewable" rule.
