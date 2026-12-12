# Typing.com keyboard layouts and what changes in the lessons

Site facts checked live on 12 December 2026 in a logged-out Chrome session, on Learn the Keys 1, chapter 1 ("J, F, and Space"). I read all 30 layouts twice: once in a first pass, and again in a second live pass that re-read every layout and matched the first. Sections 8 to 16 are the lesson-change plan, worked out by logic from those facts plus standard layout knowledge. **Appendix A has the full key map of every layout**, and the same data is in `Keyboard Layouts Data.json`.

## How to read this document

Every claim carries one of these tags where it matters:

- **[V] Verified**: I saw it on the live site.
- **[S] Standard layout**: it comes from how the layout is normally built, not from the Typing.com page. Not seen on screen.
- **[I] Inferred**: worked out from verified facts plus the US lesson text.

Key grids were read from the page text, which lists keys in DOM order. Letter rows are reliable. Punctuation positions are less certain, so check any layout visually before relying on them.

## 0. The home-row rule: what holds and what does not

Your rule: every keyboard is typed with the same home row, so apply that. Here is how far it goes.

**It holds for fingers and positions, on all 30 layouts [S].**

- The home keys are always the physical keys at A S D F (left hand) and J K L ; (right hand). Fingers rest on them the same way on every layout.
- Every other key is reached by the same finger from the same home key: R is left index up from F, comma is right middle down from K, and so on. Only the glyph printed on the key changes.
- ISO keyboards (most non-US layouts) add an extra key left of Z and an extra key at the end of the home row. Fingers do not change. The left pinky covers the first extra key and the right pinky covers the second.

**It does not hold for the letters sitting on the home row.**

- US, British, Canadian and most others: home row is A S D F / J K L ;
- AZERTY: Q S D F / J K L M
- Dvorak: A O E U / H T N S
- Colemak: A R S T / N E I O
- Türkçe F: U İ E A / K M L Y
- Hebrew: ש ד ג כ / ח ל ך ף
- Spanish, Italian, Nordic, German and others: the right-pinky `;` key carries a letter (Ñ, Ò, Ø, Æ, Ö, Ç, Č, É and so on).

So "J, F, and Space" is the home row only on QWERTY-letter layouts, AZERTY and QWERTZ. On Dvorak the J glyph is on a bottom-row key [V]. That is what the site teaches today, and it is a bad fit for your rule.

**My direct opinion:** teach by position and print the glyph. Do not teach by glyph and recompute the finger. Section 8 explains why.

## 1. Summary of what the site does

1. Typing.com offers **30 keyboard layouts** in one dropdown [V]. This matches the support article.
2. The lessons are written around **Latin letter names**: "Type the J key", "T, S, and L Keys". The site's own blog says it teaches QWERTY because it is the most common. Picking another layout re-labels and re-positions the on-screen keyboard but keeps the same letter sequence [V].
3. When you change layout, the site regenerates the keyboard graphic, the highlighted key, the hands overlay and the finger sentence on key-prompt screens [V].
4. The site does not rewrite fixed text. Verified: the chapter 6 coach screen still gives US-layout advice under Dvorak [V].
5. The direction phrase is not reliably recomputed. Verified: "up and to the right one key" for the T key appears under both US and Dvorak. In Dvorak, T is a home-row key (right middle), so the phrase is wrong there [V, with the Dvorak position from S].

## 2. Where the layout is set

| Place                | Path                                                                                                | Notes                                                                                                                                                                                |
| -------------------- | --------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Inside any lesson    | The "Keyboard Settings" gear link at the top right of the on-screen keyboard                        | Dialog: Show Keyboard, Show Hands, Right Hand Only, Left Hand Only, Animated Hands, Live Speed & Accuracy, Keyboard Letter Case (Uppercase or Lowercase), Keyboard Layout, Save [V]. |
| Logged-in account    | Your name, then Account Settings, then Language & Keyboard, then Keyboard Layout                    | From the support article. Not tested, since I was logged out.                                                                                                                        |
| Teacher, whole class | Classes, then Advanced Options, then Keyboard Settings, then Keyboard Layout, then Save All Changes | From the support article. Per-student layouts need PLUS.                                                                                                                             |

- The support article says the site layout must match the computer's own keyboard setting.
- A teacher can lock these settings, so some options may be greyed out for a student.
- As a guest, the layout I saved stayed in place when I opened another lesson in the same browser [V].

**"Need help deciding?"** opens "Select Your Keyboard Language" with 14 choices: English, French, Spanish, Icelandic, Chinese, Italian, Danish, Japanese, German, Norwegian, Estonian, Portuguese, Finnish, Swedish [V].

- I opened only the English path. It shows "Identify Your Keyboard": "Which of the following key placements most closely represents your keyboard layout?". It compares the right-hand key cluster (`[ ] \`, `'`, `enter`, `/`, `shift`) for US Standard, British (PC), British and Canadian (English).
- Croatian, Turkish, Hebrew, Dvorak and Colemak are not in the 14 languages.
- The other 13 language paths were not opened.

## 3. The 30 layouts

Layouts are listed in dropdown order. "QWERTY letters" means Q W E R T Y U I O P / A S D F G H J K L / Z X C V B N M. The last column is the first prompt of chapter 1 for the J key, captured for every layout [V].

| #  | Dropdown label             | Value | Letters                                                                         | What else differs from US on the drawn keyboard                                                                                                                                                                                   | J prompt                                        |
| -- | -------------------------- | ----- | ------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| 1  | United States Standard     | 1     | QWERTY letters                                                                  | Baseline                                                                                                                                                                                                                          | Use your right index finger to:                 |
| 2  | British (PC)               | 31    | QWERTY letters                                                                  | Top-left key is \| and \. Shift+2 is ", shift+3 is £. The `'` key also carries @. An extra ~ and # key at the end of the home row.                                                                                             | right index                                     |
| 3  | British                    | 13    | QWERTY letters                                                                  | Same as the US grid except £ replaces # on the 3 key.                                                                                                                                                                            | right index                                     |
| 4  | Canadian (English)         | 5     | QWERTY letters                                                                  | Identical to the US grid as drawn.                                                                                                                                                                                                | right index                                     |
| 5  | Canadienne (Français)     | 4     | QWERTY letters                                                                  | Top-left key shows Ù. ? sits on 6. After P: a ¨ and ^ key, then Ç and À. È at the end of the home row. The bottom-right keys carry ' , " . and É. No { [ } ] \| keys appear.                                                | right index                                     |
| 6  | Español (America Latina)  | 23    | QWERTY letters                                                                  | Extra < > key. Ñ ¿ ¡ º Ç and the accent keys ´ ¨ ` appear. AltGr ("gr") appears in the space row.                                                                                                                          | right index                                     |
| 7  | Español (ISO)             | 17    | QWERTY letters                                                                  | Extra < > key. Ñ Ç ¿ ¡ · and ^ ` ¨ ´ appear. Shift+, is ; and shift+. is :. AltGr.                                                                                                                                         | right index                                     |
| 8  | Français (AZERTY)         | 6     | **A Z E R T Y U I O P / Q S D F G H J K L M / W X C V B N**               | Digits need Shift (symbols on the base row, with ! on the 8 key). É È Ç À Ù § £ appear. Comma, semicolon and colon are on the bottom row. Extra < >. AltGr.                                                                | right index                                     |
| 9  | Italiano                   | 3     | QWERTY letters                                                                  | Extra < >. Ì É È Ç Ò À Ù appear. Shift+, is ;. AltGr.                                                                                                                                                                      | right index                                     |
| 10 | Português (Portugal)      | 7     | QWERTY letters                                                                  | Extra < >. Ç ª º and the accent keys ~ ^ ` ´ appear. AltGr.                                                                                                                                                                   | right index                                     |
| 11 | Português (Brazil ABNT2)  | 33    | QWERTY letters                                                                  | Ç and accent keys. A bottom-right "? /" key is present. AltGr.                                                                                                                                                                   | right index                                     |
| 12 | Português (Brazil ABNT)   | 32    | QWERTY letters                                                                  | Like ABNT2 without the bottom-right "? /" key. AltGr.                                                                                                                                                                             | right index                                     |
| 13 | Português (Brazilian Pro) | 8     | QWERTY letters                                                                  | Identical to the US grid as drawn, plus an AltGr key in the space row.                                                                                                                                                            | right index                                     |
| 14 | Norwegian                  | 9     | QWERTY letters                                                                  | Å Ø Æ. Extra < > (drawn top-left). The U key carries a second label Ü (see section 7). AltGr.                                                                                                                                 | right index                                     |
| 15 | Dansk (Danish)             | 11    | QWERTY letters                                                                  | Å Æ Ø. € on 4. Extra < >. AltGr.                                                                                                                                                                                              | right index                                     |
| 16 | Swedish                    | 12    | QWERTY letters                                                                  | Å Ö Ä. € on 4. Extra < >. The page text also lists an Ü. AltGr.                                                                                                                                                              | right index                                     |
| 17 | Finnish                    | 24    | QWERTY letters                                                                  | Identical to Swedish as listed.                                                                                                                                                                                                   | right index                                     |
| 18 | Deutsch (QWERTZ)           | 14    | **Q-row has Z, Z-row has Y**                                              | Ü Ö Ä and ß, which shows as "SS" in Uppercase mode. Extra < >. AltGr.                                                                                                                                                         | right index                                     |
| 19 | Swiss Deutsch (QWERTZ)     | 15    | **Z and Y swapped**                                                       | Ç on 4, È Ü É Ö À Ä, £ and $. Extra < >. AltGr.                                                                                                                                                                           | right index                                     |
| 20 | Swiss Français (QWERTZ)   | 25    | **Z and Y swapped**                                                       | Accent keys are listed in a different order from Swiss Deutsch (Ü È after P; É Ä À on the home row, no Ö), and the number-row symbols differ (see section 7). Extra < >. AltGr.                                             | right index                                     |
| 21 | Japanese (日本語)          | 19    | QWERTY letters                                                                  | A hiragana character is printed next to each letter key (list below). Punctuation as US.                                                                                                                                          | right index                                     |
| 22 | Chinese (中文)             | 18    | QWERTY letters                                                                  | Chinese punctuation: · on the backtick key, ¥ on 4, …… on 6, 「【 and 」】 on the bracket keys, 、 on backslash, 《 》 on < >.                                                                                                | right index                                     |
| 23 | Croatian                   | 34    | **Z and Y swapped**                                                       | Š Đ Č Ć Ž. Extra < >. AltGr. Modifier keys appear in a different order.                                                                                                                                                      | right index                                     |
| 24 | Estonian                   | 21    | QWERTY letters                                                                  | Ü Õ Ö Ä. € on 4. An en-dash key. Extra < >. AltGr.                                                                                                                                                                           | right index                                     |
| 25 | Icelandic                  | 10    | QWERTY letters                                                                  | Ö Ð Æ Þ and ´. Extra < >. AltGr.                                                                                                                                                                                             | right index                                     |
| 26 | Türkçe F                 | 36    | **F G Ğ ı O D R N H P / U i E A Ü T K M L Y Ş / W J Ö V C Ç Z S B** | Q and X sit at the end of the number row. `W` sits at the far left of the bottom row. In Uppercase mode the page prints both ı and i as `I`; Lowercase mode shows them apart. Modifier keys read "control, option, command". | **Move your left pinkie down to:**        |
| 27 | Türkçe Q                 | 26    | QWERTY letters plus Ğ Ü Ş İ I Ö Ç                                         | Dotted and dotless I keys. Extra < >.                                                                                                                                                                                             | right index                                     |
| 28 | Hebrew                     | 37    | QWERTY positions, Hebrew letters printed on each key (list below)               | The Latin letter is kept next to the Hebrew letter.                                                                                                                                                                               | right index                                     |
| 29 | Dvorak                     | 16    | **' , . P Y F G C R L / A O E U I D H T N S / ; Q J K X B M W V Z**       | [ ] move to the number row. / = move to the top row.                                                                                                                                                                              | **Move your left middle finger down to:** |
| 30 | Colemak                    | 27    | **Q W F P G J L U Y ; / A R S T D H N E I O / Z X C V B K M**             | Semicolon sits where P is on QWERTY.                                                                                                                                                                                              | **Move your right index finger up to:**   |

**Japanese key labels, in letter-key order:**

- Top row: Q た, W て, E い, R す, T か, Y ん, U な, I に, O ら, P せ
- Home row: A ち, S と, D し, F は, G き, H く, J ま, K の, L り
- Bottom row: Z つ, X さ, C そ, V ひ, B こ, N み, M も

**Hebrew key labels, in letter-key order:**

- Top row: Q /, W ', E ק, R ר, T א, Y ט, U ו, I ן, O ם, P פ
- Home row: A ש, S ד, D ג, F כ, G ע, H י, J ח, K ל, L ך, ; ף
- Bottom row: Z ז, X ס, C ב, V ה, B נ, N מ, M צ, comma ת, period ץ

## 4. Screen formats in a lesson

Chapter 1 ("J, F, and Space") has **11 screens**. I walked the first three. The other formats below were seen in other places and are marked.

| Format          | What it looks like                                                                                                                                                                                                                                                    | Depends on the layout?                                             |
| --------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| Intro video     | A 0:44 video with a "Skip Video" button that is greyed out for the first few seconds. It showed on my first load. On my later visit it went straight to the first key prompt.                                                                                         | No. It is a fixed recording. I did not play it.                    |
| Key prompt      | "Howdy! [finger sentence]" above "Type the [X] key". Pressing the key turns the box green.                                                                                                                                                                            | **Yes.** The finger sentence and the highlighted key change. |
| "You Found It!" | "Remember where that [X] key is, because we're going to practice it now! Press ENTER to continue."                                                                                                                                                                    | Only the letter name.                                              |
| Drill strip     | A row of 8 boxes. The current box is blue and a "Start Typing!" tooltip sits on the first one. A wrong key does not advance and lowers accuracy. A toast reads "The timer has been paused. Resume typing to continue." Live WPM and accuracy show above the keyboard. | Not verified under other layouts.                                  |
| Results card    | "You're doing great!" or "Sweet! Keep it up!". It shows speed in WPM, accuracy, and stars out of 3. Redo and Continue buttons, "Back to Lessons", and a "Lesson Progress" strip ("2/11 Screens Completed").                                                           | No.                                                                |
| Coach screen    | A laptop mascot with a speech bubble and a Continue button.                                                                                                                                                                                                           | **Text is fixed**, so it can be wrong for a layout.          |
| Falling letters | Letters drop down lanes. The coach screen says they are "aligned with their location on the keyboard".                                                                                                                                                                | **Yes, by its own description.** Verified in US only.        |
| Extras          | Ad rail with Report An Ad and Remove Ads. A banner reading "Don't lose your progress! Create a free account…". A Caps Lock warning. Read Aloud, Sounds and Redo in the top bar.                                                                                      | No.                                                                |

### What each walked screen asked for (US layout) [V]

| Screen | Content                                                                                                                                                                         |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1      | Key prompt for **J** (right index finger), then "You Found It!", then a drill of 8 `j` characters. Result: 96 WPM, 100% accuracy, 3/3 stars, +1,000 XP.                 |
| 2      | Key prompt for **F** (left index finger), then "You Found It!", then a 16-character drill: `f f f j` repeated four times. Result with 94% accuracy: 2/3 stars, +700 XP. |
| 3      | Coach screen: "On this screen, type the letters as they fall." Then falling `f` and `j` letters in lanes above their own keys. I did not play it through.                   |

Screens 4 to 11 of this chapter were not walked, so I cannot say whether Space gets its own prompt or what the later drills contain.

## 5. What the site changes for you when you switch layout [V]

| What               | US Standard                                                   | After switching                                                                                                                                                              |
| ------------------ | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| J key prompt       | "Use your right index finger to:"                             | Dvorak: "Move your left middle finger down to:". Colemak: "Move your right index finger up to:". Türkçe F: "Move your left pinkie down to:". All other layouts: unchanged. |
| T key prompt       | "Move your left index finger up and to the right one key to:" | Dvorak: "Move your right middle finger up and to the right one key to:"                                                                                                      |
| On-screen keyboard | QWERTY                                                        | Redrawn for the chosen layout.                                                                                                                                               |
| Highlighted key    | The J key                                                     | The key that produces J on that layout.                                                                                                                                      |
| Hands overlay      | Home position                                                 | Redrawn.                                                                                                                                                                     |

Note on the Colemak prompt [I]: the Colemak J glyph sits on the QWERTY Y position, which is up and one column left of the right index home key. The site says only "up". The phrase drops the "left".

## 6. What does not change, and where that breaks

### 6a. Fixed text, verified wrong under Dvorak [V]

Chapter 6 ("T, S, and L Keys"), screen 1 coach bubble, seen under Dvorak: "Type the T key by reaching your index finger up from the F key." The next screen names the right middle finger, which is correct for Dvorak, but its direction phrase is not. In Dvorak, T is on the home row and F is on the top row.

### 6b. Probably wrong elsewhere [I]

These texts come from US-layout search snippets, not seen under other layouts.

| Chapter             | US text                                                                                      | Why it breaks                                                                                                                                                                                 |
| ------------------- | -------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 4, C G N            | "move your middle finger down from the D key, which it rests on when not typing"             | In Dvorak and Colemak, D is not the left middle finger's home key.                                                                                                                            |
| 9, Period and Comma | "Type the , (comma) key with your right middle finger… bring your finger back to the K key" | Dvorak: comma is on the top row, left side. AZERTY: comma sits where M is on QWERTY, so right index finger, and the period needs Shift. Colemak: K is no longer the home key for that finger. |

### 6c. Direction phrase (verified, cause unknown) [V]

For the T key, the phrase "up and to the right one key" was identical under US and Dvorak. For J, the direction did change ("down" under Dvorak, none under US). I could not tell how the phrase is built. Treat it as unreliable when you rebuild.

### 6d. Chapter structure assumes QWERTY

Chapter titles name keys by Latin letter: "J, F, and Space", "W, X, and ; Keys", "Period and Comma". On Dvorak and Colemak those groups are no longer the home row, the top row and the bottom row.

## 7. Things on the site that look odd

- **Norwegian, Swedish and Finnish** list an Ü between Y and U in the page text. I checked Finnish by screenshot: it is not a new key. The U key carries a second label, Ü, above the U. Treat the Ü as a label on the U key. I checked only Finnish by eye; Norwegian and Swedish show the same text, so I expect the same.
- **Where the ISO `< >` key is drawn.** For most ISO layouts the page text lists the `> <` key first, in the number row. On the layouts I zoomed (German, both Swiss, Finnish, Estonian, Icelandic) it is drawn at the top-left, where the backtick key would be, and there is no key left of Z. Croatian and Türkçe Q draw it left of Y or Z instead, with a normal first key. Türkçe F has a `W` key at the far left of the bottom row instead, and puts `< >` at the end of the top row. I did not zoom the others, so the placement there is the page-text order only.
- **Uppercase mode hides some letters.** In the default Uppercase setting the site prints `i` and `ı` both as `I`, and `ß` as `SS`. In Lowercase mode I read Türkçe F, Türkçe Q and Deutsch and the real glyphs show: ı, i, İ and ß.
- **Swiss Français** shows number-row symbols (! on 1, ' on 2, ^ on 3, + on 4) that differ from Swiss Deutsch. My understanding is that Swiss German and Swiss French keyboards share the same number row. Check this one by eye before copying it.
- **Chinese**: the parentheses on 9 and 0 look reversed in the page text.
- **ß** displays as "SS" while the keyboard is in Uppercase mode. This is the Uppercase setting being applied to the label.
- **Brazilian Pro** draws a plain US-style grid with an AltGr key, with no Ç.
- Older Typing.com pages found in search had a separate "Dvorak (Part 2)" lesson that tells students to set Dvorak in Account Settings. I did not confirm whether it still exists.

---

# Lesson-change plan (sections 8 to 15)

## 8. The method: define lessons by key position

### 8.1 The position and finger map

This is the same for every layout [S]. "Move" is measured from the finger's home key. It is the rule behind every finger sentence and direction phrase.

| Finger       | Home key (position) | Other positions it reaches           | Move from home                                          |
| ------------ | ------------------- | ------------------------------------ | ------------------------------------------------------- |
| Left pinky   | A                   | Q, Z, extra ISO key left of Z        | Q up; Z down                                            |
| Left ring    | S                   | W, X                                 | W up; X down                                            |
| Left middle  | D                   | E, C                                 | E up; C down                                            |
| Left index   | F                   | R, V, T, G, B                        | R up; V down; T up and right; G right; B down and right |
| Right index  | J                   | U, M, Y, H, N                        | U up; M down; Y up and left; H left; N down and left    |
| Right middle | K                   | I, comma position                    | I up; comma position down                               |
| Right ring   | L                   | O, period position                   | O up; period position down                              |
| Right pinky  | ;                   | P, slash position, ' position, Enter | P up; slash position down; ' position right             |
| Thumbs       | Space               | none                                 | none                                                    |

Position names here are always the **US QWERTY names**, because that is how the existing lesson plan is written. "Position T" means the physical key where US has T, whatever it prints.

### 8.2 Two ways to sequence the lessons

|                                | **Model G: by glyph** (what the site does now)                                  | **Model P: by position** (recommended)                                                        |
| ------------------------------ | ------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| Rule                           | Teach the letters J F, then U R K, and so on in the same letter order on every layout | Teach the same physical keys in the same order on every layout, and print whatever glyph sits there |
| Dvorak chapter 1               | Types J (bottom row, left middle) and F (top row)                                     | Types H and U, which are the home keys under the index fingers                                      |
| Finger and direction text      | Must be recomputed for every layout. The site gets it wrong for T under Dvorak [V].   | Identical on every layout. No per-layout wording.                                                   |
| Coach text with neighbour keys | Breaks (verified, 6a)                                                                 | Correct after swapping the glyph names in                                                           |
| Honours your home-row rule     | No, for Dvorak, Colemak, Türkçe F                                                   | Yes, for all 30                                                                                     |
| Cost                           | Hand-fix of text per layout                                                           | Needs glyph data per layout plus regenerated word drills                                            |
| Weak spot                      | Home row not taught first                                                             | Dvorak and AZERTY chapters can contain punctuation or odd letter sets (section 11)                  |

**Recommendation: Model P.** It is the only model where the lesson text you already have stays correct on every layout. Only the glyph names change. For 24 of the 30 layouts (groups A to C in section 10) it is also nearly a no-op, because their letter positions equal QWERTY apart from the right-pinky slot and the Y/Z swap.

### 8.3 Instruction and direction templates (Model P)

Write each instruction once with placeholders. Here `{g(P)}` means the glyph at position P on the chosen layout, and `{finger(P)}` and `{move(P)}` come from the table in 8.1.

| Where                 | US text today                                                              | Template                                                                                 |
| --------------------- | -------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| Key prompt, home key  | "Use your right index finger to:"                                          | "Use your {finger(P)} finger to:"                                                        |
| Key prompt, reach key | "Move your left index finger up and to the right one key to:"              | "Move your {finger(P)} finger {move(P)} to:"                                             |
| Key to type           | "Type the J key"                                                           | "Type the {name(g(P))} key"                                                              |
| Confirmation          | "Remember where that J key is…"                                           | "Remember where that {name(g(P))} key is…"                                              |
| Ch. 4 coach           | "move your middle finger down from the D key"                              | "…down from the {name(g(D))} key"                                                       |
| Ch. 6 coach           | "Type the T key by reaching your index finger up from the F key."          | "Type the {name(g(T))} key by reaching your index finger up from the {name(g(F))} key."  |
| Ch. 9 coach           | "Type the , (comma) key with your right middle finger… back to the K key" | "Type the {name(g(,))} key with your right middle finger… back to the {name(g(K))} key" |
| Chapter title         | "J, F, and Space"                                                          | "{g(F)}, {g(J)}, and Space" (generated)                                                  |
| Falling-letter lanes  | lanes above the key                                                        | lane above position P                                                                    |

Worked example, **Dvorak**, chapter 1: "Use your right index finger to: Type the H key", then "Use your left index finger to: Type the U key", under the title "U, H, and Space".

Worked example, **Dvorak**, chapter 6: "Type the Y key by reaching your index finger up from the U key." This is correct. The site's current text is not (6a).

`name()` needs a table, since punctuation glyphs need words: `.` period, `,` comma, `;` semicolon, `'` apostrophe, `-` hyphen, `/` slash, `İ` capital dotted I, and so on.

### 8.4 Where Model P cannot be a pure substitution

Four exceptions need hand-written overrides. They are listed in section 11, and the main ones are:

1. **AZERTY chapters 8 and 9**: M and comma trade places and the period needs Shift.
2. **Türkçe Q chapter 3**: the dotted i is not on the I position.
3. **Dvorak chapters 3, 9 and 11**: punctuation lands in "letter" chapters.
4. **Hebrew, Japanese kana**: glyph names are not Latin, and Hebrew runs right to left.

## 9. Position-to-glyph tables

### 9.1 Home row by layout (the eight home keys)

Order: A S D F / J K L ;. The lesson uses positions F and J first.

| Layout                                                                  | Home row                         | Chapter 1 glyphs (F pos, J pos) |
| ----------------------------------------------------------------------- | -------------------------------- | ------------------------------- |
| US, British, Canadian, Brazilian Pro, Japanese (Latin), Chinese (Latin) | A S D F / J K L ;                | F, J                            |
| Layouts with a letter on the ; position (see 9.3)                       | A S D F / J K L then that letter | F, J                            |
| AZERTY                                                                  | Q S D F / J K L M                | F, J                            |
| QWERTZ (German, Swiss, Croatian)                                        | A S D F / J K L then a letter    | F, J                            |
| Türkçe Q                                                              | A S D F / J K L Ş               | F, J                            |
| Dvorak                                                                  | A O E U / H T N S                | U, H                            |
| Colemak                                                                 | A R S T / N E I O                | T, N                            |
| Türkçe F                                                              | U İ E A / K M L Y               | A, K                            |
| Hebrew                                                                  | ש ד ג כ / ח ל ך ף        | כ, ח                          |
| Japanese (kana typing)                                                  | ち と し は / ま の り, then ;   | は, ま                          |

Sources: Dvorak, Colemak, AZERTY, Türkçe F, Hebrew and Japanese letter rows come from the site's own page text [V]. Türkçe F: the site's J prompt is "Move your left pinkie down to:", which puts J at the Z position and confirms the position map [V].

### 9.2 Chapter key sets, layout by layout

This lists the glyph that sits at each chapter position. Positions are in the order of the US chapter title. Layouts not listed here (the "same as US" groups in section 10) use the US letters in every row below.

| Ch | Positions             | Dvorak [S]   | Colemak [S]  | Türkçe F [S] | AZERTY [S]                        | Hebrew [V] |
| -- | --------------------- | ------------ | ------------ | -------------- | --------------------------------- | ---------- |
| 1  | F, J, Space           | U, H         | T, N         | A, K           | F, J                              | כ, ח     |
| 2  | U, R, K               | G, P, T      | L, P, E      | R, ı, M       | U, R, K                           | ו, ר, ל |
| 3  | D, E, I               | E, `.`, C  | S, F, U      | E, Ğ, N       | D, E, I                           | ג, ק, ן |
| 4  | C, G, N               | J, I, B      | C, D, K      | V, Ü, Z       | C, G, N                           | ב, ע, מ |
| 6  | T, S, L               | Y, O, N      | G, R, I      | O, İ, L       | T, S, L                           | א, ד, ך |
| 7  | O, B, A               | R, X, A      | Y, B, A      | H, Ç, U       | O, B, **Q**                 | ם, נ, ש |
| 8  | V, H, M               | K, D, M      | V, H, M      | C, T, S        | V, H, **`,`**             | ה, י, צ |
| 9  | period pos, comma pos | V, W         | `.`, `,` | `.`, B       | **`:`, `;`** (override) | ץ, ת     |
| 11 | W, X, ; pos           | `,`, Q, S  | W, X, O      | G, Ö, Y       | **Z**, X, **M**       | ', ס, ף  |
| 12 | Q, Y, P               | `'`, F, L  | Q, J, `;`  | F, D, P        | **A**, Y, P                 | /, ט, פ  |
| 13 | Z, Enter              | `;`, Enter | Z, Enter     | J, Enter       | **W**, Enter                | ז, Enter  |

Checks: the Dvorak and Colemak letter rows match the page text [V]. The Dvorak J prompt ("left middle finger down") matches J at position C [V and S]. Türkçe F: the J-at-Z position is verified by the site prompt, the rest of the grid is the standard Turkish F layout [S].

**QWERTZ** (German, Swiss Deutsch, Swiss Français, Croatian): only two rows change. Chapter 12 becomes "Q, Z, and P" (position Y holds Z) and chapter 13 becomes "Y and Enter" (position Z holds Y) [V for the swap].

**Türkçe Q** [V]: letters sit where QWERTY has them, except that position I holds the dotless ı. The dotted i (shift İ) is on the key right of Ş (the apostrophe position, right pinky). I confirmed this in the site's Lowercase view. Chapter 3 therefore teaches D, E and ı. Decide whether "I" in the title means ı or i (see section 11).

**Japanese and Chinese** keep the Latin letters in the same positions [V]. Hiragana is printed beside each key [V].

### 9.3 Right-side slots, all 30 layouts

These are the positions that differ even on QWERTY-letter layouts. They drive chapters 9, 11 and 13 and the whole punctuation chapter set. "End of home row" lists extra keys after the `;` position.

| #  | Layout           | `;` position (right pinky home) | End of home row | `/` position        | `,` position | `.` position | Extra keys                                   |
| -- | ---------------- | --------------------------------- | --------------- | --------------------- | -------------- | -------------- | -------------------------------------------- |
| 1  | US               | ;                                 | '               | /                     | ,              | .              | none                                         |
| 2  | British (PC)     | ;                                 | ' then # ~      | /                     | ,              | .              | ISO extra key \| left of Z                   |
| 3  | British          | ;                                 | '               | /                     | ,              | .              | £ on 3                                      |
| 4  | Canadian English | ;                                 | '               | /                     | ,              | .              | none                                         |
| 5  | Canadienne       | ; [V]                             | È              | É                    | ,              | .              | none noted                                   |
| 6  | Español LatAm   | **Ñ**                      | `: ;` key     | **Ç**          | ,              | .              | < > (top-left)                               |
| 7  | Español ISO     | **Ñ**                      | ´ then Ç      | -                     | ,              | .              | < >                                          |
| 8  | AZERTY           | **M**                       | `% Ù` key    | **=** (shift +) | ; (shift .)    | : (shift /)    | < > (top-left); `!` is on the 8 key        |
| 9  | Italiano         | **Ò**                      | À then Ù      | -                     | ,              | .              | < >                                          |
| 10 | Português PT    | **Ç**                      | º then ~       | -                     | ,              | .              | < >                                          |
| 11 | Brazil ABNT2     | **Ç**                      | ˆ then `} ]` | ; [V]                 | ,              | .              | extra `? /` key right of the `;` key [V] |
| 12 | Brazil ABNT      | **Ç**                      | `ˆ ~`        | ; [V]                 | ,              | .              | none                                         |
| 13 | Brazilian Pro    | ;                                 | '               | /                     | ,              | .              | AltGr                                        |
| 14 | Norwegian        | **Ø**                      | Æ              | -                     | ,              | .              | < >                                          |
| 15 | Dansk            | **Æ**                      | Ø              | -                     | ,              | .              | < >                                          |
| 16 | Swedish          | **Ö**                      | Ä              | -                     | ,              | .              | < >                                          |
| 17 | Finnish          | **Ö**                      | Ä              | -                     | ,              | .              | < >                                          |
| 18 | Deutsch          | **Ö**                      | Ä then #       | -                     | ,              | .              | < >                                          |
| 19 | Swiss Deutsch    | **Ö**                      | Ä then $       | -                     | ,              | .              | < >                                          |
| 20 | Swiss Français  | **É** [V]                  | `Ä À` key   | -                     | ,              | .              | < > (top-left)                               |
| 21 | Japanese         | ;                                 | '               | /                     | ,              | .              | none                                         |
| 22 | Chinese          | ;                                 | '               | /                     | ,              | .              | none                                         |
| 23 | Croatian         | **Č**                      | Ć then Ž      | -                     | ,              | .              | < >                                          |
| 24 | Estonian         | **Ö**                      | Ä then '       | -                     | ,              | .              | < >                                          |
| 25 | Icelandic        | **Æ**                      | ´              | **Þ**          | ,              | .              | < >                                          |
| 26 | Türkçe F       | **Y**                       | Ş              | `,`                 | **B**    | `.`          | < >                                          |
| 27 | Türkçe Q       | **Ş**                      | İ then `,`   | `.`                 | **Ö**   | **Ç**   | < >                                          |
| 28 | Hebrew           | ף                                | `,`           | `? /` as on US [V]  | ת             | ץ             | none                                         |
| 29 | Dvorak           | **S**                       | `-`           | **Z**           | **W**    | **V**    | none                                         |
| 30 | Colemak          | **O**                       | '               | /                     | ,              | .              | none                                         |

Notes:

- Bold means "different from US". Rows 6 to 20, 23 to 25 are [S] for glyphs and [V] for the extra keys named in section 3.
- AZERTY: comma is the unshifted key at position M (right index). The period is **Shift + the key at the comma position** (right middle) [S]. The doc earlier said "the period needs Shift" and that part is [V]. The exact position is [S].
- Brazil ABNT2/ABNT: the semicolon is on its own bottom-row key, as stated in the original capture [V], so `;` is not on the home row there.
- The Türkçe Q row is now verified by the live capture and the Lowercase view.

## 10. Change catalog by group

Every one of the 30 layouts falls into exactly one group.

| Group                                                 | Layouts                                                                                                      | Count    |
| ----------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | -------- |
| **A: no letter change**                         | 1 US, 2 British PC, 3 British, 4 Canadian English, 13 Brazilian Pro, 21 Japanese (Latin), 22 Chinese (Latin) | 7        |
| **B: letters QWERTY, right-pinky slot differs** | 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 17, 24, 25                                                               | 13       |
| **C: QWERTZ**                                   | 18, 19, 20, 23                                                                                               | 4        |
| **D: AZERTY**                                   | 8                                                                                                            | 1        |
| **E: Türkçe Q**                               | 27                                                                                                           | 1        |
| **F: non-QWERTY letters**                       | 26 Türkçe F, 29 Dvorak, 30 Colemak                                                                         | 3        |
| **G: script overlay**                           | 28 Hebrew (full), 21 Japanese kana mode                                                                      | 1 + mode |

### Group A: nothing to rewrite in the letter chapters

- Lesson text: identical.
- Instructions and directions: identical.
- Only difference: punctuation and symbol positions in Learn the Keys 2 (section 13), and the second extra key on British PC.
- British PC: the extra `#` key is a right-pinky reach at the end of the home row, next to Enter. It only matters for the Enter chapter and Learn the Keys 2 symbols.

### Group B: change the ; slot and add an accented-letter lesson

- Letter chapters 1 to 8 and 12 stay the same. Only the right-pinky slot changes.
- **Chapter 11 ("W, X, and ;")**: the third key is the letter in the table above (Ñ, Ò, Ç, Ø, Æ, Ö, Č and so on), not a semicolon. Retitle chapter 11 to "{W}, {X}, and {glyph at ; position}".
  - Spanish ISO and Italian: the semicolon is Shift + comma [V from the doc].
  - ABNT/ABNT2: semicolon is on its own bottom-row key [V].
  - Canadienne: `;` is kept [I].
- **Chapter 13 ("Z and Enter")**: Enter is still the right pinky. On ISO the Enter key is taller and there is an extra key between `'` and Enter. Add one sentence about it [S].
- **Chapter 9**: the comma and period positions match US [S], so no change.
- **Add** an "Extra letters" chapter (section 14) for the accented letters on the home and top rows.
- **Add** an AltGr mini-lesson where AltGr is needed for common symbols.
- Dead keys (Spanish ´ and ¨, Portuguese ~ ^ ` ´, Canadienne ¨ and ^, Brazilian ABNT accents) need their own short lesson: press the accent key, then the letter [S].

### Group C: QWERTZ

- Chapter 12 title: "Q, Z, and P". Position Y holds Z, which is still a right-index reach.
- Chapter 13 title: "Y and Enter". Position Z holds Y, which is still a left-pinky key.
- Chapter 11 and 13: same right-pinky slot rules as Group B (Ö, Ä, Ü and so on).
- Swiss Deutsch and Swiss Français have no ß [S]. German does, and the site shows it as "SS" in Uppercase mode [V].
- Croatian adds Č Ć Ž Š Đ in the right-pinky slots.

### Group D: AZERTY (hand-written overrides needed)

- Chapter 1 to 6: unchanged.
- **Chapter 7 ("O, B, and A")**: position A holds Q. Title becomes "O, B, and Q".
- **Chapter 8 ("V, H, and M")**: position M holds the comma. Pure substitution teaches comma here, and M moves to the right-pinky home slot.
- **Chapter 9 ("Period and Comma")**: pure substitution teaches `:` and `;`, which is not the point. Override: teach the comma (position M, right index) in chapter 8, and teach the period as **Shift + position comma** in a short Shift lesson.
- **Chapter 11**: W-position holds Z, ;-position holds M.
- **Chapter 12**: Q-position holds A. Title: "A, Y, and P".
- **Chapter 13**: Z-position holds W.
- Digits need Shift [V from the doc]. Learn the Keys 2 "Numbers Letters Numbers" must teach Shift + digit [I].

### Group E: Türkçe Q

- Chapter 3 ("D, E, and I"): position I holds dotless ı [S]. Pick one of two choices:
  - Teach ı at position I and add the dotted i later at the right-pinky `'` position. This keeps the position rule.
  - Teach the dotted i first. This breaks the position rule.
    My opinion: keep the position rule.
- Chapter 9: positions hold Ö (comma position) and Ç (period position), and `.` sits at the slash position [S, verify].
- Chapter 11: Ş at the `;` position [S]. Ğ and Ü sit right of P and fall in no chapter slot, so they go in the extra-letters chapter.

### Group F: Dvorak, Colemak, Türkçe F

- Fixed finger and direction text: unchanged under Model P.
- Chapter titles: generated.
- **Chapter drills**: single-glyph drills (jjjj, fffj) become the new glyph (hhhh, uuuh). Word drills must be regenerated from the glyphs learned so far.
- **Chapter 5, 10, 14**: review content must be regenerated.
- Dvorak: four chapters contain punctuation. Chapter 3 teaches `.`, chapter 11 teaches `,`, chapter 12 teaches `'` and chapter 13 teaches `;`. Chapter 9 teaches V and W. So "Period and Comma" is not a punctuation chapter any more.
- Colemak: closest to QWERTY. 16 of the 26 letter positions change (15 letters, plus the P position, which now holds `;`), so chapter 12 teaches `;`. Q, W, X, Z, C, V, B, M, H, A and the comma and period positions keep their glyphs, so chapters 8 and 13 are unchanged in content.
- Türkçe F: almost every position changes.

### Group G: Hebrew and Japanese kana

- Hebrew: glyph names are Hebrew letters. Text runs right to left. Drill strips and the typing result need a right-to-left mode. The Latin letter stays printed on each key [V].
- Final forms (ך ם ן ף ץ) are on their own keys [V].
- Japanese: two input modes exist. Latin letters (romaji) leave every chapter as US [V]. Kana typing uses the printed hiragana, so glyphs change as for Hebrew. Which mode the site expects was not checked.
- Chinese: letters are Latin (pinyin). Only punctuation changes [V].

## 11. Per-chapter impact matrix (Learn the Keys 1)

Cell key: **same** = text and drills identical to the US plan. **rename** = chapter title or glyph names change only. **override** = hand-written text. **regen** = word drills regenerated.

| Ch | Title            | A (7) | B (13)                   | C QWERTZ (4)                | D AZERTY                      | E Türkçe Q            | F Dvorak / Colemak / Türkçe F        | G Hebrew       |
| -- | ---------------- | ----- | ------------------------ | --------------------------- | ----------------------------- | ----------------------- | -------------------------------------- | -------------- |
| 1  | J, F, Space      | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 2  | U, R, K          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 3  | D, E, I          | same  | same                     | same                        | same                          | **override** (ı) | rename + regen (Dvorak includes `.`) | rename + regen |
| 4  | C, G, N          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 5  | Review 1         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 6  | T, S, L          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 7  | O, B, A          | same  | same                     | same                        | rename (Q)                    | same                    | rename + regen                         | rename + regen |
| 8  | V, H, M          | same  | same                     | same                        | **override** (M, comma) | same                    | rename + regen                         | rename + regen |
| 9  | Period and Comma | same  | same                     | same                        | **override**            | **override**      | rename + regen (Dvorak: V, W)          | rename + regen |
| 10 | Review 2         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 11 | W, X, ;          | same  | rename (letter on `;`) | rename                      | rename (Z, M)                 | rename                  | rename + regen                         | rename + regen |
| 12 | Q, Y, P          | same  | same                     | rename (Z)                  | rename (A)                    | same                    | rename + regen                         | rename + regen |
| 13 | Z, Enter         | same  | note on ISO Enter        | rename (Y) + ISO Enter note | rename (W)                    | ISO Enter note          | rename + regen                         | rename + regen |
| 14 | Wrap-up          | same  | add extra letters        | add extra letters           | add shift digits              | add Turkish letters     | regen                                  | regen          |
| 15 | Assessment 1     | same  | language text            | language text               | language text                 | language text           | regen                                  | regen          |

Group A is 7 layouts with **zero** chapter changes. Group B is 13 layouts with changes in chapters 11, 13, 14 and 15 plus an extra-letters chapter.

## 12. Counting the work

| Work item                                                    | Layouts affected                                                                                             | Effort                                                                                |
| ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------- |
| Glyph table (position → glyph, shift, AltGr) for 30 layouts | 30                                                                                                           | One data file. Roughly 40 keys per layout.                                            |
| Chapter title generation                                     | 30                                                                                                           | One template.                                                                         |
| Instruction and direction text                               | 30                                                                                                           | **One template set**, no per-layout copy. This is the main saving from Model P. |
| Word drills regenerated                                      | 3 non-QWERTY (Dvorak, Colemak, Türkçe F) plus Hebrew                                                       | Needs a word list per language and a generator that only uses learned glyphs.         |
| Hand-written overrides                                       | AZERTY (3 chapters), Türkçe Q (2), Dvorak (3 notes)                                                        | About 8 text blocks.                                                                  |
| New short lessons                                            | AltGr (18 layouts), dead keys (about 6), ISO extra key (all ISO layouts), accented-letter chapter (about 18) | Section 14.                                                                           |

AltGr is drawn on layouts 6 to 20 and 23 to 25, which is 18 layouts and includes Brazilian Pro [V from section 3].

## 13. Learn the Keys 2: what changes per chapter

I only know the chapter names for this course [from the earlier pass]. Everything below is [I] unless marked.

| Chapter                                           | What changes per layout                                                                                                                                                                                                          |
| ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Shift Key and Capitalization                      | Shift fingers are the same: the opposite hand's pinky. ISO left Shift is shorter, so the reach differs slightly. Capitals of Ñ, Ç, É and so on. Türkçe: İ and I are different capitals. ß shows as "SS" in uppercase [V]. |
| Basic Punctuation                                 | Positions of `. , ? ! ' " ; :` differ. See the table below. AZERTY: `?` and `.` need Shift. Dvorak: `?` is Shift + the key at the `[` position.                                                                        |
| Intermediate Punctuation                          | Hyphen, slash, brackets, parentheses move. Chinese punctuation is full-width and different [V].                                                                                                                                  |
| Numbers Letters Numbers                           | Digits sit in the same positions for 29 layouts. **AZERTY digits need Shift** [V]. Dvorak and Colemak keep digits in the same order [S].                                                                                   |
| Advanced Symbols (18 screens)                     | The biggest change: `@ # $ % ^ & * ( ) _ + = { } [ ] \                                                                                                                                                                           |
| Job Application Prep                              | The `@` in email addresses needs AltGr on many layouts. Phone and date formats, accented names, currency and address formats are local.                                                                                        |
| Just for Fun                                      | Text language.                                                                                                                                                                                                                   |
| Final Review, Personalized Practice, Assessment 2 | Regenerate from the glyph set and the language.                                                                                                                                                                                  |

Where the `@` sits [S, check on screen]:

| Layout                                                        | How to type @             |
| ------------------------------------------------------------- | ------------------------- |
| US, Canadian English, Brazil ABNT2                            | Shift + 2                 |
| British PC                                                    | Shift + the `'` key [V] |
| AZERTY                                                        | AltGr + 0                 |
| German                                                        | AltGr + Q                 |
| Spanish (ISO and LatAm), Portuguese PT, Nordic (4), Swiss (2) | AltGr + 2                 |
| Italiano                                                      | AltGr + Ò                |

Every other layout needs a look at the drawn keyboard.

## 14. Language and extra characters

Layout and language are different things. A US keyboard can type Spanish and a Spanish keyboard can type English. I did not check whether the site's drill words change language per layout. The site's 14-language picker (section 2) only chooses a layout.

My suggestion: give each lesson set a **layout** and a **text language**, and default the language from the layout.

| Layout group                                   | Default drill language  | Extra characters to teach                       |
| ---------------------------------------------- | ----------------------- | ----------------------------------------------- |
| US, British, Canadian English, Dvorak, Colemak | English                 | none                                            |
| Canadienne                                     | French (Canada)         | É È À Ç Ù, ^ and ¨ dead keys              |
| Español (2)                                   | Spanish                 | Ñ, ¿ ¡, accent dead key, Ç in ISO           |
| Français AZERTY                               | French                  | É È À Ù Ç direct; ^ and ¨ dead keys       |
| Italiano                                       | Italian                 | À È É Ì Ò Ù direct                        |
| Português PT, ABNT, ABNT2                     | Portuguese              | Ç, Ã Õ via ~ dead key, accents via dead keys |
| Brazilian Pro                                  | Portuguese (Brazil) [I] | AltGr, accents (no Ç key drawn [V])            |
| Norwegian, Dansk                               | Norwegian, Danish       | Å Æ Ø                                        |
| Swedish, Finnish                               | Swedish, Finnish        | Å Ä Ö                                        |
| Deutsch                                        | German                  | Ä Ö Ü ß                                     |
| Swiss Deutsch, Swiss Français                 | German or French        | Ä Ö Ü É È À, no ß [S]                    |
| Croatian                                       | Croatian                | Č Ć Š Ž Đ                                  |
| Estonian                                       | Estonian                | Õ Ä Ö Ü, Š Ž via AltGr [S]                |
| Icelandic                                      | Icelandic               | Þ Ð Æ Ö, accented vowels                    |
| Türkçe F, Türkçe Q                         | Turkish                 | Ğ Ü Ş İ ı Ö Ç                            |
| Hebrew                                         | Hebrew                  | Right-to-left text, final-form letters          |
| Japanese                                       | Japanese                | Hiragana (kana mode) or romaji conversion       |
| Chinese                                        | Chinese (pinyin)        | Pinyin entry; needs an input method             |

Japanese and Chinese raise an extra problem: a typing test measures characters entered, but pinyin and romaji produce different text from what was typed. Decide how to count speed.

## 15. Extra lessons to add

| New lesson               | Needed on                                                 | Notes                                                                                                                                                                                                                                               |
| ------------------------ | --------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ISO extra keys           | Every ISO layout                                          | On a real ISO keyboard the key left of Z is a left-pinky reach and the key before Enter is a right-pinky reach [S]. The site draws the `< >` key at the top-left on most ISO layouts (section 7), so the drawn keyboard may not match a real one. |
| AltGr                    | 18 layouts [V]                                            | Press with the right thumb along with the key [S].                                                                                                                                                                                                  |
| Dead keys                | Español, Português, Canadienne, AZERTY, some Nordic [S] | Accent key first, then letter.                                                                                                                                                                                                                      |
| Accented letters chapter | Group B, C, AZERTY, Turkish                               | Teach home-row and top-row accented letters like any other key, using the position rule.                                                                                                                                                            |
| Shift + digits           | AZERTY                                                    | [V]                                                                                                                                                                                                                                                 |
| Right-to-left drills     | Hebrew                                                    | The drill strip direction, caret direction and results.                                                                                                                                                                                             |
| Kana or IME entry        | Japanese, Chinese                                         | Out of scope until you decide how to score.                                                                                                                                                                                                         |

## 16. Build checklist and data shape

1. **Store each layout as data**: for every physical key position, the base glyph, the shifted glyph, the AltGr glyph and the finger.
2. **Store the chapter plan as positions**, not letters. Example: `{ch: 1, slots: ["F","J","Space"]}`.
3. **Generate every finger sentence** from the position table in 8.1. Do not write "index finger" in any coach bubble.
4. **Generate direction phrases** from the row and column vector in 8.1. Keep the observed wording: "Use your X finger to:" for home keys, "Move your X finger {direction} to:" for reach keys.
5. **Use placeholders in all coach text**: `{g(F)}`, `{g(D)}`, `{g(K)}`, with a `name()` table for punctuation.
6. **Apply the override list** from section 10: AZERTY chapters 7 to 9, 11 to 13; Türkçe Q chapter 3 and 9; Dvorak chapter notes.
7. **Regenerate word drills** from the glyphs learned so far, per language.
8. **Position the falling-letter lanes** from the layout's key columns.
9. **Add the new lessons** in section 15 where the layout needs them.
10. **Check rendering** of each layout visually. Punctuation placement in section 9.3 is the weakest data.

Example data, Dvorak, positions F and J:

```
{ "layout": "dvorak",
  "keys": { "F": {"base": "u", "shift": "U", "finger": "L-index", "home": true},
            "J": {"base": "h", "shift": "H", "finger": "R-index", "home": true} },
  "chapters": [ {"ch": 1, "slots": ["F", "J", "Space"]} ] }
```

## 17. What I did and did not check

**Checked on the live site [V]:**

- The dropdown, with all 30 layouts and their values (read twice).
- The keyboard text of all 30 layouts, read in the first pass and read again in a second live pass. The second pass matched the first.
- Screenshots or zooms of the drawn keyboard for 19 layouts: US, British PC, Canadienne, AZERTY, ABNT2, Finnish, Deutsch, both Swiss, Japanese, Chinese, Croatian, Estonian, Icelandic, Türkçe F, Türkçe Q, Hebrew, Dvorak and Colemak. They match the page text. The other 11 layouts were read from the page text only.
- Lowercase view of Deutsch, Türkçe F and Türkçe Q (this settled ß, ı and i).
- The first J prompt for all 30 layouts (first pass only. The second pass landed on a screen with no key prompt).
- The T prompt under US and under Dvorak, and the chapter 6 coach screen under Dvorak.
- Chapter 1 screens 1 to 3 on US.
- The settings dialog and the English "Need help deciding?" path.

**Worked out by logic, not seen on screen [S] and [I]:**

- Everything in sections 8 to 16 (the lesson plan). The finger map comes from how touch typing is normally taught.
- The pairing of accent keys in A.5 (which label is shifted and which is base) is my reading of the page text.
- The "@" table in section 13.

**Not checked:**

- Chapter 1 screens 4 to 11.
- Chapters 2 to 13 and everything in Learn the Keys 2.
- Whether any drill beyond chapter 1 screen 2 is layout-dependent, or whether drill words change language per layout.
- Coach text under any layout other than Dvorak.
- Shifted and AltGr glyphs. The site only draws the shift label and the base label.
- The logged-in Account Settings page.
- Non-English "Need help deciding?" paths.

## Appendix A. Full key maps for all 30 layouts (live capture, 12 December 2026)

These come from the page text of the lesson keyboard, read for each layout after saving it in Keyboard Settings. A second live pass re-read all 30 layouts and matched the first pass. Raw data is also in `Keyboard Layouts Data.json`.

**Reading the tables.** Columns are the **US QWERTY position names**. The cell is the base glyph the site prints on that physical key. **Bold** means different from US. For Hebrew and Japanese the cell shows the native character, and the Latin letter stays printed beside it.

**A.1 Top row (positions Q to P)**

| #  | Layout                     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 31 | British (PC)               | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 13 | British                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 5  | Canadian (English)         | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 4  | Canadienne (Français)     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 23 | Español (America Latina)  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 17 | Español (ISO)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 6  | Français (AZERTY)         | **A**  | **Z**  | E            | R            | T            | Y            | U            | I            | O            | P            |
| 3  | Italiano                   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 7  | Português (Portugal)      | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 33 | Português (Brazil ABNT2)  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 32 | Português (Brazil ABNT)   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 8  | Português (Brazilian Pro) | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 9  | Norwegian                  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 11 | Dansk (Danish)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 12 | Swedish                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 24 | Finnish                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 14 | Deutsch (QWERTZ)           | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 15 | Swiss Deutsch (QWERTZ)     | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 25 | Swiss Français (QWERTZ)   | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 19 | Japanese (日本語)          | **た** | **て** | **い** | **す** | **か** | **ん** | **な** | **に** | **ら** | **せ** |
| 18 | Chinese (中文)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 34 | Croatian                   | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 21 | Estonian                   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 10 | Icelandic                  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 36 | Türkçe F                 | **F**  | **G**  | **Ğ** | **ı** | **O**  | **D**  | **R**  | **N**  | **H**  | P            |
| 26 | Türkçe Q                 | Q            | W            | E            | R            | T            | Y            | U            | **ı** | O            | P            |
| 37 | Hebrew                     | **/**  | **'**  | **ק** | **ר** | **א** | **ט** | **ו** | **ן** | **ם** | **פ** |
| 16 | Dvorak                     | **'**  | **,**  | **.**  | **P**  | **Y**  | **F**  | **G**  | **C**  | **R**  | **L**  |
| 27 | Colemak                    | Q            | W            | **F**  | **P**  | **G**  | **J**  | **L**  | **U**  | **Y**  | **;**  |

**A.2 Home row (positions A to ;)**

| #  | Layout                     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 31 | British (PC)               | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 13 | British                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 5  | Canadian (English)         | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 4  | Canadienne (Français)     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 23 | Español (America Latina)  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ñ** |
| 17 | Español (ISO)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ñ** |
| 6  | Français (AZERTY)         | **Q**  | S            | D            | F            | G            | H            | J            | K            | L            | **M**  |
| 3  | Italiano                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ò** |
| 7  | Português (Portugal)      | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 33 | Português (Brazil ABNT2)  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 32 | Português (Brazil ABNT)   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 8  | Português (Brazilian Pro) | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 9  | Norwegian                  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ø** |
| 11 | Dansk (Danish)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Æ** |
| 12 | Swedish                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 24 | Finnish                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 14 | Deutsch (QWERTZ)           | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 15 | Swiss Deutsch (QWERTZ)     | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 25 | Swiss Français (QWERTZ)   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **É** |
| 19 | Japanese (日本語)          | **ち** | **と** | **し** | **は** | **き** | **く** | **ま** | **の** | **り** | ;            |
| 18 | Chinese (中文)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 34 | Croatian                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Č** |
| 21 | Estonian                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 10 | Icelandic                  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Æ** |
| 36 | Türkçe F                 | **U**  | **i**  | **E**  | **A**  | **Ü** | **T**  | **K**  | **M**  | L            | **Y**  |
| 26 | Türkçe Q                 | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ş** |
| 37 | Hebrew                     | **ש** | **ד** | **ג** | **כ** | **ע** | **י** | **ח** | **ל** | **ך** | **ף** |
| 16 | Dvorak                     | A            | **O**  | **E**  | **U**  | **I**  | **D**  | **H**  | **T**  | **N**  | **S**  |
| 27 | Colemak                    | A            | **R**  | **S**  | **T**  | **D**  | H            | **N**  | **E**  | **I**  | **O**  |

**A.3 Bottom row (positions Z to /)**

| #  | Layout                     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 31 | British (PC)               | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 13 | British                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 5  | Canadian (English)         | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 4  | Canadienne (Français)     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **É** |
| 23 | Español (America Latina)  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **Ç** |
| 17 | Español (ISO)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 6  | Français (AZERTY)         | **W**  | X            | C            | V            | B            | N            | **,**  | **;**  | **:**  | **=**  |
| 3  | Italiano                   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 7  | Português (Portugal)      | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 33 | Português (Brazil ABNT2)  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **;**  |
| 32 | Português (Brazil ABNT)   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **;**  |
| 8  | Português (Brazilian Pro) | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 9  | Norwegian                  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 11 | Dansk (Danish)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 12 | Swedish                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 24 | Finnish                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 14 | Deutsch (QWERTZ)           | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 15 | Swiss Deutsch (QWERTZ)     | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 25 | Swiss Français (QWERTZ)   | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 19 | Japanese (日本語)          | **つ** | **さ** | **そ** | **ひ** | **こ** | **み** | **も** | ,            | .            | /            |
| 18 | Chinese (中文)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 34 | Croatian                   | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 21 | Estonian                   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 10 | Icelandic                  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **Þ** |
| 36 | Türkçe F                 | **J**  | **Ö** | **V**  | **C**  | **Ç** | **Z**  | **S**  | **B**  | .            | **,**  |
| 26 | Türkçe Q                 | Z            | X            | C            | V            | B            | N            | M            | **Ö** | **Ç** | **.**  |
| 37 | Hebrew                     | **ז** | **ס** | **ב** | **ה** | **נ** | **מ** | **צ** | **ת** | **ץ** | /            |
| 16 | Dvorak                     | **;**  | **Q**  | **J**  | **K**  | **X**  | **B**  | M            | **W**  | **V**  | **Z**  |
| 27 | Colemak                    | Z            | X            | C            | V            | B            | **K**  | M            | ,            | .            | /            |

### A.4 How many positions differ from US

Counts are over the 30 positions in tables A.1 to A.3.

| #  | Layout                     | Positions that differ | Which                                                                                                                                                                                                   |
| -- | -------------------------- | --------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1  | United States Standard     | 0                     | none                                                                                                                                                                                                    |
| 31 | British (PC)               | 0                     | none                                                                                                                                                                                                    |
| 13 | British                    | 0                     | none                                                                                                                                                                                                    |
| 5  | Canadian (English)         | 0                     | none                                                                                                                                                                                                    |
| 4  | Canadienne (Français)     | 1                     | /→É                                                                                                                                                                                                   |
| 23 | Español (America Latina)  | 2                     | ;→Ñ, /→Ç                                                                                                                                                                                            |
| 17 | Español (ISO)             | 2                     | ;→Ñ, /→-                                                                                                                                                                                             |
| 6  | Français (AZERTY)         | 9                     | Q→A, W→Z, A→Q, ;→M, Z→W, M→,, ,→;, .→:, /→=                                                                                                                                                    |
| 3  | Italiano                   | 2                     | ;→Ò, /→-                                                                                                                                                                                             |
| 7  | Português (Portugal)      | 2                     | ;→Ç, /→-                                                                                                                                                                                             |
| 33 | Português (Brazil ABNT2)  | 2                     | ;→Ç, /→;                                                                                                                                                                                             |
| 32 | Português (Brazil ABNT)   | 2                     | ;→Ç, /→;                                                                                                                                                                                             |
| 8  | Português (Brazilian Pro) | 0                     | none                                                                                                                                                                                                    |
| 9  | Norwegian                  | 2                     | ;→Ø, /→-                                                                                                                                                                                             |
| 11 | Dansk (Danish)             | 2                     | ;→Æ, /→-                                                                                                                                                                                             |
| 12 | Swedish                    | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 24 | Finnish                    | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 14 | Deutsch (QWERTZ)           | 4                     | Y→Z, ;→Ö, Z→Y, /→-                                                                                                                                                                                 |
| 15 | Swiss Deutsch (QWERTZ)     | 4                     | Y→Z, ;→Ö, Z→Y, /→-                                                                                                                                                                                 |
| 25 | Swiss Français (QWERTZ)   | 4                     | Y→Z, ;→É, Z→Y, /→-                                                                                                                                                                                 |
| 19 | Japanese (日本語)          | 26                    | Q→た, W→て, E→い, R→す, T→か, Y→ん, U→な, I→に, O→ら, P→せ, A→ち, S→と, D→し, F→は, G→き, H→く, J→ま, K→の, L→り, Z→つ, X→さ, C→そ, V→ひ, B→こ, N→み, M→も                    |
| 18 | Chinese (中文)             | 0                     | none                                                                                                                                                                                                    |
| 34 | Croatian                   | 4                     | Y→Z, ;→Č, Z→Y, /→-                                                                                                                                                                                 |
| 21 | Estonian                   | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 10 | Icelandic                  | 2                     | ;→Æ, /→Þ                                                                                                                                                                                            |
| 36 | Türkçe F                 | 27                    | Q→F, W→G, E→Ğ, R→ı, T→O, Y→D, U→R, I→N, O→H, A→U, S→i, D→E, F→A, G→Ü, H→T, J→K, K→M, ;→Y, Z→J, X→Ö, C→V, V→C, B→Ç, N→Z, M→S, ,→B, /→,                                   |
| 26 | Türkçe Q                 | 5                     | I→ı, ;→Ş, ,→Ö, .→Ç, /→.                                                                                                                                                                        |
| 37 | Hebrew                     | 29                    | Q→/, W→', E→ק, R→ר, T→א, Y→ט, U→ו, I→ן, O→ם, P→פ, A→ש, S→ד, D→ג, F→כ, G→ע, H→י, J→ח, K→ל, L→ך, ;→ף, Z→ז, X→ס, C→ב, V→ה, B→נ, N→מ, M→צ, ,→ת, .→ץ |
| 16 | Dvorak                     | 28                    | Q→', W→,, E→., R→P, T→Y, Y→F, U→G, I→C, O→R, P→L, S→O, D→E, F→U, G→I, H→D, J→H, K→T, L→N, ;→S, Z→;, X→Q, C→J, V→K, B→X, N→B, ,→W, .→V, /→Z                                  |
| 27 | Colemak                    | 17                    | E→F, R→P, T→G, Y→J, U→L, I→U, O→Y, P→;, S→R, D→S, F→T, G→D, J→N, K→E, L→I, ;→O, N→K                                                                                                    |

### A.5 Raw keyboard text per layout

Each block is the page text in DOM order: number row, top row, home row, bottom row, bottom bar. Two-label keys list the shifted label first. Pairing of accent keys is my reading. Check the raw text if a pairing matters to you.

#### 1. United States Standard (dropdown value 1)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 31. British (PC) (dropdown value 31)

- First J prompt: Use your right index finger to: (first pass)

```
Number: | \ ! 1 " 2 £ 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] ~ #
Home:   A S D F G H J K L : ; @ '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 13. British (dropdown value 13)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 £ 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 5. Canadian (English) (dropdown value 5)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 4. Canadienne (Français) (dropdown value 4)

- First J prompt: Use your right index finger to: (first pass)

```
Number: Ù ! 1 @ 2 # 3 $ 4 % 5 ? 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ¨ ^ Ç À
Home:   A S D F G H J K L : ; È
Bottom: Z X C V B N M ' , " . É
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 23. Español (America Latina) (dropdown value 23)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ¡ 1 ! 2 # 3 $ 4 % 5 / 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P º ´ ¨ ` " '
Home:   A S D F G H J K L Ñ : ;
Bottom: Z X C V B N M ¿ , ? . Ç
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 17. Español (ISO) (dropdown value 17)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 · 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ¿ ¡
Top:    Q W E R T Y U I O P ^ ` * + Ç
Home:   A S D F G H J K L Ñ ¨ ´
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 6. Français (AZERTY) (dropdown value 6)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < 1 & 2 É 3 " 4 ' 5 ( 6 § 7 È 8 ! 9 Ç 0 À ° ) _ -
Top:    A Z E R T Y U I O P ¨ ^ * $ £ `
Home:   Q S D F G H J K L M % Ù
Bottom: W X C V B N ? , . ; / : + =
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 3. Italiano (dropdown value 3)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 £ 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ^ Ì
Top:    Q W E R T Y U I O P É È * + ù
Home:   A S D F G H J K L Ç Ò ° À § Ù
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 7. Português (Portugal) (dropdown value 7)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' * +
Top:    Q W E R T Y U I O P ª º ` ´ | \
Home:   A S D F G H J K L Ç ^ ~
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 33. Português (Brazil ABNT2) (dropdown value 33)

- First J prompt: Use your right index finger to: (first pass)

```
Number: " ' ! 1 @ 2 # 3 $ 4 % 5 ¨ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ` ´ { [
Home:   A S D F G H J K L Ç ˆ } ]
Bottom: Z X C V B N M < , > . : ; ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 32. Português (Brazil ABNT) (dropdown value 32)

- First J prompt: Use your right index finger to: (first pass)

```
Number: " ' ! 1 @ 2 # 3 $ 4 % 5 ¨ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ` ´ { [ } ]
Home:   A S D F G H J K L Ç ˆ ~
Bottom: Z X C V B N M < , > . : ;
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 8. Português (Brazilian Pro) (dropdown value 8)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 9. Norwegian (dropdown value 9)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ø Æ
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 11. Dansk (Danish) (dropdown value 11)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y U I O P Å ˆ ¨ * '
Home:   A S D F G H J K L Æ Ø
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 12. Swedish (dropdown value 12)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 24. Finnish (dropdown value 24)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 14. Deutsch (QWERTZ) (dropdown value 14)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 § 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? SS ` ´
Top:    Q W E R T Z U I O P Ü * + ' #
Home:   A S D F G H J K L Ö Ä
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 15. Swiss Deutsch (QWERTZ) (dropdown value 15)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < + 1 " 2 * 3 Ç 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ` ^
Top:    Q W E R T Z U I O P È Ü ! ¨ £ $
Home:   A S D F G H J K L É Ö À Ä
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 25. Swiss Français (QWERTZ) (dropdown value 25)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 ' 2 ^ 3 + 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ` ^
Top:    Q W E R T Z U I O P Ü È ! ¨ £ $
Home:   A S D F G H J K L É Ä À
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 19. Japanese (日本語) (dropdown value 19)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    た Q て W い E す R か T ん Y な U に I ら O せ P { [ } ] | \
Home:   ち A と S し D は F き G く H ま J の K り L : ; " '
Bottom: つ Z さ X そ C ひ V こ B み N も M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 18. Chinese (中文) (dropdown value 18)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ · ! 1 @ 2 # 3 ¥ 4 % 5 …… 6 & 7 * 8 ) 9 ( 0 _ - + =
Top:    Q W E R T Y U I O P 「 【 」 】 | 、
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M 《 , 》 . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 34. Croatian (dropdown value 34)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the bottom row of the page text.

```
Number: ¨ ¸ ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' * +
Top:    Q W E R T Z U I O P Š Đ
Home:   A S D F G H J K L Č Ć Ž
Bottom: > < Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl cmd alt alt gr cmd ctrl
```

#### 21. Estonian (dropdown value 21)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + – '
Top:    Q W E R T Y U I O P Ü Õ * '
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 10. Icelandic (dropdown value 10)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 Ö _ -
Top:    Q W E R T Y U I O P Ð ? ' * +
Home:   A S D F G H J K L Æ ´
Bottom: Z X C V B N M ; , : . Þ
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 36. Türkçe F (dropdown value 36)

- First J prompt: Move your left pinkie down to: (first pass)
- A `W` key sits at the far left of the bottom row, where the ISO key would be.

```
Number: ± § ! 1 * 2 " 3 ' 4 ( 5 / 6 ) 7 - 8 % 9 : 0 X Q
Top:    F G Ğ I O D R N H P $ ; < >
Home:   U I E A Ü T K M L Y Ş + =
Bottom: W J Ö V C Ç Z S B ? . - ,
Bar:    ⇧ shift control option command command option control
```

#### 26. Türkçe Q (dropdown value 26)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the bottom row of the page text.

```
Number: É " ! 1 ' 2 ^ 3 + 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? * _ -
Top:    Q W E R T Y U I I O P Ğ Ü
Home:   A S D F G H J K L Ş İ I ; ,
Bottom: > < Z X C V B N M Ö Ç : .
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 37. Hebrew (dropdown value 37)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    / Q ' W ק E ר R א T ט Y ו U ן I ם O פ P ] [ [ ] \ \
Home:   ש A ד S ג D כ F ע G י H ח J ל K ך L ף ; , '
Bottom: ז Z ס X ב C ה V נ B מ N צ M ת , ץ . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 16. Dvorak (dropdown value 16)

- First J prompt: Move your left middle finger down to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 { [ } ]
Top:    " ' < , > . P Y F G C R L ? / + = | \
Home:   A O E U I D H T N S _ -
Bottom: : ; Q J K X B M W V Z
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 27. Colemak (dropdown value 27)

- First J prompt: Move your right index finger up to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W F P G J L U Y : ; { [ } ] | \
Home:   A R S T D H N E I O " '
Bottom: Z X C V B K M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

Sources:

- [Change Your Keyboard Settings (Student)](https://support.typing.com/en/articles/9048065)
- [How to Set/Change the Class Keyboard Layout (Teacher)](https://support.typing.com/en/articles/9051649)
- [Typing.com blog on Dvorak](https://www.typing.com/blog/dvorak-keyboard/)
- [Keyboarding Curriculum, Typing.c](https://www.typing.com/en-gb/curriculum/keyboarding)
- 

# Typing.com keyboard layouts and what changes in the lessons

Site facts checked live on 12 December 2026 in a logged-out Chrome session, on Learn the Keys 1, chapter 1 ("J, F, and Space"). I read all 30 layouts twice: once in a first pass, and again in a second live pass that re-read every layout and matched the first. Sections 8 to 16 are the lesson-change plan, worked out by logic from those facts plus standard layout knowledge. **Appendix A has the full key map of every layout**, and the same data is in `Keyboard Layouts Data.json`.

## How to read this document

Every claim carries one of these tags where it matters:

- **[V] Verified**: I saw it on the live site.
- **[S] Standard layout**: it comes from how the layout is normally built, not from the Typing.com page. Not seen on screen.
- **[I] Inferred**: worked out from verified facts plus the US lesson text.

Key grids were read from the page text, which lists keys in DOM order. Letter rows are reliable. Punctuation positions are less certain, so check any layout visually before relying on them.

## 0. The home-row rule: what holds and what does not

Your rule: every keyboard is typed with the same home row, so apply that. Here is how far it goes.

**It holds for fingers and positions, on all 30 layouts [S].**

- The home keys are always the physical keys at A S D F (left hand) and J K L ; (right hand). Fingers rest on them the same way on every layout.
- Every other key is reached by the same finger from the same home key: R is left index up from F, comma is right middle down from K, and so on. Only the glyph printed on the key changes.
- ISO keyboards (most non-US layouts) add an extra key left of Z and an extra key at the end of the home row. Fingers do not change. The left pinky covers the first extra key and the right pinky covers the second.

**It does not hold for the letters sitting on the home row.**

- US, British, Canadian and most others: home row is A S D F / J K L ;
- AZERTY: Q S D F / J K L M
- Dvorak: A O E U / H T N S
- Colemak: A R S T / N E I O
- Türkçe F: U İ E A / K M L Y
- Hebrew: ש ד ג כ / ח ל ך ף
- Spanish, Italian, Nordic, German and others: the right-pinky `;` key carries a letter (Ñ, Ò, Ø, Æ, Ö, Ç, Č, É and so on).

So "J, F, and Space" is the home row only on QWERTY-letter layouts, AZERTY and QWERTZ. On Dvorak the J glyph is on a bottom-row key [V]. That is what the site teaches today, and it is a bad fit for your rule.

**My direct opinion:** teach by position and print the glyph. Do not teach by glyph and recompute the finger. Section 8 explains why.

## 1. Summary of what the site does

1. Typing.com offers **30 keyboard layouts** in one dropdown [V]. This matches the support article.
2. The lessons are written around **Latin letter names**: "Type the J key", "T, S, and L Keys". The site's own blog says it teaches QWERTY because it is the most common. Picking another layout re-labels and re-positions the on-screen keyboard but keeps the same letter sequence [V].
3. When you change layout, the site regenerates the keyboard graphic, the highlighted key, the hands overlay and the finger sentence on key-prompt screens [V].
4. The site does not rewrite fixed text. Verified: the chapter 6 coach screen still gives US-layout advice under Dvorak [V].
5. The direction phrase is not reliably recomputed. Verified: "up and to the right one key" for the T key appears under both US and Dvorak. In Dvorak, T is a home-row key (right middle), so the phrase is wrong there [V, with the Dvorak position from S].

## 2. Where the layout is set

| Place                | Path                                                                                                | Notes                                                                                                                                                                                |
| -------------------- | --------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Inside any lesson    | The "Keyboard Settings" gear link at the top right of the on-screen keyboard                        | Dialog: Show Keyboard, Show Hands, Right Hand Only, Left Hand Only, Animated Hands, Live Speed & Accuracy, Keyboard Letter Case (Uppercase or Lowercase), Keyboard Layout, Save [V]. |
| Logged-in account    | Your name, then Account Settings, then Language & Keyboard, then Keyboard Layout                    | From the support article. Not tested, since I was logged out.                                                                                                                        |
| Teacher, whole class | Classes, then Advanced Options, then Keyboard Settings, then Keyboard Layout, then Save All Changes | From the support article. Per-student layouts need PLUS.                                                                                                                             |

- The support article says the site layout must match the computer's own keyboard setting.
- A teacher can lock these settings, so some options may be greyed out for a student.
- As a guest, the layout I saved stayed in place when I opened another lesson in the same browser [V].

**"Need help deciding?"** opens "Select Your Keyboard Language" with 14 choices: English, French, Spanish, Icelandic, Chinese, Italian, Danish, Japanese, German, Norwegian, Estonian, Portuguese, Finnish, Swedish [V].

- I opened only the English path. It shows "Identify Your Keyboard": "Which of the following key placements most closely represents your keyboard layout?". It compares the right-hand key cluster (`[ ] \`, `'`, `enter`, `/`, `shift`) for US Standard, British (PC), British and Canadian (English).
- Croatian, Turkish, Hebrew, Dvorak and Colemak are not in the 14 languages.
- The other 13 language paths were not opened.

## 3. The 30 layouts

Layouts are listed in dropdown order. "QWERTY letters" means Q W E R T Y U I O P / A S D F G H J K L / Z X C V B N M. The last column is the first prompt of chapter 1 for the J key, captured for every layout [V].

| #  | Dropdown label             | Value | Letters                                                                         | What else differs from US on the drawn keyboard                                                                                                                                                                                   | J prompt                                        |
| -- | -------------------------- | ----- | ------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| 1  | United States Standard     | 1     | QWERTY letters                                                                  | Baseline                                                                                                                                                                                                                          | Use your right index finger to:                 |
| 2  | British (PC)               | 31    | QWERTY letters                                                                  | Top-left key is \| and \. Shift+2 is ", shift+3 is £. The `'` key also carries @. An extra ~ and # key at the end of the home row.                                                                                             | right index                                     |
| 3  | British                    | 13    | QWERTY letters                                                                  | Same as the US grid except £ replaces # on the 3 key.                                                                                                                                                                            | right index                                     |
| 4  | Canadian (English)         | 5     | QWERTY letters                                                                  | Identical to the US grid as drawn.                                                                                                                                                                                                | right index                                     |
| 5  | Canadienne (Français)     | 4     | QWERTY letters                                                                  | Top-left key shows Ù. ? sits on 6. After P: a ¨ and ^ key, then Ç and À. È at the end of the home row. The bottom-right keys carry ' , " . and É. No { [ } ] \| keys appear.                                                | right index                                     |
| 6  | Español (America Latina)  | 23    | QWERTY letters                                                                  | Extra < > key. Ñ ¿ ¡ º Ç and the accent keys ´ ¨ ` appear. AltGr ("gr") appears in the space row.                                                                                                                          | right index                                     |
| 7  | Español (ISO)             | 17    | QWERTY letters                                                                  | Extra < > key. Ñ Ç ¿ ¡ · and ^ ` ¨ ´ appear. Shift+, is ; and shift+. is :. AltGr.                                                                                                                                         | right index                                     |
| 8  | Français (AZERTY)         | 6     | **A Z E R T Y U I O P / Q S D F G H J K L M / W X C V B N**               | Digits need Shift (symbols on the base row, with ! on the 8 key). É È Ç À Ù § £ appear. Comma, semicolon and colon are on the bottom row. Extra < >. AltGr.                                                                | right index                                     |
| 9  | Italiano                   | 3     | QWERTY letters                                                                  | Extra < >. Ì É È Ç Ò À Ù appear. Shift+, is ;. AltGr.                                                                                                                                                                      | right index                                     |
| 10 | Português (Portugal)      | 7     | QWERTY letters                                                                  | Extra < >. Ç ª º and the accent keys ~ ^ ` ´ appear. AltGr.                                                                                                                                                                   | right index                                     |
| 11 | Português (Brazil ABNT2)  | 33    | QWERTY letters                                                                  | Ç and accent keys. A bottom-right "? /" key is present. AltGr.                                                                                                                                                                   | right index                                     |
| 12 | Português (Brazil ABNT)   | 32    | QWERTY letters                                                                  | Like ABNT2 without the bottom-right "? /" key. AltGr.                                                                                                                                                                             | right index                                     |
| 13 | Português (Brazilian Pro) | 8     | QWERTY letters                                                                  | Identical to the US grid as drawn, plus an AltGr key in the space row.                                                                                                                                                            | right index                                     |
| 14 | Norwegian                  | 9     | QWERTY letters                                                                  | Å Ø Æ. Extra < > (drawn top-left). The U key carries a second label Ü (see section 7). AltGr.                                                                                                                                 | right index                                     |
| 15 | Dansk (Danish)             | 11    | QWERTY letters                                                                  | Å Æ Ø. € on 4. Extra < >. AltGr.                                                                                                                                                                                              | right index                                     |
| 16 | Swedish                    | 12    | QWERTY letters                                                                  | Å Ö Ä. € on 4. Extra < >. The page text also lists an Ü. AltGr.                                                                                                                                                              | right index                                     |
| 17 | Finnish                    | 24    | QWERTY letters                                                                  | Identical to Swedish as listed.                                                                                                                                                                                                   | right index                                     |
| 18 | Deutsch (QWERTZ)           | 14    | **Q-row has Z, Z-row has Y**                                              | Ü Ö Ä and ß, which shows as "SS" in Uppercase mode. Extra < >. AltGr.                                                                                                                                                         | right index                                     |
| 19 | Swiss Deutsch (QWERTZ)     | 15    | **Z and Y swapped**                                                       | Ç on 4, È Ü É Ö À Ä, £ and $. Extra < >. AltGr.                                                                                                                                                                           | right index                                     |
| 20 | Swiss Français (QWERTZ)   | 25    | **Z and Y swapped**                                                       | Accent keys are listed in a different order from Swiss Deutsch (Ü È after P; É Ä À on the home row, no Ö), and the number-row symbols differ (see section 7). Extra < >. AltGr.                                             | right index                                     |
| 21 | Japanese (日本語)          | 19    | QWERTY letters                                                                  | A hiragana character is printed next to each letter key (list below). Punctuation as US.                                                                                                                                          | right index                                     |
| 22 | Chinese (中文)             | 18    | QWERTY letters                                                                  | Chinese punctuation: · on the backtick key, ¥ on 4, …… on 6, 「【 and 」】 on the bracket keys, 、 on backslash, 《 》 on < >.                                                                                                | right index                                     |
| 23 | Croatian                   | 34    | **Z and Y swapped**                                                       | Š Đ Č Ć Ž. Extra < >. AltGr. Modifier keys appear in a different order.                                                                                                                                                      | right index                                     |
| 24 | Estonian                   | 21    | QWERTY letters                                                                  | Ü Õ Ö Ä. € on 4. An en-dash key. Extra < >. AltGr.                                                                                                                                                                           | right index                                     |
| 25 | Icelandic                  | 10    | QWERTY letters                                                                  | Ö Ð Æ Þ and ´. Extra < >. AltGr.                                                                                                                                                                                             | right index                                     |
| 26 | Türkçe F                 | 36    | **F G Ğ ı O D R N H P / U i E A Ü T K M L Y Ş / W J Ö V C Ç Z S B** | Q and X sit at the end of the number row. `W` sits at the far left of the bottom row. In Uppercase mode the page prints both ı and i as `I`; Lowercase mode shows them apart. Modifier keys read "control, option, command". | **Move your left pinkie down to:**        |
| 27 | Türkçe Q                 | 26    | QWERTY letters plus Ğ Ü Ş İ I Ö Ç                                         | Dotted and dotless I keys. Extra < >.                                                                                                                                                                                             | right index                                     |
| 28 | Hebrew                     | 37    | QWERTY positions, Hebrew letters printed on each key (list below)               | The Latin letter is kept next to the Hebrew letter.                                                                                                                                                                               | right index                                     |
| 29 | Dvorak                     | 16    | **' , . P Y F G C R L / A O E U I D H T N S / ; Q J K X B M W V Z**       | [ ] move to the number row. / = move to the top row.                                                                                                                                                                              | **Move your left middle finger down to:** |
| 30 | Colemak                    | 27    | **Q W F P G J L U Y ; / A R S T D H N E I O / Z X C V B K M**             | Semicolon sits where P is on QWERTY.                                                                                                                                                                                              | **Move your right index finger up to:**   |

**Japanese key labels, in letter-key order:**

- Top row: Q た, W て, E い, R す, T か, Y ん, U な, I に, O ら, P せ
- Home row: A ち, S と, D し, F は, G き, H く, J ま, K の, L り
- Bottom row: Z つ, X さ, C そ, V ひ, B こ, N み, M も

**Hebrew key labels, in letter-key order:**

- Top row: Q /, W ', E ק, R ר, T א, Y ט, U ו, I ן, O ם, P פ
- Home row: A ש, S ד, D ג, F כ, G ע, H י, J ח, K ל, L ך, ; ף
- Bottom row: Z ז, X ס, C ב, V ה, B נ, N מ, M צ, comma ת, period ץ

## 4. Screen formats in a lesson

Chapter 1 ("J, F, and Space") has **11 screens**. I walked the first three. The other formats below were seen in other places and are marked.

| Format          | What it looks like                                                                                                                                                                                                                                                    | Depends on the layout?                                             |
| --------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| Intro video     | A 0:44 video with a "Skip Video" button that is greyed out for the first few seconds. It showed on my first load. On my later visit it went straight to the first key prompt.                                                                                         | No. It is a fixed recording. I did not play it.                    |
| Key prompt      | "Howdy! [finger sentence]" above "Type the [X] key". Pressing the key turns the box green.                                                                                                                                                                            | **Yes.** The finger sentence and the highlighted key change. |
| "You Found It!" | "Remember where that [X] key is, because we're going to practice it now! Press ENTER to continue."                                                                                                                                                                    | Only the letter name.                                              |
| Drill strip     | A row of 8 boxes. The current box is blue and a "Start Typing!" tooltip sits on the first one. A wrong key does not advance and lowers accuracy. A toast reads "The timer has been paused. Resume typing to continue." Live WPM and accuracy show above the keyboard. | Not verified under other layouts.                                  |
| Results card    | "You're doing great!" or "Sweet! Keep it up!". It shows speed in WPM, accuracy, and stars out of 3. Redo and Continue buttons, "Back to Lessons", and a "Lesson Progress" strip ("2/11 Screens Completed").                                                           | No.                                                                |
| Coach screen    | A laptop mascot with a speech bubble and a Continue button.                                                                                                                                                                                                           | **Text is fixed**, so it can be wrong for a layout.          |
| Falling letters | Letters drop down lanes. The coach screen says they are "aligned with their location on the keyboard".                                                                                                                                                                | **Yes, by its own description.** Verified in US only.        |
| Extras          | Ad rail with Report An Ad and Remove Ads. A banner reading "Don't lose your progress! Create a free account…". A Caps Lock warning. Read Aloud, Sounds and Redo in the top bar.                                                                                      | No.                                                                |

### What each walked screen asked for (US layout) [V]

| Screen | Content                                                                                                                                                                         |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1      | Key prompt for **J** (right index finger), then "You Found It!", then a drill of 8 `j` characters. Result: 96 WPM, 100% accuracy, 3/3 stars, +1,000 XP.                 |
| 2      | Key prompt for **F** (left index finger), then "You Found It!", then a 16-character drill: `f f f j` repeated four times. Result with 94% accuracy: 2/3 stars, +700 XP. |
| 3      | Coach screen: "On this screen, type the letters as they fall." Then falling `f` and `j` letters in lanes above their own keys. I did not play it through.                   |

Screens 4 to 11 of this chapter were not walked, so I cannot say whether Space gets its own prompt or what the later drills contain.

## 5. What the site changes for you when you switch layout [V]

| What               | US Standard                                                   | After switching                                                                                                                                                              |
| ------------------ | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| J key prompt       | "Use your right index finger to:"                             | Dvorak: "Move your left middle finger down to:". Colemak: "Move your right index finger up to:". Türkçe F: "Move your left pinkie down to:". All other layouts: unchanged. |
| T key prompt       | "Move your left index finger up and to the right one key to:" | Dvorak: "Move your right middle finger up and to the right one key to:"                                                                                                      |
| On-screen keyboard | QWERTY                                                        | Redrawn for the chosen layout.                                                                                                                                               |
| Highlighted key    | The J key                                                     | The key that produces J on that layout.                                                                                                                                      |
| Hands overlay      | Home position                                                 | Redrawn.                                                                                                                                                                     |

Note on the Colemak prompt [I]: the Colemak J glyph sits on the QWERTY Y position, which is up and one column left of the right index home key. The site says only "up". The phrase drops the "left".

## 6. What does not change, and where that breaks

### 6a. Fixed text, verified wrong under Dvorak [V]

Chapter 6 ("T, S, and L Keys"), screen 1 coach bubble, seen under Dvorak: "Type the T key by reaching your index finger up from the F key." The next screen names the right middle finger, which is correct for Dvorak, but its direction phrase is not. In Dvorak, T is on the home row and F is on the top row.

### 6b. Probably wrong elsewhere [I]

These texts come from US-layout search snippets, not seen under other layouts.

| Chapter             | US text                                                                                      | Why it breaks                                                                                                                                                                                 |
| ------------------- | -------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 4, C G N            | "move your middle finger down from the D key, which it rests on when not typing"             | In Dvorak and Colemak, D is not the left middle finger's home key.                                                                                                                            |
| 9, Period and Comma | "Type the , (comma) key with your right middle finger… bring your finger back to the K key" | Dvorak: comma is on the top row, left side. AZERTY: comma sits where M is on QWERTY, so right index finger, and the period needs Shift. Colemak: K is no longer the home key for that finger. |

### 6c. Direction phrase (verified, cause unknown) [V]

For the T key, the phrase "up and to the right one key" was identical under US and Dvorak. For J, the direction did change ("down" under Dvorak, none under US). I could not tell how the phrase is built. Treat it as unreliable when you rebuild.

### 6d. Chapter structure assumes QWERTY

Chapter titles name keys by Latin letter: "J, F, and Space", "W, X, and ; Keys", "Period and Comma". On Dvorak and Colemak those groups are no longer the home row, the top row and the bottom row.

## 7. Things on the site that look odd

- **Norwegian, Swedish and Finnish** list an Ü between Y and U in the page text. I checked Finnish by screenshot: it is not a new key. The U key carries a second label, Ü, above the U. Treat the Ü as a label on the U key. I checked only Finnish by eye; Norwegian and Swedish show the same text, so I expect the same.
- **Where the ISO `< >` key is drawn.** For most ISO layouts the page text lists the `> <` key first, in the number row. On the layouts I zoomed (German, both Swiss, Finnish, Estonian, Icelandic) it is drawn at the top-left, where the backtick key would be, and there is no key left of Z. Croatian and Türkçe Q draw it left of Y or Z instead, with a normal first key. Türkçe F has a `W` key at the far left of the bottom row instead, and puts `< >` at the end of the top row. I did not zoom the others, so the placement there is the page-text order only.
- **Uppercase mode hides some letters.** In the default Uppercase setting the site prints `i` and `ı` both as `I`, and `ß` as `SS`. In Lowercase mode I read Türkçe F, Türkçe Q and Deutsch and the real glyphs show: ı, i, İ and ß.
- **Swiss Français** shows number-row symbols (! on 1, ' on 2, ^ on 3, + on 4) that differ from Swiss Deutsch. My understanding is that Swiss German and Swiss French keyboards share the same number row. Check this one by eye before copying it.
- **Chinese**: the parentheses on 9 and 0 look reversed in the page text.
- **ß** displays as "SS" while the keyboard is in Uppercase mode. This is the Uppercase setting being applied to the label.
- **Brazilian Pro** draws a plain US-style grid with an AltGr key, with no Ç.
- Older Typing.com pages found in search had a separate "Dvorak (Part 2)" lesson that tells students to set Dvorak in Account Settings. I did not confirm whether it still exists.

---

# Lesson-change plan (sections 8 to 15)

## 8. The method: define lessons by key position

### 8.1 The position and finger map

This is the same for every layout [S]. "Move" is measured from the finger's home key. It is the rule behind every finger sentence and direction phrase.

| Finger       | Home key (position) | Other positions it reaches           | Move from home                                          |
| ------------ | ------------------- | ------------------------------------ | ------------------------------------------------------- |
| Left pinky   | A                   | Q, Z, extra ISO key left of Z        | Q up; Z down                                            |
| Left ring    | S                   | W, X                                 | W up; X down                                            |
| Left middle  | D                   | E, C                                 | E up; C down                                            |
| Left index   | F                   | R, V, T, G, B                        | R up; V down; T up and right; G right; B down and right |
| Right index  | J                   | U, M, Y, H, N                        | U up; M down; Y up and left; H left; N down and left    |
| Right middle | K                   | I, comma position                    | I up; comma position down                               |
| Right ring   | L                   | O, period position                   | O up; period position down                              |
| Right pinky  | ;                   | P, slash position, ' position, Enter | P up; slash position down; ' position right             |
| Thumbs       | Space               | none                                 | none                                                    |

Position names here are always the **US QWERTY names**, because that is how the existing lesson plan is written. "Position T" means the physical key where US has T, whatever it prints.

### 8.2 Two ways to sequence the lessons

|                                | **Model G: by glyph** (what the site does now)                                  | **Model P: by position** (recommended)                                                        |
| ------------------------------ | ------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| Rule                           | Teach the letters J F, then U R K, and so on in the same letter order on every layout | Teach the same physical keys in the same order on every layout, and print whatever glyph sits there |
| Dvorak chapter 1               | Types J (bottom row, left middle) and F (top row)                                     | Types H and U, which are the home keys under the index fingers                                      |
| Finger and direction text      | Must be recomputed for every layout. The site gets it wrong for T under Dvorak [V].   | Identical on every layout. No per-layout wording.                                                   |
| Coach text with neighbour keys | Breaks (verified, 6a)                                                                 | Correct after swapping the glyph names in                                                           |
| Honours your home-row rule     | No, for Dvorak, Colemak, Türkçe F                                                   | Yes, for all 30                                                                                     |
| Cost                           | Hand-fix of text per layout                                                           | Needs glyph data per layout plus regenerated word drills                                            |
| Weak spot                      | Home row not taught first                                                             | Dvorak and AZERTY chapters can contain punctuation or odd letter sets (section 11)                  |

**Recommendation: Model P.** It is the only model where the lesson text you already have stays correct on every layout. Only the glyph names change. For 24 of the 30 layouts (groups A to C in section 10) it is also nearly a no-op, because their letter positions equal QWERTY apart from the right-pinky slot and the Y/Z swap.

### 8.3 Instruction and direction templates (Model P)

Write each instruction once with placeholders. Here `{g(P)}` means the glyph at position P on the chosen layout, and `{finger(P)}` and `{move(P)}` come from the table in 8.1.

| Where                 | US text today                                                              | Template                                                                                 |
| --------------------- | -------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| Key prompt, home key  | "Use your right index finger to:"                                          | "Use your {finger(P)} finger to:"                                                        |
| Key prompt, reach key | "Move your left index finger up and to the right one key to:"              | "Move your {finger(P)} finger {move(P)} to:"                                             |
| Key to type           | "Type the J key"                                                           | "Type the {name(g(P))} key"                                                              |
| Confirmation          | "Remember where that J key is…"                                           | "Remember where that {name(g(P))} key is…"                                              |
| Ch. 4 coach           | "move your middle finger down from the D key"                              | "…down from the {name(g(D))} key"                                                       |
| Ch. 6 coach           | "Type the T key by reaching your index finger up from the F key."          | "Type the {name(g(T))} key by reaching your index finger up from the {name(g(F))} key."  |
| Ch. 9 coach           | "Type the , (comma) key with your right middle finger… back to the K key" | "Type the {name(g(,))} key with your right middle finger… back to the {name(g(K))} key" |
| Chapter title         | "J, F, and Space"                                                          | "{g(F)}, {g(J)}, and Space" (generated)                                                  |
| Falling-letter lanes  | lanes above the key                                                        | lane above position P                                                                    |

Worked example, **Dvorak**, chapter 1: "Use your right index finger to: Type the H key", then "Use your left index finger to: Type the U key", under the title "U, H, and Space".

Worked example, **Dvorak**, chapter 6: "Type the Y key by reaching your index finger up from the U key." This is correct. The site's current text is not (6a).

`name()` needs a table, since punctuation glyphs need words: `.` period, `,` comma, `;` semicolon, `'` apostrophe, `-` hyphen, `/` slash, `İ` capital dotted I, and so on.

### 8.4 Where Model P cannot be a pure substitution

Four exceptions need hand-written overrides. They are listed in section 11, and the main ones are:

1. **AZERTY chapters 8 and 9**: M and comma trade places and the period needs Shift.
2. **Türkçe Q chapter 3**: the dotted i is not on the I position.
3. **Dvorak chapters 3, 9 and 11**: punctuation lands in "letter" chapters.
4. **Hebrew, Japanese kana**: glyph names are not Latin, and Hebrew runs right to left.

## 9. Position-to-glyph tables

### 9.1 Home row by layout (the eight home keys)

Order: A S D F / J K L ;. The lesson uses positions F and J first.

| Layout                                                                  | Home row                         | Chapter 1 glyphs (F pos, J pos) |
| ----------------------------------------------------------------------- | -------------------------------- | ------------------------------- |
| US, British, Canadian, Brazilian Pro, Japanese (Latin), Chinese (Latin) | A S D F / J K L ;                | F, J                            |
| Layouts with a letter on the ; position (see 9.3)                       | A S D F / J K L then that letter | F, J                            |
| AZERTY                                                                  | Q S D F / J K L M                | F, J                            |
| QWERTZ (German, Swiss, Croatian)                                        | A S D F / J K L then a letter    | F, J                            |
| Türkçe Q                                                              | A S D F / J K L Ş               | F, J                            |
| Dvorak                                                                  | A O E U / H T N S                | U, H                            |
| Colemak                                                                 | A R S T / N E I O                | T, N                            |
| Türkçe F                                                              | U İ E A / K M L Y               | A, K                            |
| Hebrew                                                                  | ש ד ג כ / ח ל ך ף        | כ, ח                          |
| Japanese (kana typing)                                                  | ち と し は / ま の り, then ;   | は, ま                          |

Sources: Dvorak, Colemak, AZERTY, Türkçe F, Hebrew and Japanese letter rows come from the site's own page text [V]. Türkçe F: the site's J prompt is "Move your left pinkie down to:", which puts J at the Z position and confirms the position map [V].

### 9.2 Chapter key sets, layout by layout

This lists the glyph that sits at each chapter position. Positions are in the order of the US chapter title. Layouts not listed here (the "same as US" groups in section 10) use the US letters in every row below.

| Ch | Positions             | Dvorak [S]   | Colemak [S]  | Türkçe F [S] | AZERTY [S]                        | Hebrew [V] |
| -- | --------------------- | ------------ | ------------ | -------------- | --------------------------------- | ---------- |
| 1  | F, J, Space           | U, H         | T, N         | A, K           | F, J                              | כ, ח     |
| 2  | U, R, K               | G, P, T      | L, P, E      | R, ı, M       | U, R, K                           | ו, ר, ל |
| 3  | D, E, I               | E, `.`, C  | S, F, U      | E, Ğ, N       | D, E, I                           | ג, ק, ן |
| 4  | C, G, N               | J, I, B      | C, D, K      | V, Ü, Z       | C, G, N                           | ב, ע, מ |
| 6  | T, S, L               | Y, O, N      | G, R, I      | O, İ, L       | T, S, L                           | א, ד, ך |
| 7  | O, B, A               | R, X, A      | Y, B, A      | H, Ç, U       | O, B, **Q**                 | ם, נ, ש |
| 8  | V, H, M               | K, D, M      | V, H, M      | C, T, S        | V, H, **`,`**             | ה, י, צ |
| 9  | period pos, comma pos | V, W         | `.`, `,` | `.`, B       | **`:`, `;`** (override) | ץ, ת     |
| 11 | W, X, ; pos           | `,`, Q, S  | W, X, O      | G, Ö, Y       | **Z**, X, **M**       | ', ס, ף  |
| 12 | Q, Y, P               | `'`, F, L  | Q, J, `;`  | F, D, P        | **A**, Y, P                 | /, ט, פ  |
| 13 | Z, Enter              | `;`, Enter | Z, Enter     | J, Enter       | **W**, Enter                | ז, Enter  |

Checks: the Dvorak and Colemak letter rows match the page text [V]. The Dvorak J prompt ("left middle finger down") matches J at position C [V and S]. Türkçe F: the J-at-Z position is verified by the site prompt, the rest of the grid is the standard Turkish F layout [S].

**QWERTZ** (German, Swiss Deutsch, Swiss Français, Croatian): only two rows change. Chapter 12 becomes "Q, Z, and P" (position Y holds Z) and chapter 13 becomes "Y and Enter" (position Z holds Y) [V for the swap].

**Türkçe Q** [V]: letters sit where QWERTY has them, except that position I holds the dotless ı. The dotted i (shift İ) is on the key right of Ş (the apostrophe position, right pinky). I confirmed this in the site's Lowercase view. Chapter 3 therefore teaches D, E and ı. Decide whether "I" in the title means ı or i (see section 11).

**Japanese and Chinese** keep the Latin letters in the same positions [V]. Hiragana is printed beside each key [V].

### 9.3 Right-side slots, all 30 layouts

These are the positions that differ even on QWERTY-letter layouts. They drive chapters 9, 11 and 13 and the whole punctuation chapter set. "End of home row" lists extra keys after the `;` position.

| #  | Layout           | `;` position (right pinky home) | End of home row | `/` position        | `,` position | `.` position | Extra keys                                   |
| -- | ---------------- | --------------------------------- | --------------- | --------------------- | -------------- | -------------- | -------------------------------------------- |
| 1  | US               | ;                                 | '               | /                     | ,              | .              | none                                         |
| 2  | British (PC)     | ;                                 | ' then # ~      | /                     | ,              | .              | ISO extra key \| left of Z                   |
| 3  | British          | ;                                 | '               | /                     | ,              | .              | £ on 3                                      |
| 4  | Canadian English | ;                                 | '               | /                     | ,              | .              | none                                         |
| 5  | Canadienne       | ; [V]                             | È              | É                    | ,              | .              | none noted                                   |
| 6  | Español LatAm   | **Ñ**                      | `: ;` key     | **Ç**          | ,              | .              | < > (top-left)                               |
| 7  | Español ISO     | **Ñ**                      | ´ then Ç      | -                     | ,              | .              | < >                                          |
| 8  | AZERTY           | **M**                       | `% Ù` key    | **=** (shift +) | ; (shift .)    | : (shift /)    | < > (top-left); `!` is on the 8 key        |
| 9  | Italiano         | **Ò**                      | À then Ù      | -                     | ,              | .              | < >                                          |
| 10 | Português PT    | **Ç**                      | º then ~       | -                     | ,              | .              | < >                                          |
| 11 | Brazil ABNT2     | **Ç**                      | ˆ then `} ]` | ; [V]                 | ,              | .              | extra `? /` key right of the `;` key [V] |
| 12 | Brazil ABNT      | **Ç**                      | `ˆ ~`        | ; [V]                 | ,              | .              | none                                         |
| 13 | Brazilian Pro    | ;                                 | '               | /                     | ,              | .              | AltGr                                        |
| 14 | Norwegian        | **Ø**                      | Æ              | -                     | ,              | .              | < >                                          |
| 15 | Dansk            | **Æ**                      | Ø              | -                     | ,              | .              | < >                                          |
| 16 | Swedish          | **Ö**                      | Ä              | -                     | ,              | .              | < >                                          |
| 17 | Finnish          | **Ö**                      | Ä              | -                     | ,              | .              | < >                                          |
| 18 | Deutsch          | **Ö**                      | Ä then #       | -                     | ,              | .              | < >                                          |
| 19 | Swiss Deutsch    | **Ö**                      | Ä then $       | -                     | ,              | .              | < >                                          |
| 20 | Swiss Français  | **É** [V]                  | `Ä À` key   | -                     | ,              | .              | < > (top-left)                               |
| 21 | Japanese         | ;                                 | '               | /                     | ,              | .              | none                                         |
| 22 | Chinese          | ;                                 | '               | /                     | ,              | .              | none                                         |
| 23 | Croatian         | **Č**                      | Ć then Ž      | -                     | ,              | .              | < >                                          |
| 24 | Estonian         | **Ö**                      | Ä then '       | -                     | ,              | .              | < >                                          |
| 25 | Icelandic        | **Æ**                      | ´              | **Þ**          | ,              | .              | < >                                          |
| 26 | Türkçe F       | **Y**                       | Ş              | `,`                 | **B**    | `.`          | < >                                          |
| 27 | Türkçe Q       | **Ş**                      | İ then `,`   | `.`                 | **Ö**   | **Ç**   | < >                                          |
| 28 | Hebrew           | ף                                | `,`           | `? /` as on US [V]  | ת             | ץ             | none                                         |
| 29 | Dvorak           | **S**                       | `-`           | **Z**           | **W**    | **V**    | none                                         |
| 30 | Colemak          | **O**                       | '               | /                     | ,              | .              | none                                         |

Notes:

- Bold means "different from US". Rows 6 to 20, 23 to 25 are [S] for glyphs and [V] for the extra keys named in section 3.
- AZERTY: comma is the unshifted key at position M (right index). The period is **Shift + the key at the comma position** (right middle) [S]. The doc earlier said "the period needs Shift" and that part is [V]. The exact position is [S].
- Brazil ABNT2/ABNT: the semicolon is on its own bottom-row key, as stated in the original capture [V], so `;` is not on the home row there.
- The Türkçe Q row is now verified by the live capture and the Lowercase view.

## 10. Change catalog by group

Every one of the 30 layouts falls into exactly one group.

| Group                                                 | Layouts                                                                                                      | Count    |
| ----------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | -------- |
| **A: no letter change**                         | 1 US, 2 British PC, 3 British, 4 Canadian English, 13 Brazilian Pro, 21 Japanese (Latin), 22 Chinese (Latin) | 7        |
| **B: letters QWERTY, right-pinky slot differs** | 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 17, 24, 25                                                               | 13       |
| **C: QWERTZ**                                   | 18, 19, 20, 23                                                                                               | 4        |
| **D: AZERTY**                                   | 8                                                                                                            | 1        |
| **E: Türkçe Q**                               | 27                                                                                                           | 1        |
| **F: non-QWERTY letters**                       | 26 Türkçe F, 29 Dvorak, 30 Colemak                                                                         | 3        |
| **G: script overlay**                           | 28 Hebrew (full), 21 Japanese kana mode                                                                      | 1 + mode |

### Group A: nothing to rewrite in the letter chapters

- Lesson text: identical.
- Instructions and directions: identical.
- Only difference: punctuation and symbol positions in Learn the Keys 2 (section 13), and the second extra key on British PC.
- British PC: the extra `#` key is a right-pinky reach at the end of the home row, next to Enter. It only matters for the Enter chapter and Learn the Keys 2 symbols.

### Group B: change the ; slot and add an accented-letter lesson

- Letter chapters 1 to 8 and 12 stay the same. Only the right-pinky slot changes.
- **Chapter 11 ("W, X, and ;")**: the third key is the letter in the table above (Ñ, Ò, Ç, Ø, Æ, Ö, Č and so on), not a semicolon. Retitle chapter 11 to "{W}, {X}, and {glyph at ; position}".
  - Spanish ISO and Italian: the semicolon is Shift + comma [V from the doc].
  - ABNT/ABNT2: semicolon is on its own bottom-row key [V].
  - Canadienne: `;` is kept [I].
- **Chapter 13 ("Z and Enter")**: Enter is still the right pinky. On ISO the Enter key is taller and there is an extra key between `'` and Enter. Add one sentence about it [S].
- **Chapter 9**: the comma and period positions match US [S], so no change.
- **Add** an "Extra letters" chapter (section 14) for the accented letters on the home and top rows.
- **Add** an AltGr mini-lesson where AltGr is needed for common symbols.
- Dead keys (Spanish ´ and ¨, Portuguese ~ ^ ` ´, Canadienne ¨ and ^, Brazilian ABNT accents) need their own short lesson: press the accent key, then the letter [S].

### Group C: QWERTZ

- Chapter 12 title: "Q, Z, and P". Position Y holds Z, which is still a right-index reach.
- Chapter 13 title: "Y and Enter". Position Z holds Y, which is still a left-pinky key.
- Chapter 11 and 13: same right-pinky slot rules as Group B (Ö, Ä, Ü and so on).
- Swiss Deutsch and Swiss Français have no ß [S]. German does, and the site shows it as "SS" in Uppercase mode [V].
- Croatian adds Č Ć Ž Š Đ in the right-pinky slots.

### Group D: AZERTY (hand-written overrides needed)

- Chapter 1 to 6: unchanged.
- **Chapter 7 ("O, B, and A")**: position A holds Q. Title becomes "O, B, and Q".
- **Chapter 8 ("V, H, and M")**: position M holds the comma. Pure substitution teaches comma here, and M moves to the right-pinky home slot.
- **Chapter 9 ("Period and Comma")**: pure substitution teaches `:` and `;`, which is not the point. Override: teach the comma (position M, right index) in chapter 8, and teach the period as **Shift + position comma** in a short Shift lesson.
- **Chapter 11**: W-position holds Z, ;-position holds M.
- **Chapter 12**: Q-position holds A. Title: "A, Y, and P".
- **Chapter 13**: Z-position holds W.
- Digits need Shift [V from the doc]. Learn the Keys 2 "Numbers Letters Numbers" must teach Shift + digit [I].

### Group E: Türkçe Q

- Chapter 3 ("D, E, and I"): position I holds dotless ı [S]. Pick one of two choices:
  - Teach ı at position I and add the dotted i later at the right-pinky `'` position. This keeps the position rule.
  - Teach the dotted i first. This breaks the position rule.
    My opinion: keep the position rule.
- Chapter 9: positions hold Ö (comma position) and Ç (period position), and `.` sits at the slash position [S, verify].
- Chapter 11: Ş at the `;` position [S]. Ğ and Ü sit right of P and fall in no chapter slot, so they go in the extra-letters chapter.

### Group F: Dvorak, Colemak, Türkçe F

- Fixed finger and direction text: unchanged under Model P.
- Chapter titles: generated.
- **Chapter drills**: single-glyph drills (jjjj, fffj) become the new glyph (hhhh, uuuh). Word drills must be regenerated from the glyphs learned so far.
- **Chapter 5, 10, 14**: review content must be regenerated.
- Dvorak: four chapters contain punctuation. Chapter 3 teaches `.`, chapter 11 teaches `,`, chapter 12 teaches `'` and chapter 13 teaches `;`. Chapter 9 teaches V and W. So "Period and Comma" is not a punctuation chapter any more.
- Colemak: closest to QWERTY. 16 of the 26 letter positions change (15 letters, plus the P position, which now holds `;`), so chapter 12 teaches `;`. Q, W, X, Z, C, V, B, M, H, A and the comma and period positions keep their glyphs, so chapters 8 and 13 are unchanged in content.
- Türkçe F: almost every position changes.

### Group G: Hebrew and Japanese kana

- Hebrew: glyph names are Hebrew letters. Text runs right to left. Drill strips and the typing result need a right-to-left mode. The Latin letter stays printed on each key [V].
- Final forms (ך ם ן ף ץ) are on their own keys [V].
- Japanese: two input modes exist. Latin letters (romaji) leave every chapter as US [V]. Kana typing uses the printed hiragana, so glyphs change as for Hebrew. Which mode the site expects was not checked.
- Chinese: letters are Latin (pinyin). Only punctuation changes [V].

## 11. Per-chapter impact matrix (Learn the Keys 1)

Cell key: **same** = text and drills identical to the US plan. **rename** = chapter title or glyph names change only. **override** = hand-written text. **regen** = word drills regenerated.

| Ch | Title            | A (7) | B (13)                   | C QWERTZ (4)                | D AZERTY                      | E Türkçe Q            | F Dvorak / Colemak / Türkçe F        | G Hebrew       |
| -- | ---------------- | ----- | ------------------------ | --------------------------- | ----------------------------- | ----------------------- | -------------------------------------- | -------------- |
| 1  | J, F, Space      | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 2  | U, R, K          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 3  | D, E, I          | same  | same                     | same                        | same                          | **override** (ı) | rename + regen (Dvorak includes `.`) | rename + regen |
| 4  | C, G, N          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 5  | Review 1         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 6  | T, S, L          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 7  | O, B, A          | same  | same                     | same                        | rename (Q)                    | same                    | rename + regen                         | rename + regen |
| 8  | V, H, M          | same  | same                     | same                        | **override** (M, comma) | same                    | rename + regen                         | rename + regen |
| 9  | Period and Comma | same  | same                     | same                        | **override**            | **override**      | rename + regen (Dvorak: V, W)          | rename + regen |
| 10 | Review 2         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 11 | W, X, ;          | same  | rename (letter on `;`) | rename                      | rename (Z, M)                 | rename                  | rename + regen                         | rename + regen |
| 12 | Q, Y, P          | same  | same                     | rename (Z)                  | rename (A)                    | same                    | rename + regen                         | rename + regen |
| 13 | Z, Enter         | same  | note on ISO Enter        | rename (Y) + ISO Enter note | rename (W)                    | ISO Enter note          | rename + regen                         | rename + regen |
| 14 | Wrap-up          | same  | add extra letters        | add extra letters           | add shift digits              | add Turkish letters     | regen                                  | regen          |
| 15 | Assessment 1     | same  | language text            | language text               | language text                 | language text           | regen                                  | regen          |

Group A is 7 layouts with **zero** chapter changes. Group B is 13 layouts with changes in chapters 11, 13, 14 and 15 plus an extra-letters chapter.

## 12. Counting the work

| Work item                                                    | Layouts affected                                                                                             | Effort                                                                                |
| ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------- |
| Glyph table (position → glyph, shift, AltGr) for 30 layouts | 30                                                                                                           | One data file. Roughly 40 keys per layout.                                            |
| Chapter title generation                                     | 30                                                                                                           | One template.                                                                         |
| Instruction and direction text                               | 30                                                                                                           | **One template set**, no per-layout copy. This is the main saving from Model P. |
| Word drills regenerated                                      | 3 non-QWERTY (Dvorak, Colemak, Türkçe F) plus Hebrew                                                       | Needs a word list per language and a generator that only uses learned glyphs.         |
| Hand-written overrides                                       | AZERTY (3 chapters), Türkçe Q (2), Dvorak (3 notes)                                                        | About 8 text blocks.                                                                  |
| New short lessons                                            | AltGr (18 layouts), dead keys (about 6), ISO extra key (all ISO layouts), accented-letter chapter (about 18) | Section 14.                                                                           |

AltGr is drawn on layouts 6 to 20 and 23 to 25, which is 18 layouts and includes Brazilian Pro [V from section 3].

## 13. Learn the Keys 2: what changes per chapter

I only know the chapter names for this course [from the earlier pass]. Everything below is [I] unless marked.

| Chapter                                           | What changes per layout                                                                                                                                                                                                          |
| ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Shift Key and Capitalization                      | Shift fingers are the same: the opposite hand's pinky. ISO left Shift is shorter, so the reach differs slightly. Capitals of Ñ, Ç, É and so on. Türkçe: İ and I are different capitals. ß shows as "SS" in uppercase [V]. |
| Basic Punctuation                                 | Positions of `. , ? ! ' " ; :` differ. See the table below. AZERTY: `?` and `.` need Shift. Dvorak: `?` is Shift + the key at the `[` position.                                                                        |
| Intermediate Punctuation                          | Hyphen, slash, brackets, parentheses move. Chinese punctuation is full-width and different [V].                                                                                                                                  |
| Numbers Letters Numbers                           | Digits sit in the same positions for 29 layouts. **AZERTY digits need Shift** [V]. Dvorak and Colemak keep digits in the same order [S].                                                                                   |
| Advanced Symbols (18 screens)                     | The biggest change: `@ # $ % ^ & * ( ) _ + = { } [ ] \                                                                                                                                                                           |
| Job Application Prep                              | The `@` in email addresses needs AltGr on many layouts. Phone and date formats, accented names, currency and address formats are local.                                                                                        |
| Just for Fun                                      | Text language.                                                                                                                                                                                                                   |
| Final Review, Personalized Practice, Assessment 2 | Regenerate from the glyph set and the language.                                                                                                                                                                                  |

Where the `@` sits [S, check on screen]:

| Layout                                                        | How to type @             |
| ------------------------------------------------------------- | ------------------------- |
| US, Canadian English, Brazil ABNT2                            | Shift + 2                 |
| British PC                                                    | Shift + the `'` key [V] |
| AZERTY                                                        | AltGr + 0                 |
| German                                                        | AltGr + Q                 |
| Spanish (ISO and LatAm), Portuguese PT, Nordic (4), Swiss (2) | AltGr + 2                 |
| Italiano                                                      | AltGr + Ò                |

Every other layout needs a look at the drawn keyboard.

## 14. Language and extra characters

Layout and language are different things. A US keyboard can type Spanish and a Spanish keyboard can type English. I did not check whether the site's drill words change language per layout. The site's 14-language picker (section 2) only chooses a layout.

My suggestion: give each lesson set a **layout** and a **text language**, and default the language from the layout.

| Layout group                                   | Default drill language  | Extra characters to teach                       |
| ---------------------------------------------- | ----------------------- | ----------------------------------------------- |
| US, British, Canadian English, Dvorak, Colemak | English                 | none                                            |
| Canadienne                                     | French (Canada)         | É È À Ç Ù, ^ and ¨ dead keys              |
| Español (2)                                   | Spanish                 | Ñ, ¿ ¡, accent dead key, Ç in ISO           |
| Français AZERTY                               | French                  | É È À Ù Ç direct; ^ and ¨ dead keys       |
| Italiano                                       | Italian                 | À È É Ì Ò Ù direct                        |
| Português PT, ABNT, ABNT2                     | Portuguese              | Ç, Ã Õ via ~ dead key, accents via dead keys |
| Brazilian Pro                                  | Portuguese (Brazil) [I] | AltGr, accents (no Ç key drawn [V])            |
| Norwegian, Dansk                               | Norwegian, Danish       | Å Æ Ø                                        |
| Swedish, Finnish                               | Swedish, Finnish        | Å Ä Ö                                        |
| Deutsch                                        | German                  | Ä Ö Ü ß                                     |
| Swiss Deutsch, Swiss Français                 | German or French        | Ä Ö Ü É È À, no ß [S]                    |
| Croatian                                       | Croatian                | Č Ć Š Ž Đ                                  |
| Estonian                                       | Estonian                | Õ Ä Ö Ü, Š Ž via AltGr [S]                |
| Icelandic                                      | Icelandic               | Þ Ð Æ Ö, accented vowels                    |
| Türkçe F, Türkçe Q                         | Turkish                 | Ğ Ü Ş İ ı Ö Ç                            |
| Hebrew                                         | Hebrew                  | Right-to-left text, final-form letters          |
| Japanese                                       | Japanese                | Hiragana (kana mode) or romaji conversion       |
| Chinese                                        | Chinese (pinyin)        | Pinyin entry; needs an input method             |

Japanese and Chinese raise an extra problem: a typing test measures characters entered, but pinyin and romaji produce different text from what was typed. Decide how to count speed.

## 15. Extra lessons to add

| New lesson               | Needed on                                                 | Notes                                                                                                                                                                                                                                               |
| ------------------------ | --------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ISO extra keys           | Every ISO layout                                          | On a real ISO keyboard the key left of Z is a left-pinky reach and the key before Enter is a right-pinky reach [S]. The site draws the `< >` key at the top-left on most ISO layouts (section 7), so the drawn keyboard may not match a real one. |
| AltGr                    | 18 layouts [V]                                            | Press with the right thumb along with the key [S].                                                                                                                                                                                                  |
| Dead keys                | Español, Português, Canadienne, AZERTY, some Nordic [S] | Accent key first, then letter.                                                                                                                                                                                                                      |
| Accented letters chapter | Group B, C, AZERTY, Turkish                               | Teach home-row and top-row accented letters like any other key, using the position rule.                                                                                                                                                            |
| Shift + digits           | AZERTY                                                    | [V]                                                                                                                                                                                                                                                 |
| Right-to-left drills     | Hebrew                                                    | The drill strip direction, caret direction and results.                                                                                                                                                                                             |
| Kana or IME entry        | Japanese, Chinese                                         | Out of scope until you decide how to score.                                                                                                                                                                                                         |

## 16. Build checklist and data shape

1. **Store each layout as data**: for every physical key position, the base glyph, the shifted glyph, the AltGr glyph and the finger.
2. **Store the chapter plan as positions**, not letters. Example: `{ch: 1, slots: ["F","J","Space"]}`.
3. **Generate every finger sentence** from the position table in 8.1. Do not write "index finger" in any coach bubble.
4. **Generate direction phrases** from the row and column vector in 8.1. Keep the observed wording: "Use your X finger to:" for home keys, "Move your X finger {direction} to:" for reach keys.
5. **Use placeholders in all coach text**: `{g(F)}`, `{g(D)}`, `{g(K)}`, with a `name()` table for punctuation.
6. **Apply the override list** from section 10: AZERTY chapters 7 to 9, 11 to 13; Türkçe Q chapter 3 and 9; Dvorak chapter notes.
7. **Regenerate word drills** from the glyphs learned so far, per language.
8. **Position the falling-letter lanes** from the layout's key columns.
9. **Add the new lessons** in section 15 where the layout needs them.
10. **Check rendering** of each layout visually. Punctuation placement in section 9.3 is the weakest data.

Example data, Dvorak, positions F and J:

```
{ "layout": "dvorak",
  "keys": { "F": {"base": "u", "shift": "U", "finger": "L-index", "home": true},
            "J": {"base": "h", "shift": "H", "finger": "R-index", "home": true} },
  "chapters": [ {"ch": 1, "slots": ["F", "J", "Space"]} ] }
```

## 17. What I did and did not check

**Checked on the live site [V]:**

- The dropdown, with all 30 layouts and their values (read twice).
- The keyboard text of all 30 layouts, read in the first pass and read again in a second live pass. The second pass matched the first.
- Screenshots or zooms of the drawn keyboard for 19 layouts: US, British PC, Canadienne, AZERTY, ABNT2, Finnish, Deutsch, both Swiss, Japanese, Chinese, Croatian, Estonian, Icelandic, Türkçe F, Türkçe Q, Hebrew, Dvorak and Colemak. They match the page text. The other 11 layouts were read from the page text only.
- Lowercase view of Deutsch, Türkçe F and Türkçe Q (this settled ß, ı and i).
- The first J prompt for all 30 layouts (first pass only. The second pass landed on a screen with no key prompt).
- The T prompt under US and under Dvorak, and the chapter 6 coach screen under Dvorak.
- Chapter 1 screens 1 to 3 on US.
- The settings dialog and the English "Need help deciding?" path.

**Worked out by logic, not seen on screen [S] and [I]:**

- Everything in sections 8 to 16 (the lesson plan). The finger map comes from how touch typing is normally taught.
- The pairing of accent keys in A.5 (which label is shifted and which is base) is my reading of the page text.
- The "@" table in section 13.

**Not checked:**

- Chapter 1 screens 4 to 11.
- Chapters 2 to 13 and everything in Learn the Keys 2.
- Whether any drill beyond chapter 1 screen 2 is layout-dependent, or whether drill words change language per layout.
- Coach text under any layout other than Dvorak.
- Shifted and AltGr glyphs. The site only draws the shift label and the base label.
- The logged-in Account Settings page.
- Non-English "Need help deciding?" paths.

## Appendix A. Full key maps for all 30 layouts (live capture, 12 December 2026)

These come from the page text of the lesson keyboard, read for each layout after saving it in Keyboard Settings. A second live pass re-read all 30 layouts and matched the first pass. Raw data is also in `Keyboard Layouts Data.json`.

**Reading the tables.** Columns are the **US QWERTY position names**. The cell is the base glyph the site prints on that physical key. **Bold** means different from US. For Hebrew and Japanese the cell shows the native character, and the Latin letter stays printed beside it.

**A.1 Top row (positions Q to P)**

| #  | Layout                     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 31 | British (PC)               | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 13 | British                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 5  | Canadian (English)         | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 4  | Canadienne (Français)     | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 23 | Español (America Latina)  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 17 | Español (ISO)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 6  | Français (AZERTY)         | **A**  | **Z**  | E            | R            | T            | Y            | U            | I            | O            | P            |
| 3  | Italiano                   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 7  | Português (Portugal)      | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 33 | Português (Brazil ABNT2)  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 32 | Português (Brazil ABNT)   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 8  | Português (Brazilian Pro) | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 9  | Norwegian                  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 11 | Dansk (Danish)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 12 | Swedish                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 24 | Finnish                    | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 14 | Deutsch (QWERTZ)           | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 15 | Swiss Deutsch (QWERTZ)     | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 25 | Swiss Français (QWERTZ)   | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 19 | Japanese (日本語)          | **た** | **て** | **い** | **す** | **か** | **ん** | **な** | **に** | **ら** | **せ** |
| 18 | Chinese (中文)             | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 34 | Croatian                   | Q            | W            | E            | R            | T            | **Z**  | U            | I            | O            | P            |
| 21 | Estonian                   | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 10 | Icelandic                  | Q            | W            | E            | R            | T            | Y            | U            | I            | O            | P            |
| 36 | Türkçe F                 | **F**  | **G**  | **Ğ** | **ı** | **O**  | **D**  | **R**  | **N**  | **H**  | P            |
| 26 | Türkçe Q                 | Q            | W            | E            | R            | T            | Y            | U            | **ı** | O            | P            |
| 37 | Hebrew                     | **/**  | **'**  | **ק** | **ר** | **א** | **ט** | **ו** | **ן** | **ם** | **פ** |
| 16 | Dvorak                     | **'**  | **,**  | **.**  | **P**  | **Y**  | **F**  | **G**  | **C**  | **R**  | **L**  |
| 27 | Colemak                    | Q            | W            | **F**  | **P**  | **G**  | **J**  | **L**  | **U**  | **Y**  | **;**  |

**A.2 Home row (positions A to ;)**

| #  | Layout                     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 31 | British (PC)               | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 13 | British                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 5  | Canadian (English)         | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 4  | Canadienne (Français)     | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 23 | Español (America Latina)  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ñ** |
| 17 | Español (ISO)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ñ** |
| 6  | Français (AZERTY)         | **Q**  | S            | D            | F            | G            | H            | J            | K            | L            | **M**  |
| 3  | Italiano                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ò** |
| 7  | Português (Portugal)      | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 33 | Português (Brazil ABNT2)  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 32 | Português (Brazil ABNT)   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ç** |
| 8  | Português (Brazilian Pro) | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 9  | Norwegian                  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ø** |
| 11 | Dansk (Danish)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Æ** |
| 12 | Swedish                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 24 | Finnish                    | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 14 | Deutsch (QWERTZ)           | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 15 | Swiss Deutsch (QWERTZ)     | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 25 | Swiss Français (QWERTZ)   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **É** |
| 19 | Japanese (日本語)          | **ち** | **と** | **し** | **は** | **き** | **く** | **ま** | **の** | **り** | ;            |
| 18 | Chinese (中文)             | A            | S            | D            | F            | G            | H            | J            | K            | L            | ;            |
| 34 | Croatian                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Č** |
| 21 | Estonian                   | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ö** |
| 10 | Icelandic                  | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Æ** |
| 36 | Türkçe F                 | **U**  | **i**  | **E**  | **A**  | **Ü** | **T**  | **K**  | **M**  | L            | **Y**  |
| 26 | Türkçe Q                 | A            | S            | D            | F            | G            | H            | J            | K            | L            | **Ş** |
| 37 | Hebrew                     | **ש** | **ד** | **ג** | **כ** | **ע** | **י** | **ח** | **ל** | **ך** | **ף** |
| 16 | Dvorak                     | A            | **O**  | **E**  | **U**  | **I**  | **D**  | **H**  | **T**  | **N**  | **S**  |
| 27 | Colemak                    | A            | **R**  | **S**  | **T**  | **D**  | H            | **N**  | **E**  | **I**  | **O**  |

**A.3 Bottom row (positions Z to /)**

| #  | Layout                     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| -- | -------------------------- | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ | ------------ |
| 1  | United States Standard     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 31 | British (PC)               | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 13 | British                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 5  | Canadian (English)         | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 4  | Canadienne (Français)     | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **É** |
| 23 | Español (America Latina)  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **Ç** |
| 17 | Español (ISO)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 6  | Français (AZERTY)         | **W**  | X            | C            | V            | B            | N            | **,**  | **;**  | **:**  | **=**  |
| 3  | Italiano                   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 7  | Português (Portugal)      | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 33 | Português (Brazil ABNT2)  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **;**  |
| 32 | Português (Brazil ABNT)   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **;**  |
| 8  | Português (Brazilian Pro) | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 9  | Norwegian                  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 11 | Dansk (Danish)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 12 | Swedish                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 24 | Finnish                    | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 14 | Deutsch (QWERTZ)           | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 15 | Swiss Deutsch (QWERTZ)     | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 25 | Swiss Français (QWERTZ)   | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 19 | Japanese (日本語)          | **つ** | **さ** | **そ** | **ひ** | **こ** | **み** | **も** | ,            | .            | /            |
| 18 | Chinese (中文)             | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | /            |
| 34 | Croatian                   | **Y**  | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 21 | Estonian                   | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **-**  |
| 10 | Icelandic                  | Z            | X            | C            | V            | B            | N            | M            | ,            | .            | **Þ** |
| 36 | Türkçe F                 | **J**  | **Ö** | **V**  | **C**  | **Ç** | **Z**  | **S**  | **B**  | .            | **,**  |
| 26 | Türkçe Q                 | Z            | X            | C            | V            | B            | N            | M            | **Ö** | **Ç** | **.**  |
| 37 | Hebrew                     | **ז** | **ס** | **ב** | **ה** | **נ** | **מ** | **צ** | **ת** | **ץ** | /            |
| 16 | Dvorak                     | **;**  | **Q**  | **J**  | **K**  | **X**  | **B**  | M            | **W**  | **V**  | **Z**  |
| 27 | Colemak                    | Z            | X            | C            | V            | B            | **K**  | M            | ,            | .            | /            |

### A.4 How many positions differ from US

Counts are over the 30 positions in tables A.1 to A.3.

| #  | Layout                     | Positions that differ | Which                                                                                                                                                                                                   |
| -- | -------------------------- | --------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1  | United States Standard     | 0                     | none                                                                                                                                                                                                    |
| 31 | British (PC)               | 0                     | none                                                                                                                                                                                                    |
| 13 | British                    | 0                     | none                                                                                                                                                                                                    |
| 5  | Canadian (English)         | 0                     | none                                                                                                                                                                                                    |
| 4  | Canadienne (Français)     | 1                     | /→É                                                                                                                                                                                                   |
| 23 | Español (America Latina)  | 2                     | ;→Ñ, /→Ç                                                                                                                                                                                            |
| 17 | Español (ISO)             | 2                     | ;→Ñ, /→-                                                                                                                                                                                             |
| 6  | Français (AZERTY)         | 9                     | Q→A, W→Z, A→Q, ;→M, Z→W, M→,, ,→;, .→:, /→=                                                                                                                                                    |
| 3  | Italiano                   | 2                     | ;→Ò, /→-                                                                                                                                                                                             |
| 7  | Português (Portugal)      | 2                     | ;→Ç, /→-                                                                                                                                                                                             |
| 33 | Português (Brazil ABNT2)  | 2                     | ;→Ç, /→;                                                                                                                                                                                             |
| 32 | Português (Brazil ABNT)   | 2                     | ;→Ç, /→;                                                                                                                                                                                             |
| 8  | Português (Brazilian Pro) | 0                     | none                                                                                                                                                                                                    |
| 9  | Norwegian                  | 2                     | ;→Ø, /→-                                                                                                                                                                                             |
| 11 | Dansk (Danish)             | 2                     | ;→Æ, /→-                                                                                                                                                                                             |
| 12 | Swedish                    | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 24 | Finnish                    | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 14 | Deutsch (QWERTZ)           | 4                     | Y→Z, ;→Ö, Z→Y, /→-                                                                                                                                                                                 |
| 15 | Swiss Deutsch (QWERTZ)     | 4                     | Y→Z, ;→Ö, Z→Y, /→-                                                                                                                                                                                 |
| 25 | Swiss Français (QWERTZ)   | 4                     | Y→Z, ;→É, Z→Y, /→-                                                                                                                                                                                 |
| 19 | Japanese (日本語)          | 26                    | Q→た, W→て, E→い, R→す, T→か, Y→ん, U→な, I→に, O→ら, P→せ, A→ち, S→と, D→し, F→は, G→き, H→く, J→ま, K→の, L→り, Z→つ, X→さ, C→そ, V→ひ, B→こ, N→み, M→も                    |
| 18 | Chinese (中文)             | 0                     | none                                                                                                                                                                                                    |
| 34 | Croatian                   | 4                     | Y→Z, ;→Č, Z→Y, /→-                                                                                                                                                                                 |
| 21 | Estonian                   | 2                     | ;→Ö, /→-                                                                                                                                                                                             |
| 10 | Icelandic                  | 2                     | ;→Æ, /→Þ                                                                                                                                                                                            |
| 36 | Türkçe F                 | 27                    | Q→F, W→G, E→Ğ, R→ı, T→O, Y→D, U→R, I→N, O→H, A→U, S→i, D→E, F→A, G→Ü, H→T, J→K, K→M, ;→Y, Z→J, X→Ö, C→V, V→C, B→Ç, N→Z, M→S, ,→B, /→,                                   |
| 26 | Türkçe Q                 | 5                     | I→ı, ;→Ş, ,→Ö, .→Ç, /→.                                                                                                                                                                        |
| 37 | Hebrew                     | 29                    | Q→/, W→', E→ק, R→ר, T→א, Y→ט, U→ו, I→ן, O→ם, P→פ, A→ש, S→ד, D→ג, F→כ, G→ע, H→י, J→ח, K→ל, L→ך, ;→ף, Z→ז, X→ס, C→ב, V→ה, B→נ, N→מ, M→צ, ,→ת, .→ץ |
| 16 | Dvorak                     | 28                    | Q→', W→,, E→., R→P, T→Y, Y→F, U→G, I→C, O→R, P→L, S→O, D→E, F→U, G→I, H→D, J→H, K→T, L→N, ;→S, Z→;, X→Q, C→J, V→K, B→X, N→B, ,→W, .→V, /→Z                                  |
| 27 | Colemak                    | 17                    | E→F, R→P, T→G, Y→J, U→L, I→U, O→Y, P→;, S→R, D→S, F→T, G→D, J→N, K→E, L→I, ;→O, N→K                                                                                                    |

### A.5 Raw keyboard text per layout

Each block is the page text in DOM order: number row, top row, home row, bottom row, bottom bar. Two-label keys list the shifted label first. Pairing of accent keys is my reading. Check the raw text if a pairing matters to you.

#### 1. United States Standard (dropdown value 1)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 31. British (PC) (dropdown value 31)

- First J prompt: Use your right index finger to: (first pass)

```
Number: | \ ! 1 " 2 £ 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] ~ #
Home:   A S D F G H J K L : ; @ '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 13. British (dropdown value 13)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 £ 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 5. Canadian (English) (dropdown value 5)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 4. Canadienne (Français) (dropdown value 4)

- First J prompt: Use your right index finger to: (first pass)

```
Number: Ù ! 1 @ 2 # 3 $ 4 % 5 ? 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ¨ ^ Ç À
Home:   A S D F G H J K L : ; È
Bottom: Z X C V B N M ' , " . É
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 23. Español (America Latina) (dropdown value 23)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ¡ 1 ! 2 # 3 $ 4 % 5 / 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P º ´ ¨ ` " '
Home:   A S D F G H J K L Ñ : ;
Bottom: Z X C V B N M ¿ , ? . Ç
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 17. Español (ISO) (dropdown value 17)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 · 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ¿ ¡
Top:    Q W E R T Y U I O P ^ ` * + Ç
Home:   A S D F G H J K L Ñ ¨ ´
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 6. Français (AZERTY) (dropdown value 6)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < 1 & 2 É 3 " 4 ' 5 ( 6 § 7 È 8 ! 9 Ç 0 À ° ) _ -
Top:    A Z E R T Y U I O P ¨ ^ * $ £ `
Home:   Q S D F G H J K L M % Ù
Bottom: W X C V B N ? , . ; / : + =
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 3. Italiano (dropdown value 3)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 £ 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ^ Ì
Top:    Q W E R T Y U I O P É È * + ù
Home:   A S D F G H J K L Ç Ò ° À § Ù
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 7. Português (Portugal) (dropdown value 7)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' * +
Top:    Q W E R T Y U I O P ª º ` ´ | \
Home:   A S D F G H J K L Ç ^ ~
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 33. Português (Brazil ABNT2) (dropdown value 33)

- First J prompt: Use your right index finger to: (first pass)

```
Number: " ' ! 1 @ 2 # 3 $ 4 % 5 ¨ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ` ´ { [
Home:   A S D F G H J K L Ç ˆ } ]
Bottom: Z X C V B N M < , > . : ; ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 32. Português (Brazil ABNT) (dropdown value 32)

- First J prompt: Use your right index finger to: (first pass)

```
Number: " ' ! 1 @ 2 # 3 $ 4 % 5 ¨ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P ` ´ { [ } ]
Home:   A S D F G H J K L Ç ˆ ~
Bottom: Z X C V B N M < , > . : ;
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 8. Português (Brazilian Pro) (dropdown value 8)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W E R T Y U I O P { [ } ] | \
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 9. Norwegian (dropdown value 9)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ø Æ
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 11. Dansk (Danish) (dropdown value 11)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y U I O P Å ˆ ¨ * '
Home:   A S D F G H J K L Æ Ø
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 12. Swedish (dropdown value 12)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 24. Finnish (dropdown value 24)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + ` ´
Top:    Q W E R T Y Ü U I O P Å ^ ¨ * @
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 14. Deutsch (QWERTZ) (dropdown value 14)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 § 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? SS ` ´
Top:    Q W E R T Z U I O P Ü * + ' #
Home:   A S D F G H J K L Ö Ä
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 15. Swiss Deutsch (QWERTZ) (dropdown value 15)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < + 1 " 2 * 3 Ç 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ` ^
Top:    Q W E R T Z U I O P È Ü ! ¨ £ $
Home:   A S D F G H J K L É Ö À Ä
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 25. Swiss Français (QWERTZ) (dropdown value 25)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 ' 2 ^ 3 + 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' ` ^
Top:    Q W E R T Z U I O P Ü È ! ¨ £ $
Home:   A S D F G H J K L É Ä À
Bottom: Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 19. Japanese (日本語) (dropdown value 19)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    た Q て W い E す R か T ん Y な U に I ら O せ P { [ } ] | \
Home:   ち A と S し D は F き G く H ま J の K り L : ; " '
Bottom: つ Z さ X そ C ひ V こ B み N も M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 18. Chinese (中文) (dropdown value 18)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ · ! 1 @ 2 # 3 ¥ 4 % 5 …… 6 & 7 * 8 ) 9 ( 0 _ - + =
Top:    Q W E R T Y U I O P 「 【 」 】 | 、
Home:   A S D F G H J K L : ; " '
Bottom: Z X C V B N M 《 , 》 . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 34. Croatian (dropdown value 34)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the bottom row of the page text.

```
Number: ¨ ¸ ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? ' * +
Top:    Q W E R T Z U I O P Š Đ
Home:   A S D F G H J K L Č Ć Ž
Bottom: > < Y X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl cmd alt alt gr cmd ctrl
```

#### 21. Estonian (dropdown value 21)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 € 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? + – '
Top:    Q W E R T Y U I O P Ü Õ * '
Home:   A S D F G H J K L Ö Ä
Bottom: Z X C V B N M ; , : . _ -
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 10. Icelandic (dropdown value 10)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the number row of the page text.

```
Number: > < ! 1 " 2 # 3 $ 4 % 5 & 6 / 7 ( 8 ) 9 = 0 Ö _ -
Top:    Q W E R T Y U I O P Ð ? ' * +
Home:   A S D F G H J K L Æ ´
Bottom: Z X C V B N M ; , : . Þ
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 36. Türkçe F (dropdown value 36)

- First J prompt: Move your left pinkie down to: (first pass)
- A `W` key sits at the far left of the bottom row, where the ISO key would be.

```
Number: ± § ! 1 * 2 " 3 ' 4 ( 5 / 6 ) 7 - 8 % 9 : 0 X Q
Top:    F G Ğ I O D R N H P $ ; < >
Home:   U I E A Ü T K M L Y Ş + =
Bottom: W J Ö V C Ç Z S B ? . - ,
Bar:    ⇧ shift control option command command option control
```

#### 26. Türkçe Q (dropdown value 26)

- First J prompt: Use your right index finger to: (first pass)
- Extra ISO `> <` key appears in the bottom row of the page text.

```
Number: É " ! 1 ' 2 ^ 3 + 4 % 5 & 6 / 7 ( 8 ) 9 = 0 ? * _ -
Top:    Q W E R T Y U I I O P Ğ Ü
Home:   A S D F G H J K L Ş İ I ; ,
Bottom: > < Z X C V B N M Ö Ç : .
Bar:    ⇧ shift ctrl alt cmd cmd alt gr ctrl
```

#### 37. Hebrew (dropdown value 37)

- First J prompt: Use your right index finger to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    / Q ' W ק E ר R א T ט Y ו U ן I ם O פ P ] [ [ ] \ \
Home:   ש A ד S ג D כ F ע G י H ח J ל K ך L ף ; , '
Bottom: ז Z ס X ב C ה V נ B מ N צ M ת , ץ . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 16. Dvorak (dropdown value 16)

- First J prompt: Move your left middle finger down to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 { [ } ]
Top:    " ' < , > . P Y F G C R L ? / + = | \
Home:   A O E U I D H T N S _ -
Bottom: : ; Q J K X B M W V Z
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

#### 27. Colemak (dropdown value 27)

- First J prompt: Move your right index finger up to: (first pass)

```
Number: ~ ` ! 1 @ 2 # 3 $ 4 % 5 ^ 6 & 7 * 8 ( 9 ) 0 _ - + =
Top:    Q W F P G J L U Y : ; { [ } ] | \
Home:   A R S T D H N E I O " '
Bottom: Z X C V B K M < , > . ? /
Bar:    ⇧ shift ctrl alt cmd cmd alt ctrl
```

Sources:

- [Change Your Keyboard Settings (Student)](https://support.typing.com/en/articles/9048065)
- [How to Set/Change the Class Keyboard Layout (Teacher)](https://support.typing.com/en/articles/9051649)
- [Typing.com blog on Dvorak](https://www.typing.com/blog/dvorak-keyboard/)
- [Keyboarding Curriculum, Typing.c](https://www.typing.com/en-gb/curriculum/keyboarding)

# Typing.com keyboard layouts and what changes in the lessons

Site facts checked live on 12 December 2026 in a logged-out Chrome session, on Learn the Keys 1, chapter 1 ("J, F, and Space"). Sections 8 to 15 are the lesson-change plan, worked out by logic from those facts plus standard layout knowledge.

## How to read this document

Every claim carries one of these tags where it matters:

- **[V] Verified**: I saw it on the live site.
- **[S] Standard layout**: it comes from how the layout is normally built, not from the Typing.com page. Not seen on screen.
- **[I] Inferred**: worked out from verified facts plus the US lesson text.

Key grids were read from the page text, which lists keys in DOM order. Letter rows are reliable. Punctuation positions are less certain, so check any layout visually before relying on them.

## 0. The home-row rule: what holds and what does not

Your rule: every keyboard is typed with the same home row, so apply that. Here is how far it goes.

**It holds for fingers and positions, on all 30 layouts [S].**

- The home keys are always the physical keys at A S D F (left hand) and J K L ; (right hand). Fingers rest on them the same way on every layout.
- Every other key is reached by the same finger from the same home key: R is left index up from F, comma is right middle down from K, and so on. Only the glyph printed on the key changes.
- ISO keyboards (most non-US layouts) add an extra key left of Z and an extra key at the end of the home row. Fingers do not change. The left pinky covers the first extra key and the right pinky covers the second.

**It does not hold for the letters sitting on the home row.**

- US, British, Canadian and most others: home row is A S D F / J K L ;
- AZERTY: Q S D F / J K L M
- Dvorak: A O E U / H T N S
- Colemak: A R S T / N E I O
- Türkçe F: U İ E A / K M L Y
- Hebrew: ש ד ג כ / ח ל ך ף
- Spanish, Italian, Nordic, German and others: the right-pinky `;` key carries a letter (Ñ, Ò, Ø, Æ, Ö, Ç, Č, É and so on).

So "J, F, and Space" is the home row only on QWERTY-letter layouts, AZERTY and QWERTZ. On Dvorak the J glyph is on a bottom-row key [V]. That is what the site teaches today, and it is a bad fit for your rule.

**My direct opinion:** teach by position and print the glyph. Do not teach by glyph and recompute the finger. Section 8 explains why.

## 1. Summary of what the site does

1. Typing.com offers **30 keyboard layouts** in one dropdown [V]. This matches the support article.
2. The lessons are written around **Latin letter names**: "Type the J key", "T, S, and L Keys". The site's own blog says it teaches QWERTY because it is the most common. Picking another layout re-labels and re-positions the on-screen keyboard but keeps the same letter sequence [V].
3. When you change layout, the site regenerates the keyboard graphic, the highlighted key, the hands overlay and the finger sentence on key-prompt screens [V].
4. The site does not rewrite fixed text. Verified: the chapter 6 coach screen still gives US-layout advice under Dvorak [V].
5. The direction phrase is not reliably recomputed. Verified: "up and to the right one key" for the T key appears under both US and Dvorak. In Dvorak, T is a home-row key (right middle), so the phrase is wrong there [V, with the Dvorak position from S].

## 2. Where the layout is set

| Place                | Path                                                                                                | Notes                                                                                                                                                                                |
| -------------------- | --------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Inside any lesson    | The "Keyboard Settings" gear link at the top right of the on-screen keyboard                        | Dialog: Show Keyboard, Show Hands, Right Hand Only, Left Hand Only, Animated Hands, Live Speed & Accuracy, Keyboard Letter Case (Uppercase or Lowercase), Keyboard Layout, Save [V]. |
| Logged-in account    | Your name, then Account Settings, then Language & Keyboard, then Keyboard Layout                    | From the support article. Not tested, since I was logged out.                                                                                                                        |
| Teacher, whole class | Classes, then Advanced Options, then Keyboard Settings, then Keyboard Layout, then Save All Changes | From the support article. Per-student layouts need PLUS.                                                                                                                             |

- The support article says the site layout must match the computer's own keyboard setting.
- A teacher can lock these settings, so some options may be greyed out for a student.
- As a guest, the layout I saved stayed in place when I opened another lesson in the same browser [V].

**"Need help deciding?"** opens "Select Your Keyboard Language" with 14 choices: English, French, Spanish, Icelandic, Chinese, Italian, Danish, Japanese, German, Norwegian, Estonian, Portuguese, Finnish, Swedish [V].

- I opened only the English path. It shows "Identify Your Keyboard": "Which of the following key placements most closely represents your keyboard layout?". It compares the right-hand key cluster (`[ ] \`, `'`, `enter`, `/`, `shift`) for US Standard, British (PC), British and Canadian (English).
- Croatian, Turkish, Hebrew, Dvorak and Colemak are not in the 14 languages.
- The other 13 language paths were not opened.

## 3. The 30 layouts

Layouts are listed in dropdown order. "QWERTY letters" means Q W E R T Y U I O P / A S D F G H J K L / Z X C V B N M. The last column is the first prompt of chapter 1 for the J key, captured for every layout [V].

| #  | Dropdown label             | Value | Letters                                                                         | What else differs from US on the drawn keyboard                                                                                                                                       | J prompt                                        |
| -- | -------------------------- | ----- | ------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| 1  | United States Standard     | 1     | QWERTY letters                                                                  | Baseline                                                                                                                                                                              | Use your right index finger to:                 |
| 2  | British (PC)               | 31    | QWERTY letters                                                                  | Top-left key is \| and \. Shift+2 is ", shift+3 is £. The `'` key also carries @. An extra ~ and # key at the end of the home row.                                                 | right index                                     |
| 3  | British                    | 13    | QWERTY letters                                                                  | Same as the US grid except £ replaces # on the 3 key.                                                                                                                                | right index                                     |
| 4  | Canadian (English)         | 5     | QWERTY letters                                                                  | Identical to the US grid as drawn.                                                                                                                                                    | right index                                     |
| 5  | Canadienne (Français)     | 4     | QWERTY letters                                                                  | Top-left key shows Ù. ? sits on 6. After P: a ¨ and ^ key, then Ç and À. È at the end of the home row. The bottom-right keys carry ' , " . and É. No { [ } ] \| keys appear.    | right index                                     |
| 6  | Español (America Latina)  | 23    | QWERTY letters                                                                  | Extra < > key. Ñ ¿ ¡ º Ç and the accent keys ´ ¨ ` appear. AltGr ("gr") appears in the space row.                                                                              | right index                                     |
| 7  | Español (ISO)             | 17    | QWERTY letters                                                                  | Extra < > key. Ñ Ç ¿ ¡ · and ^ ` ¨ ´ appear. Shift+, is ; and shift+. is :. AltGr.                                                                                             | right index                                     |
| 8  | Français (AZERTY)         | 6     | **A Z E R T Y U I O P / Q S D F G H J K L M / W X C V B N**               | Digits need Shift (symbols on the base row, with ! on the 8 key). É È Ç À Ù § £ appear. Comma, semicolon and colon are on the bottom row. Extra < >. AltGr.                    | right index                                     |
| 9  | Italiano                   | 3     | QWERTY letters                                                                  | Extra < >. Ì É È Ç Ò À Ù appear. Shift+, is ;. AltGr.                                                                                                                          | right index                                     |
| 10 | Português (Portugal)      | 7     | QWERTY letters                                                                  | Extra < >. Ç ª º and the accent keys ~ ^ ` ´ appear. AltGr.                                                                                                                       | right index                                     |
| 11 | Português (Brazil ABNT2)  | 33    | QWERTY letters                                                                  | Ç and accent keys. A bottom-right "? /" key is present. AltGr.                                                                                                                       | right index                                     |
| 12 | Português (Brazil ABNT)   | 32    | QWERTY letters                                                                  | Like ABNT2 without the bottom-right "? /" key. AltGr.                                                                                                                                 | right index                                     |
| 13 | Português (Brazilian Pro) | 8     | QWERTY letters                                                                  | Identical to the US grid as drawn, plus an AltGr key in the space row.                                                                                                                | right index                                     |
| 14 | Norwegian                  | 9     | QWERTY letters                                                                  | Å Ø Æ. Extra < >. The page text also lists an Ü between Y and U (see section 7). AltGr.                                                                                           | right index                                     |
| 15 | Dansk (Danish)             | 11    | QWERTY letters                                                                  | Å Æ Ø. € on 4. Extra < >. AltGr.                                                                                                                                                  | right index                                     |
| 16 | Swedish                    | 12    | QWERTY letters                                                                  | Å Ö Ä. € on 4. Extra < >. The page text also lists an Ü. AltGr.                                                                                                                  | right index                                     |
| 17 | Finnish                    | 24    | QWERTY letters                                                                  | Identical to Swedish as listed.                                                                                                                                                       | right index                                     |
| 18 | Deutsch (QWERTZ)           | 14    | **Q-row has Z, Z-row has Y**                                              | Ü Ö Ä and ß, which shows as "SS" in Uppercase mode. Extra < >. AltGr.                                                                                                             | right index                                     |
| 19 | Swiss Deutsch (QWERTZ)     | 15    | **Z and Y swapped**                                                       | Ç on 4, È Ü É Ö À Ä, £ and $. Extra < >. AltGr.                                                                                                                               | right index                                     |
| 20 | Swiss Français (QWERTZ)   | 25    | **Z and Y swapped**                                                       | Accent keys are listed in a different order from Swiss Deutsch (Ü È after P; É Ä À on the home row, no Ö), and the number-row symbols differ (see section 7). Extra < >. AltGr. | right index                                     |
| 21 | Japanese (日本語)          | 19    | QWERTY letters                                                                  | A hiragana character is printed next to each letter key (list below). Punctuation as US.                                                                                              | right index                                     |
| 22 | Chinese (中文)             | 18    | QWERTY letters                                                                  | Chinese punctuation: · on the backtick key, ¥ on 4, …… on 6, 「【 and 」】 on the bracket keys, 、 on backslash, 《 》 on < >.                                                    | right index                                     |
| 23 | Croatian                   | 34    | **Z and Y swapped**                                                       | Š Đ Č Ć Ž. Extra < >. AltGr. Modifier keys appear in a different order.                                                                                                          | right index                                     |
| 24 | Estonian                   | 21    | QWERTY letters                                                                  | Ü Õ Ö Ä. € on 4. An en-dash key. Extra < >. AltGr.                                                                                                                               | right index                                     |
| 25 | Icelandic                  | 10    | QWERTY letters                                                                  | Ö Ð Æ Þ and ´. Extra < >. AltGr.                                                                                                                                                 | right index                                     |
| 26 | Türkçe F                 | 36    | **F G Ğ I O D R N H P / U İ E A Ü T K M L Y Ş / W J Ö V C Ç Z S B** | Q and X sit at the end of the number row. Modifier keys read "control, option, command".                                                                                              | **Move your left pinkie down to:**        |
| 27 | Türkçe Q                 | 26    | QWERTY letters plus Ğ Ü Ş İ I Ö Ç                                         | Dotted and dotless I keys. Extra < >.                                                                                                                                                 | right index                                     |
| 28 | Hebrew                     | 37    | QWERTY positions, Hebrew letters printed on each key (list below)               | The Latin letter is kept next to the Hebrew letter.                                                                                                                                   | right index                                     |
| 29 | Dvorak                     | 16    | **' , . P Y F G C R L / A O E U I D H T N S / ; Q J K X B M W V Z**       | [ ] move to the number row. / = move to the top row.                                                                                                                                  | **Move your left middle finger down to:** |
| 30 | Colemak                    | 27    | **Q W F P G J L U Y ; / A R S T D H N E I O / Z X C V B K M**             | Semicolon sits where P is on QWERTY.                                                                                                                                                  | **Move your right index finger up to:**   |

**Japanese key labels, in letter-key order:**

- Top row: Q た, W て, E い, R す, T か, Y ん, U な, I に, O ら, P せ
- Home row: A ち, S と, D し, F は, G き, H く, J ま, K の, L り
- Bottom row: Z つ, X さ, C そ, V ひ, B こ, N み, M も

**Hebrew key labels, in letter-key order:**

- Top row: Q /, W ', E ק, R ר, T א, Y ט, U ו, I ן, O ם, P פ
- Home row: A ש, S ד, D ג, F כ, G ע, H י, J ח, K ל, L ך, ; ף
- Bottom row: Z ז, X ס, C ב, V ה, B נ, N מ, M צ, comma ת, period ץ

## 4. Screen formats in a lesson

Chapter 1 ("J, F, and Space") has **11 screens**. I walked the first three. The other formats below were seen in other places and are marked.

| Format          | What it looks like                                                                                                                                                                                                                                                    | Depends on the layout?                                             |
| --------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| Intro video     | A 0:44 video with a "Skip Video" button that is greyed out for the first few seconds. It showed on my first load. On my later visit it went straight to the first key prompt.                                                                                         | No. It is a fixed recording. I did not play it.                    |
| Key prompt      | "Howdy! [finger sentence]" above "Type the [X] key". Pressing the key turns the box green.                                                                                                                                                                            | **Yes.** The finger sentence and the highlighted key change. |
| "You Found It!" | "Remember where that [X] key is, because we're going to practice it now! Press ENTER to continue."                                                                                                                                                                    | Only the letter name.                                              |
| Drill strip     | A row of 8 boxes. The current box is blue and a "Start Typing!" tooltip sits on the first one. A wrong key does not advance and lowers accuracy. A toast reads "The timer has been paused. Resume typing to continue." Live WPM and accuracy show above the keyboard. | Not verified under other layouts.                                  |
| Results card    | "You're doing great!" or "Sweet! Keep it up!". It shows speed in WPM, accuracy, and stars out of 3. Redo and Continue buttons, "Back to Lessons", and a "Lesson Progress" strip ("2/11 Screens Completed").                                                           | No.                                                                |
| Coach screen    | A laptop mascot with a speech bubble and a Continue button.                                                                                                                                                                                                           | **Text is fixed**, so it can be wrong for a layout.          |
| Falling letters | Letters drop down lanes. The coach screen says they are "aligned with their location on the keyboard".                                                                                                                                                                | **Yes, by its own description.** Verified in US only.        |
| Extras          | Ad rail with Report An Ad and Remove Ads. A banner reading "Don't lose your progress! Create a free account…". A Caps Lock warning. Read Aloud, Sounds and Redo in the top bar.                                                                                      | No.                                                                |

### What each walked screen asked for (US layout) [V]

| Screen | Content                                                                                                                                                                         |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1      | Key prompt for **J** (right index finger), then "You Found It!", then a drill of 8 `j` characters. Result: 96 WPM, 100% accuracy, 3/3 stars, +1,000 XP.                 |
| 2      | Key prompt for **F** (left index finger), then "You Found It!", then a 16-character drill: `f f f j` repeated four times. Result with 94% accuracy: 2/3 stars, +700 XP. |
| 3      | Coach screen: "On this screen, type the letters as they fall." Then falling `f` and `j` letters in lanes above their own keys. I did not play it through.                   |

Screens 4 to 11 of this chapter were not walked, so I cannot say whether Space gets its own prompt or what the later drills contain.

## 5. What the site changes for you when you switch layout [V]

| What               | US Standard                                                   | After switching                                                                                                                                                              |
| ------------------ | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| J key prompt       | "Use your right index finger to:"                             | Dvorak: "Move your left middle finger down to:". Colemak: "Move your right index finger up to:". Türkçe F: "Move your left pinkie down to:". All other layouts: unchanged. |
| T key prompt       | "Move your left index finger up and to the right one key to:" | Dvorak: "Move your right middle finger up and to the right one key to:"                                                                                                      |
| On-screen keyboard | QWERTY                                                        | Redrawn for the chosen layout.                                                                                                                                               |
| Highlighted key    | The J key                                                     | The key that produces J on that layout.                                                                                                                                      |
| Hands overlay      | Home position                                                 | Redrawn.                                                                                                                                                                     |

Note on the Colemak prompt [I]: the Colemak J glyph sits on the QWERTY Y position, which is up and one column left of the right index home key. The site says only "up". The phrase drops the "left".

## 6. What does not change, and where that breaks

### 6a. Fixed text, verified wrong under Dvorak [V]

Chapter 6 ("T, S, and L Keys"), screen 1 coach bubble, seen under Dvorak: "Type the T key by reaching your index finger up from the F key." The next screen names the right middle finger, which is correct for Dvorak, but its direction phrase is not. In Dvorak, T is on the home row and F is on the top row.

### 6b. Probably wrong elsewhere [I]

These texts come from US-layout search snippets, not seen under other layouts.

| Chapter             | US text                                                                                      | Why it breaks                                                                                                                                                                                 |
| ------------------- | -------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 4, C G N            | "move your middle finger down from the D key, which it rests on when not typing"             | In Dvorak and Colemak, D is not the left middle finger's home key.                                                                                                                            |
| 9, Period and Comma | "Type the , (comma) key with your right middle finger… bring your finger back to the K key" | Dvorak: comma is on the top row, left side. AZERTY: comma sits where M is on QWERTY, so right index finger, and the period needs Shift. Colemak: K is no longer the home key for that finger. |

### 6c. Direction phrase (verified, cause unknown) [V]

For the T key, the phrase "up and to the right one key" was identical under US and Dvorak. For J, the direction did change ("down" under Dvorak, none under US). I could not tell how the phrase is built. Treat it as unreliable when you rebuild.

### 6d. Chapter structure assumes QWERTY

Chapter titles name keys by Latin letter: "J, F, and Space", "W, X, and ; Keys", "Period and Comma". On Dvorak and Colemak those groups are no longer the home row, the top row and the bottom row.

## 7. Things on the site that look odd

- **Norwegian, Swedish and Finnish** pages list an extra Ü between Y and U in the page text. I did not check visually whether a key is drawn there.
- **Swiss Français** shows number-row symbols (! on 1, ' on 2, ^ on 3, + on 4) that differ from Swiss Deutsch. My understanding is that Swiss German and Swiss French keyboards share the same number row. Check this one by eye before copying it.
- **Chinese**: the parentheses on 9 and 0 look reversed in the page text.
- **ß** displays as "SS" while the keyboard is in Uppercase mode. This is the Uppercase setting being applied to the label.
- **Brazilian Pro** draws a plain US-style grid with an AltGr key, with no Ç.
- Older Typing.com pages found in search had a separate "Dvorak (Part 2)" lesson that tells students to set Dvorak in Account Settings. I did not confirm whether it still exists.

---

# Lesson-change plan (sections 8 to 15)

## 8. The method: define lessons by key position

### 8.1 The position and finger map

This is the same for every layout [S]. "Move" is measured from the finger's home key. It is the rule behind every finger sentence and direction phrase.

| Finger       | Home key (position) | Other positions it reaches           | Move from home                                          |
| ------------ | ------------------- | ------------------------------------ | ------------------------------------------------------- |
| Left pinky   | A                   | Q, Z, extra ISO key left of Z        | Q up; Z down                                            |
| Left ring    | S                   | W, X                                 | W up; X down                                            |
| Left middle  | D                   | E, C                                 | E up; C down                                            |
| Left index   | F                   | R, V, T, G, B                        | R up; V down; T up and right; G right; B down and right |
| Right index  | J                   | U, M, Y, H, N                        | U up; M down; Y up and left; H left; N down and left    |
| Right middle | K                   | I, comma position                    | I up; comma position down                               |
| Right ring   | L                   | O, period position                   | O up; period position down                              |
| Right pinky  | ;                   | P, slash position, ' position, Enter | P up; slash position down; ' position right             |
| Thumbs       | Space               | none                                 | none                                                    |

Position names here are always the **US QWERTY names**, because that is how the existing lesson plan is written. "Position T" means the physical key where US has T, whatever it prints.

### 8.2 Two ways to sequence the lessons

|                                | **Model G: by glyph** (what the site does now)                                  | **Model P: by position** (recommended)                                                        |
| ------------------------------ | ------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| Rule                           | Teach the letters J F, then U R K, and so on in the same letter order on every layout | Teach the same physical keys in the same order on every layout, and print whatever glyph sits there |
| Dvorak chapter 1               | Types J (bottom row, left middle) and F (top row)                                     | Types H and U, which are the home keys under the index fingers                                      |
| Finger and direction text      | Must be recomputed for every layout. The site gets it wrong for T under Dvorak [V].   | Identical on every layout. No per-layout wording.                                                   |
| Coach text with neighbour keys | Breaks (verified, 6a)                                                                 | Correct after swapping the glyph names in                                                           |
| Honours your home-row rule     | No, for Dvorak, Colemak, Türkçe F                                                   | Yes, for all 30                                                                                     |
| Cost                           | Hand-fix of text per layout                                                           | Needs glyph data per layout plus regenerated word drills                                            |
| Weak spot                      | Home row not taught first                                                             | Dvorak and AZERTY chapters can contain punctuation or odd letter sets (section 11)                  |

**Recommendation: Model P.** It is the only model where the lesson text you already have stays correct on every layout. Only the glyph names change. For 24 of the 30 layouts (groups A to C in section 10) it is also nearly a no-op, because their letter positions equal QWERTY apart from the right-pinky slot and the Y/Z swap.

### 8.3 Instruction and direction templates (Model P)

Write each instruction once with placeholders. Here `{g(P)}` means the glyph at position P on the chosen layout, and `{finger(P)}` and `{move(P)}` come from the table in 8.1.

| Where                 | US text today                                                              | Template                                                                                 |
| --------------------- | -------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| Key prompt, home key  | "Use your right index finger to:"                                          | "Use your {finger(P)} finger to:"                                                        |
| Key prompt, reach key | "Move your left index finger up and to the right one key to:"              | "Move your {finger(P)} finger {move(P)} to:"                                             |
| Key to type           | "Type the J key"                                                           | "Type the {name(g(P))} key"                                                              |
| Confirmation          | "Remember where that J key is…"                                           | "Remember where that {name(g(P))} key is…"                                              |
| Ch. 4 coach           | "move your middle finger down from the D key"                              | "…down from the {name(g(D))} key"                                                       |
| Ch. 6 coach           | "Type the T key by reaching your index finger up from the F key."          | "Type the {name(g(T))} key by reaching your index finger up from the {name(g(F))} key."  |
| Ch. 9 coach           | "Type the , (comma) key with your right middle finger… back to the K key" | "Type the {name(g(,))} key with your right middle finger… back to the {name(g(K))} key" |
| Chapter title         | "J, F, and Space"                                                          | "{g(F)}, {g(J)}, and Space" (generated)                                                  |
| Falling-letter lanes  | lanes above the key                                                        | lane above position P                                                                    |

Worked example, **Dvorak**, chapter 1: "Use your right index finger to: Type the H key", then "Use your left index finger to: Type the U key", under the title "U, H, and Space".

Worked example, **Dvorak**, chapter 6: "Type the Y key by reaching your index finger up from the U key." This is correct. The site's current text is not (6a).

`name()` needs a table, since punctuation glyphs need words: `.` period, `,` comma, `;` semicolon, `'` apostrophe, `-` hyphen, `/` slash, `İ` capital dotted I, and so on.

### 8.4 Where Model P cannot be a pure substitution

Four exceptions need hand-written overrides. They are listed in section 11, and the main ones are:

1. **AZERTY chapters 8 and 9**: M and comma trade places and the period needs Shift.
2. **Türkçe Q chapter 3**: the dotted i is not on the I position.
3. **Dvorak chapters 3, 9 and 11**: punctuation lands in "letter" chapters.
4. **Hebrew, Japanese kana**: glyph names are not Latin, and Hebrew runs right to left.

## 9. Position-to-glyph tables

### 9.1 Home row by layout (the eight home keys)

Order: A S D F / J K L ;. The lesson uses positions F and J first.

| Layout                                                                  | Home row                         | Chapter 1 glyphs (F pos, J pos) |
| ----------------------------------------------------------------------- | -------------------------------- | ------------------------------- |
| US, British, Canadian, Brazilian Pro, Japanese (Latin), Chinese (Latin) | A S D F / J K L ;                | F, J                            |
| Layouts with a letter on the ; position (see 9.3)                       | A S D F / J K L then that letter | F, J                            |
| AZERTY                                                                  | Q S D F / J K L M                | F, J                            |
| QWERTZ (German, Swiss, Croatian)                                        | A S D F / J K L then a letter    | F, J                            |
| Türkçe Q                                                              | A S D F / J K L Ş               | F, J                            |
| Dvorak                                                                  | A O E U / H T N S                | U, H                            |
| Colemak                                                                 | A R S T / N E I O                | T, N                            |
| Türkçe F                                                              | U İ E A / K M L Y               | A, K                            |
| Hebrew                                                                  | ש ד ג כ / ח ל ך ף        | כ, ח                          |
| Japanese (kana typing)                                                  | ち と し は / ま の り, then ;   | は, ま                          |

Sources: Dvorak, Colemak, AZERTY, Türkçe F, Hebrew and Japanese letter rows come from the site's own page text [V]. Türkçe F: the site's J prompt is "Move your left pinkie down to:", which puts J at the Z position and confirms the position map [V].

### 9.2 Chapter key sets, layout by layout

This lists the glyph that sits at each chapter position. Positions are in the order of the US chapter title. Layouts not listed here (the "same as US" groups in section 10) use the US letters in every row below.

| Ch | Positions             | Dvorak [S]   | Colemak [S]  | Türkçe F [S] | AZERTY [S]                        | Hebrew [V] |
| -- | --------------------- | ------------ | ------------ | -------------- | --------------------------------- | ---------- |
| 1  | F, J, Space           | U, H         | T, N         | A, K           | F, J                              | כ, ח     |
| 2  | U, R, K               | G, P, T      | L, P, E      | R, I, M        | U, R, K                           | ו, ר, ל |
| 3  | D, E, I               | E, `.`, C  | S, F, U      | E, Ğ, N       | D, E, I                           | ג, ק, ן |
| 4  | C, G, N               | J, I, B      | C, D, K      | V, Ü, Z       | C, G, N                           | ב, ע, מ |
| 6  | T, S, L               | Y, O, N      | G, R, I      | O, İ, L       | T, S, L                           | א, ד, ך |
| 7  | O, B, A               | R, X, A      | Y, B, A      | H, Ç, U       | O, B, **Q**                 | ם, נ, ש |
| 8  | V, H, M               | K, D, M      | V, H, M      | C, T, S        | V, H, **`,`**             | ה, י, צ |
| 9  | period pos, comma pos | V, W         | `.`, `,` | `.`, B       | **`:`, `;`** (override) | ץ, ת     |
| 11 | W, X, ; pos           | `,`, Q, S  | W, X, O      | G, Ö, Y       | **Z**, X, **M**       | ', ס, ף  |
| 12 | Q, Y, P               | `'`, F, L  | Q, J, `;`  | F, D, P        | **A**, Y, P                 | /, ט, פ  |
| 13 | Z, Enter              | `;`, Enter | Z, Enter     | J, Enter       | **W**, Enter                | ז, Enter  |

Checks: the Dvorak and Colemak letter rows match the page text [V]. The Dvorak J prompt ("left middle finger down") matches J at position C [V and S]. Türkçe F: the J-at-Z position is verified by the site prompt, the rest of the grid is the standard Turkish F layout [S].

**QWERTZ** (German, Swiss Deutsch, Swiss Français, Croatian): only two rows change. Chapter 12 becomes "Q, Z, and P" (position Y holds Z) and chapter 13 becomes "Y and Enter" (position Z holds Y) [V for the swap].

**Türkçe Q** [S]: letters sit where QWERTY has them, except that position I holds the dotless ı. The dotted i is on the key right of Ş (the apostrophe position, right pinky). Chapter 3 therefore teaches D, E and ı. Decide whether "I" in the title means ı or i (see section 11).

**Japanese and Chinese** keep the Latin letters in the same positions [V]. Hiragana is printed beside each key [V].

### 9.3 Right-side slots, all 30 layouts

These are the positions that differ even on QWERTY-letter layouts. They drive chapters 9, 11 and 13 and the whole punctuation chapter set. "End of home row" lists extra keys after the `;` position.

| #  | Layout           | `;` position (right pinky home) | End of home row | `/` position | `,` position | `.` position | Extra keys                 |
| -- | ---------------- | --------------------------------- | --------------- | -------------- | -------------- | -------------- | -------------------------- |
| 1  | US               | ;                                 | '               | /              | ,              | .              | none                       |
| 2  | British (PC)     | ;                                 | ' then # ~      | /              | ,              | .              | ISO extra key \| left of Z |
| 3  | British          | ;                                 | '               | /              | ,              | .              | £ on 3                    |
| 4  | Canadian English | ;                                 | '               | /              | ,              | .              | none                       |
| 5  | Canadienne       | ; [I]                             | È              | É             | ,              | .              | none noted                 |
| 6  | Español LatAm   | **Ñ**                      | accents         | -              | ,              | .              | < >                        |
| 7  | Español ISO     | **Ñ**                      | ´ then Ç      | -              | ,              | .              | < >                        |
| 8  | AZERTY           | **M**                       | ù then *       | !              | ;              | :              | < >                        |
| 9  | Italiano         | **Ò**                      | À then Ù      | -              | ,              | .              | < >                        |
| 10 | Português PT    | **Ç**                      | º then ~       | -              | ,              | .              | < >                        |
| 11 | Brazil ABNT2     | **Ç**                      | ~ then ]        | ; [I]          | ,              | .              | extra `/ ?` key          |
| 12 | Brazil ABNT      | **Ç**                      | ~ then ]        | ; [I]          | ,              | .              | none                       |
| 13 | Brazilian Pro    | ;                                 | '               | /              | ,              | .              | AltGr                      |
| 14 | Norwegian        | **Ø**                      | Æ              | -              | ,              | .              | < >                        |
| 15 | Dansk            | **Æ**                      | Ø              | -              | ,              | .              | < >                        |
| 16 | Swedish          | **Ö**                      | Ä              | -              | ,              | .              | < >                        |
| 17 | Finnish          | **Ö**                      | Ä              | -              | ,              | .              | < >                        |
| 18 | Deutsch          | **Ö**                      | Ä then #       | -              | ,              | .              | < >                        |
| 19 | Swiss Deutsch    | **Ö**                      | Ä then $       | -              | ,              | .              | < >                        |
| 20 | Swiss Français  | **É** [I]                  | À [I] then $   | -              | ,              | .              | < >                        |
| 21 | Japanese         | ;                                 | '               | /              | ,              | .              | none                       |
| 22 | Chinese          | ;                                 | '               | /              | ,              | .              | none                       |
| 23 | Croatian         | **Č**                      | Ć then Ž      | -              | ,              | .              | < >                        |
| 24 | Estonian         | **Ö**                      | Ä then '       | -              | ,              | .              | < >                        |
| 25 | Icelandic        | **Æ**                      | ´              | **Þ**   | ,              | .              | < >                        |
| 26 | Türkçe F       | **Y**                       | Ş              | `,`          | **B**    | `.`          | < >                        |
| 27 | Türkçe Q       | **Ş**                      | İ then `,`   | `.`          | **Ö**   | **Ç**   | < >                        |
| 28 | Hebrew           | ף                                | `,`           | `.` [I]      | ת             | ץ             | none                       |
| 29 | Dvorak           | **S**                       | `-`           | **Z**    | **W**    | **V**    | none                       |
| 30 | Colemak          | **O**                       | '               | /              | ,              | .              | none                       |

Notes:

- Bold means "different from US". Rows 6 to 20, 23 to 25 are [S] for glyphs and [V] for the extra keys named in section 3.
- AZERTY: comma is the unshifted key at position M (right index). The period is **Shift + the key at the comma position** (right middle) [S]. The doc earlier said "the period needs Shift" and that part is [V]. The exact position is [S].
- Brazil ABNT2/ABNT: the semicolon is on its own bottom-row key, as stated in the original capture [V], so `;` is not on the home row there.
- The Türkçe Q row [S] should be checked on screen. It is the one I am least sure of.

## 10. Change catalog by group

Every one of the 30 layouts falls into exactly one group.

| Group                                                 | Layouts                                                                                                      | Count    |
| ----------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | -------- |
| **A: no letter change**                         | 1 US, 2 British PC, 3 British, 4 Canadian English, 13 Brazilian Pro, 21 Japanese (Latin), 22 Chinese (Latin) | 7        |
| **B: letters QWERTY, right-pinky slot differs** | 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 17, 24, 25                                                               | 13       |
| **C: QWERTZ**                                   | 18, 19, 20, 23                                                                                               | 4        |
| **D: AZERTY**                                   | 8                                                                                                            | 1        |
| **E: Türkçe Q**                               | 27                                                                                                           | 1        |
| **F: non-QWERTY letters**                       | 26 Türkçe F, 29 Dvorak, 30 Colemak                                                                         | 3        |
| **G: script overlay**                           | 28 Hebrew (full), 21 Japanese kana mode                                                                      | 1 + mode |

### Group A: nothing to rewrite in the letter chapters

- Lesson text: identical.
- Instructions and directions: identical.
- Only difference: punctuation and symbol positions in Learn the Keys 2 (section 13), and the second extra key on British PC.
- British PC: the extra `#` key is a right-pinky reach at the end of the home row, next to Enter. It only matters for the Enter chapter and Learn the Keys 2 symbols.

### Group B: change the ; slot and add an accented-letter lesson

- Letter chapters 1 to 8 and 12 stay the same. Only the right-pinky slot changes.
- **Chapter 11 ("W, X, and ;")**: the third key is the letter in the table above (Ñ, Ò, Ç, Ø, Æ, Ö, Č and so on), not a semicolon. Retitle chapter 11 to "{W}, {X}, and {glyph at ; position}".
  - Spanish ISO and Italian: the semicolon is Shift + comma [V from the doc].
  - ABNT/ABNT2: semicolon is on its own bottom-row key [V].
  - Canadienne: `;` is kept [I].
- **Chapter 13 ("Z and Enter")**: Enter is still the right pinky. On ISO the Enter key is taller and there is an extra key between `'` and Enter. Add one sentence about it [S].
- **Chapter 9**: the comma and period positions match US [S], so no change.
- **Add** an "Extra letters" chapter (section 14) for the accented letters on the home and top rows.
- **Add** an AltGr mini-lesson where AltGr is needed for common symbols.
- Dead keys (Spanish ´ and ¨, Portuguese ~ ^ ` ´, Canadienne ¨ and ^, Brazilian ABNT accents) need their own short lesson: press the accent key, then the letter [S].

### Group C: QWERTZ

- Chapter 12 title: "Q, Z, and P". Position Y holds Z, which is still a right-index reach.
- Chapter 13 title: "Y and Enter". Position Z holds Y, which is still a left-pinky key.
- Chapter 11 and 13: same right-pinky slot rules as Group B (Ö, Ä, Ü and so on).
- Swiss Deutsch and Swiss Français have no ß [S]. German does, and the site shows it as "SS" in Uppercase mode [V].
- Croatian adds Č Ć Ž Š Đ in the right-pinky slots.

### Group D: AZERTY (hand-written overrides needed)

- Chapter 1 to 6: unchanged.
- **Chapter 7 ("O, B, and A")**: position A holds Q. Title becomes "O, B, and Q".
- **Chapter 8 ("V, H, and M")**: position M holds the comma. Pure substitution teaches comma here, and M moves to the right-pinky home slot.
- **Chapter 9 ("Period and Comma")**: pure substitution teaches `:` and `;`, which is not the point. Override: teach the comma (position M, right index) in chapter 8, and teach the period as **Shift + position comma** in a short Shift lesson.
- **Chapter 11**: W-position holds Z, ;-position holds M.
- **Chapter 12**: Q-position holds A. Title: "A, Y, and P".
- **Chapter 13**: Z-position holds W.
- Digits need Shift [V from the doc]. Learn the Keys 2 "Numbers Letters Numbers" must teach Shift + digit [I].

### Group E: Türkçe Q

- Chapter 3 ("D, E, and I"): position I holds dotless ı [S]. Pick one of two choices:
  - Teach ı at position I and add the dotted i later at the right-pinky `'` position. This keeps the position rule.
  - Teach the dotted i first. This breaks the position rule.
    My opinion: keep the position rule.
- Chapter 9: positions hold Ö (comma position) and Ç (period position), and `.` sits at the slash position [S, verify].
- Chapter 11: Ş at the `;` position [S]. Ğ and Ü sit right of P and fall in no chapter slot, so they go in the extra-letters chapter.

### Group F: Dvorak, Colemak, Türkçe F

- Fixed finger and direction text: unchanged under Model P.
- Chapter titles: generated.
- **Chapter drills**: single-glyph drills (jjjj, fffj) become the new glyph (hhhh, uuuh). Word drills must be regenerated from the glyphs learned so far.
- **Chapter 5, 10, 14**: review content must be regenerated.
- Dvorak: four chapters contain punctuation. Chapter 3 teaches `.`, chapter 11 teaches `,`, chapter 12 teaches `'` and chapter 13 teaches `;`. Chapter 9 teaches V and W. So "Period and Comma" is not a punctuation chapter any more.
- Colemak: closest to QWERTY. 15 of the 26 letter positions change glyph, and the P position holds `;`, so chapter 12 teaches `;`. Q, W, X, Z, C, V, B, M, H, A and the comma and period positions keep their glyphs, so chapters 8 and 13 are unchanged in content.
- Türkçe F: almost every position changes.

### Group G: Hebrew and Japanese kana

- Hebrew: glyph names are Hebrew letters. Text runs right to left. Drill strips and the typing result need a right-to-left mode. The Latin letter stays printed on each key [V].
- Final forms (ך ם ן ף ץ) are on their own keys [V].
- Japanese: two input modes exist. Latin letters (romaji) leave every chapter as US [V]. Kana typing uses the printed hiragana, so glyphs change as for Hebrew. Which mode the site expects was not checked.
- Chinese: letters are Latin (pinyin). Only punctuation changes [V].

## 11. Per-chapter impact matrix (Learn the Keys 1)

Cell key: **same** = text and drills identical to the US plan. **rename** = chapter title or glyph names change only. **override** = hand-written text. **regen** = word drills regenerated.

| Ch | Title            | A (7) | B (13)                   | C QWERTZ (4)                | D AZERTY                      | E Türkçe Q            | F Dvorak / Colemak / Türkçe F        | G Hebrew       |
| -- | ---------------- | ----- | ------------------------ | --------------------------- | ----------------------------- | ----------------------- | -------------------------------------- | -------------- |
| 1  | J, F, Space      | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 2  | U, R, K          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 3  | D, E, I          | same  | same                     | same                        | same                          | **override** (ı) | rename + regen (Dvorak includes `.`) | rename + regen |
| 4  | C, G, N          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 5  | Review 1         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 6  | T, S, L          | same  | same                     | same                        | same                          | same                    | rename + regen                         | rename + regen |
| 7  | O, B, A          | same  | same                     | same                        | rename (Q)                    | same                    | rename + regen                         | rename + regen |
| 8  | V, H, M          | same  | same                     | same                        | **override** (M, comma) | same                    | rename + regen                         | rename + regen |
| 9  | Period and Comma | same  | same                     | same                        | **override**            | **override**      | rename + regen (Dvorak: V, W)          | rename + regen |
| 10 | Review 2         | same  | same                     | same                        | same                          | same                    | regen                                  | regen          |
| 11 | W, X, ;          | same  | rename (letter on `;`) | rename                      | rename (Z, M)                 | rename                  | rename + regen                         | rename + regen |
| 12 | Q, Y, P          | same  | same                     | rename (Z)                  | rename (A)                    | same                    | rename + regen                         | rename + regen |
| 13 | Z, Enter         | same  | note on ISO Enter        | rename (Y) + ISO Enter note | rename (W)                    | ISO Enter note          | rename + regen                         | rename + regen |
| 14 | Wrap-up          | same  | add extra letters        | add extra letters           | add shift digits              | add Turkish letters     | regen                                  | regen          |
| 15 | Assessment 1     | same  | language text            | language text               | language text                 | language text           | regen                                  | regen          |

Group A is 7 layouts with **zero** chapter changes. Group B is 13 layouts with changes in chapters 11, 13, 14 and 15 plus an extra-letters chapter.

## 12. Counting the work

| Work item                                                    | Layouts affected                                                                                             | Effort                                                                                |
| ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------- |
| Glyph table (position → glyph, shift, AltGr) for 30 layouts | 30                                                                                                           | One data file. Roughly 40 keys per layout.                                            |
| Chapter title generation                                     | 30                                                                                                           | One template.                                                                         |
| Instruction and direction text                               | 30                                                                                                           | **One template set**, no per-layout copy. This is the main saving from Model P. |
| Word drills regenerated                                      | 3 non-QWERTY (Dvorak, Colemak, Türkçe F) plus Hebrew                                                       | Needs a word list per language and a generator that only uses learned glyphs.         |
| Hand-written overrides                                       | AZERTY (3 chapters), Türkçe Q (2), Dvorak (3 notes)                                                        | About 8 text blocks.                                                                  |
| New short lessons                                            | AltGr (18 layouts), dead keys (about 6), ISO extra key (all ISO layouts), accented-letter chapter (about 18) | Section 14.                                                                           |

AltGr is drawn on layouts 6 to 20 and 23 to 25, which is 18 layouts and includes Brazilian Pro [V from section 3].

## 13. Learn the Keys 2: what changes per chapter

I only know the chapter names for this course [from the earlier pass]. Everything below is [I] unless marked.

| Chapter                                           | What changes per layout                                                                                                                                                                                                          |
| ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Shift Key and Capitalization                      | Shift fingers are the same: the opposite hand's pinky. ISO left Shift is shorter, so the reach differs slightly. Capitals of Ñ, Ç, É and so on. Türkçe: İ and I are different capitals. ß shows as "SS" in uppercase [V]. |
| Basic Punctuation                                 | Positions of `. , ? ! ' " ; :` differ. See the table below. AZERTY: `?` and `.` need Shift. Dvorak: `?` is Shift + the key at the `[` position.                                                                        |
| Intermediate Punctuation                          | Hyphen, slash, brackets, parentheses move. Chinese punctuation is full-width and different [V].                                                                                                                                  |
| Numbers Letters Numbers                           | Digits sit in the same positions for 29 layouts. **AZERTY digits need Shift** [V]. Dvorak and Colemak keep digits in the same order [S].                                                                                   |
| Advanced Symbols (18 screens)                     | The biggest change: `@ # $ % ^ & * ( ) _ + = { } [ ] \                                                                                                                                                                           |
| Job Application Prep                              | The `@` in email addresses needs AltGr on many layouts. Phone and date formats, accented names, currency and address formats are local.                                                                                        |
| Just for Fun                                      | Text language.                                                                                                                                                                                                                   |
| Final Review, Personalized Practice, Assessment 2 | Regenerate from the glyph set and the language.                                                                                                                                                                                  |

Where the `@` sits [S, check on screen]:

| Layout                                                        | How to type @             |
| ------------------------------------------------------------- | ------------------------- |
| US, Canadian English, Brazil ABNT2                            | Shift + 2                 |
| British PC                                                    | Shift + the `'` key [V] |
| AZERTY                                                        | AltGr + 0                 |
| German                                                        | AltGr + Q                 |
| Spanish (ISO and LatAm), Portuguese PT, Nordic (4), Swiss (2) | AltGr + 2                 |
| Italiano                                                      | AltGr + Ò                |

Every other layout needs a look at the drawn keyboard.

## 14. Language and extra characters

Layout and language are different things. A US keyboard can type Spanish and a Spanish keyboard can type English. I did not check whether the site's drill words change language per layout. The site's 14-language picker (section 2) only chooses a layout.

My suggestion: give each lesson set a **layout** and a **text language**, and default the language from the layout.

| Layout group                                   | Default drill language  | Extra characters to teach                       |
| ---------------------------------------------- | ----------------------- | ----------------------------------------------- |
| US, British, Canadian English, Dvorak, Colemak | English                 | none                                            |
| Canadienne                                     | French (Canada)         | É È À Ç Ù, ^ and ¨ dead keys              |
| Español (2)                                   | Spanish                 | Ñ, ¿ ¡, accent dead key, Ç in ISO           |
| Français AZERTY                               | French                  | É È À Ù Ç direct; ^ and ¨ dead keys       |
| Italiano                                       | Italian                 | À È É Ì Ò Ù direct                        |
| Português PT, ABNT, ABNT2                     | Portuguese              | Ç, Ã Õ via ~ dead key, accents via dead keys |
| Brazilian Pro                                  | Portuguese (Brazil) [I] | AltGr, accents (no Ç key drawn [V])            |
| Norwegian, Dansk                               | Norwegian, Danish       | Å Æ Ø                                        |
| Swedish, Finnish                               | Swedish, Finnish        | Å Ä Ö                                        |
| Deutsch                                        | German                  | Ä Ö Ü ß                                     |
| Swiss Deutsch, Swiss Français                 | German or French        | Ä Ö Ü É È À, no ß [S]                    |
| Croatian                                       | Croatian                | Č Ć Š Ž Đ                                  |
| Estonian                                       | Estonian                | Õ Ä Ö Ü, Š Ž via AltGr [S]                |
| Icelandic                                      | Icelandic               | Þ Ð Æ Ö, accented vowels                    |
| Türkçe F, Türkçe Q                         | Turkish                 | Ğ Ü Ş İ ı Ö Ç                            |
| Hebrew                                         | Hebrew                  | Right-to-left text, final-form letters          |
| Japanese                                       | Japanese                | Hiragana (kana mode) or romaji conversion       |
| Chinese                                        | Chinese (pinyin)        | Pinyin entry; needs an input method             |

Japanese and Chinese raise an extra problem: a typing test measures characters entered, but pinyin and romaji produce different text from what was typed. Decide how to count speed.

## 15. Extra lessons to add

| New lesson                                      | Needed on                                                 | Notes                                                                                    |
| ----------------------------------------------- | --------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| ISO extra keys (left of Z, and end of home row) | Every ISO layout                                          | The left-pinky key left of Z and the right-pinky key before Enter [S].                   |
| AltGr                                           | 18 layouts [V]                                            | Press with the right thumb along with the key [S].                                       |
| Dead keys                                       | Español, Português, Canadienne, AZERTY, some Nordic [S] | Accent key first, then letter.                                                           |
| Accented letters chapter                        | Group B, C, AZERTY, Turkish                               | Teach home-row and top-row accented letters like any other key, using the position rule. |
| Shift + digits                                  | AZERTY                                                    | [V]                                                                                      |
| Right-to-left drills                            | Hebrew                                                    | The drill strip direction, caret direction and results.                                  |
| Kana or IME entry                               | Japanese, Chinese                                         | Out of scope until you decide how to score.                                              |

## 16. Build checklist and data shape

1. **Store each layout as data**: for every physical key position, the base glyph, the shifted glyph, the AltGr glyph and the finger.
2. **Store the chapter plan as positions**, not letters. Example: `{ch: 1, slots: ["F","J","Space"]}`.
3. **Generate every finger sentence** from the position table in 8.1. Do not write "index finger" in any coach bubble.
4. **Generate direction phrases** from the row and column vector in 8.1. Keep the observed wording: "Use your X finger to:" for home keys, "Move your X finger {direction} to:" for reach keys.
5. **Use placeholders in all coach text**: `{g(F)}`, `{g(D)}`, `{g(K)}`, with a `name()` table for punctuation.
6. **Apply the override list** from section 10: AZERTY chapters 7 to 9, 11 to 13; Türkçe Q chapter 3 and 9; Dvorak chapter notes.
7. **Regenerate word drills** from the glyphs learned so far, per language.
8. **Position the falling-letter lanes** from the layout's key columns.
9. **Add the new lessons** in section 15 where the layout needs them.
10. **Check rendering** of each layout visually. Punctuation placement in section 9.3 is the weakest data.

Example data, Dvorak, positions F and J:

```
{ "layout": "dvorak",
  "keys": { "F": {"base": "u", "shift": "U", "finger": "L-index", "home": true},
            "J": {"base": "h", "shift": "H", "finger": "R-index", "home": true} },
  "chapters": [ {"ch": 1, "slots": ["F", "J", "Space"]} ] }
```

## 17. What I did and did not check

**Checked on the live site [V]:**

- The dropdown, with all 30 layouts and their values.
- The first J prompt and the key grid for all 30 layouts.
- The T prompt under US and under Dvorak.
- The chapter 6 coach screen under Dvorak.
- Chapter 1 screens 1 to 3 on US.
- The settings dialog and the English "Need help deciding?" path.

**Worked out by logic, not seen on screen [S] and [I]:**

- Everything in sections 8 to 16. The finger map and glyph positions come from how these layouts are normally built.
- The tables in 9.2 and 9.3 for Dvorak, Colemak, Türkçe F, Türkçe Q, Hebrew punctuation, Swiss Français, Canadienne and the Brazilian bottom row.
- The "@" table in section 13.

**Not checked:**

- Chapter 1 screens 4 to 11.
- Chapters 2 to 13 and everything in Learn the Keys 2.
- Whether any drill beyond chapter 1 screen 2 is layout-dependent, or whether drill words change language per layout.
- Coach text under any layout other than Dvorak.
- The logged-in Account Settings page.
- Non-English "Need help deciding?" paths.

Sources:

- [Change Your Keyboard Settings (Student)](https://support.typing.com/en/articles/9048065)
- [How to Set/Change the Class Keyboard Layout (Teacher)](https://support.typing.com/en/articles/9051649)
- [Typing.com blog on Dvorak](https://www.typing.com/blog/dvorak-keyboard/)
- [Keyboarding Curriculum, Typing.com](https://www.typing.com/en-gb/curriculum/keyboarding)
