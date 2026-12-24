# FlowType --- Personalization Algorithm

## Overview

FlowType's personalization algorithm analyses a user's typing
performance and selects additional practice based on the characters and
character combinations they find difficult.

The goal is to make practice responsive to actual typing behaviour
rather than repeatedly giving every user the same material.

The algorithm is designed to run locally in C++. It does not require an
online service or a language model.

This document describes the proposed tracking and adaptation process.
Exact scoring weights, thresholds, and mastery rules remain to be
determined through implementation and testing.

## 1. What the algorithm tracks

The algorithm should track performance at several levels.

### 1.1 Individual characters

For each target character, record:

-   Number of times the character was presented.
-   Number of correct attempts.
-   Number of incorrect attempts.
-   What character was typed instead, when applicable.
-   Time taken to type it, if timing can be measured consistently.
-   The lesson, chapter, or practice session in which it appeared.

For example, if the target is `a` and the user repeatedly types `s`,
FlowType should record that substitution rather than only increasing a
general error counter.

### 1.2 Character combinations

Individual characters do not tell the whole story. A user may type `t`
and `h` correctly on their own but struggle when typing `th` together.

Track useful sequences such as:

-   Bigrams: `th`, `er`, `sh`.
-   Trigrams: `ing`, `the`, `ion`.
-   Other combinations relevant to the current lesson or observed
    mistakes.

For each combination, record how often it was attempted and how often it
was mistyped. Combination tracking should use a consistent rule for
associating an error with a sequence, especially when the user inserts,
deletes, or replaces characters.

### 1.3 Session and curriculum context

Keep the context in which each observation occurred:

-   Lesson and chapter.
-   Practice mode or curriculum mode.
-   Target text and typed text, or the relevant per-character events.
-   Session timestamp and duration.
-   Overall accuracy and WPM.

This makes it possible to distinguish a weakness in a newly introduced
chapter from a recurring difficulty across different practice sessions.

## 2. Recording a typing attempt

For each target character, the typing engine should compare the user's
input with the expected character and record the result.

A simplified event might contain:

``` text
target_character: 'a'
typed_character:  's'
correct:          false
lesson:           2
chapter:          4
session_id:       ...
```

The exact event structure is an implementation decision. The important
requirement is to preserve enough information to update character and
sequence statistics reliably.

### Corrections and backspaces

Decide explicitly how corrected mistakes are counted.

A useful distinction is:

-   **Raw mistake:** the user initially typed the wrong character.
-   **Final outcome:** the user corrected the mistake and completed the
    target correctly.

A correction should not erase the fact that an error occurred. At the
same time, the system should not treat a corrected character as
identical to an uncorrected error in every metric.

Keep these measures separate if needed, so the algorithm can evaluate
both accuracy and correction behaviour.

## 3. Updating performance statistics

For each character or combination, maintain counts such as:

``` text
attempts
errors
correct_attempts
substitution_counts
last_seen
recent_error_rate
smoothed_error_rate
```

A basic observed error rate is:

\[ errorRate = `\frac{errors}{attempts}`{=tex} \]

Do not rely on this value alone. A character attempted twice with one
error should not automatically outrank a character attempted hundreds of
times with a persistent error rate.

Use a minimum-observation rule or a confidence adjustment when comparing
targets with very different sample sizes.

## 4. Exponential Moving Average (EMA)

Typing ability changes over time. A user may initially struggle with a
character and later improve, so old mistakes should gradually become
less influential.

An Exponential Moving Average can smooth the error rate:

\[ EMA_t = `\alpha `{=tex}x_t + (1-`\alpha`{=tex})EMA\_{t-1} \]

Where:

-   (x_t) is the latest observed error rate for the target.
-   (EMA\_{t-1}) is its previous smoothed error rate.
-   (`\alpha`{=tex}) controls how much influence recent performance has.

A higher alpha reacts more quickly to recent sessions. A lower alpha
produces a steadier score.

EMA is a candidate technique; its update frequency and alpha value
should be tested rather than assumed.

## 5. Calculating weakness priority

The algorithm needs a way to decide what the user should practise next.

Assign each character and combination a weakness priority based on
relevant evidence, potentially including:

1.  Smoothed error rate.
2.  Number of observations and confidence in the estimate.
3.  How recently errors occurred.
4.  Whether performance is improving or getting worse.
5.  Typing time, if reliable timing data is available.

The result is a score that can be used to rank practice targets.

For example, the following is illustrative only:

  Target     Smoothed error rate Priority
  -------- --------------------- ----------
  `th`                       18% High
  `er`                       12% Medium
  `ing`                       5% Low

The actual priority must account for observation count and other
factors; the table does not define the final scoring formula.

## 6. Selecting practice targets

Once weakness priorities have been calculated, use weighted sampling to
select targets.

The general idea is:

-   High-priority weaknesses should appear more often.
-   Lower-priority targets should still receive occasional review.
-   The same target should not dominate every exercise.
-   Targets with insufficient observations should receive appropriate
    exploration or practice rather than being treated as definitely
    mastered.

This creates a balance between practising known weaknesses and checking
whether other skills need attention.

## 7. Finding words and generating exercises

After selecting targets, FlowType needs suitable material for practice.

### 7.1 Local dictionary

Maintain a local word list. Search for words containing the selected
characters or combinations.

For example, if `th` is a priority, candidate words might include:

``` text
think
three
there
another
through
```

Filter candidates based on difficulty, length, familiarity, and the
current lesson's allowed keys.

### 7.2 Local sentences and text corpus

A local collection of sentences or paragraphs can provide more natural
practice than isolated words.

The algorithm can score existing text based on:

-   How frequently it contains selected targets.
-   Whether it uses characters already introduced in the curriculum.
-   Text length and difficulty.
-   Whether the user has practised it recently.

Select suitable passages instead of repeatedly showing the same
sentences.

### 7.3 N-grams and Markov chains

N-gram statistics or Markov chains may be explored to assemble new
sequences from patterns in a local text corpus.

They can help create variation, but unconstrained generation may produce
unnatural text. Generated material should be checked for readability and
suitability.

For an initial implementation, filtering a local dictionary and
selecting existing sentences may be simpler and more reliable.

## 8. The complete feedback loop

The algorithm should work continuously:

``` text
        User completes a typing session
                     |
                     v
          Capture character-level events
                     |
                     v
       Update character and combination counts
                     |
                     v
          Update smoothed error rates
                     |
                     v
           Calculate weakness priorities
                     |
                     v
          Select targets using weighted
                    sampling
                     |
                     v
       Find suitable words and text passages
                     |
                     v
          Create a personalized exercise
                     |
                     v
             User types the exercise
                     |
                     v
       Record results and repeat the cycle
```

Each new session provides more evidence, allowing practice selection to
adapt over time.

## 9. How it works with FlowType's lessons

FlowType already has 10 lessons, each with approximately 15--17
chapters.

The personalization algorithm should complement this curriculum, not
replace it.

-   Continue tracking mistakes during every lesson and chapter.
-   Associate each observation with its lesson and chapter.
-   Use chapter performance to identify which introduced keys need
    reinforcement.
-   Use general practice sessions to identify weaknesses across a wider
    range of text.
-   Generate additional practice that respects the user's current
    curriculum level.
-   Keep the normal lesson progression intact while offering targeted
    practice alongside it.

A user should not be forced to practise characters that have not yet
been introduced, unless they explicitly choose an advanced practice
mode.

## 10. Measuring improvement

After a personalized exercise, compare the user's new performance with
their previous performance on the selected targets.

Useful measurements include:

-   Error rate for the targeted characters.
-   Error rate for the targeted combinations.
-   Corrected versus uncorrected mistakes.
-   Typing speed and overall accuracy.
-   Whether improvement persists across later sessions.

Do not mark a target as mastered after one successful exercise. Require
sufficient observations across multiple attempts or sessions before
reducing its priority substantially.

The mastery threshold and required evidence remain to be defined.

## 11. Proposed implementation order

A sensible development sequence is:

1.  Define the per-character typing event and correction rules.
2.  Implement character-level attempt and error tracking.
3.  Add lesson, chapter, and session context.
4.  Add character-combination tracking.
5.  Implement basic error rates and observation counts.
6.  Add EMA smoothing.
7.  Design and test the weakness-priority formula.
8.  Implement weighted target selection.
9.  Add local dictionary filtering.
10. Add sentence or passage selection from a local corpus.
11. Evaluate improvement and tune the algorithm.
12. Explore N-gram or Markov-based generation if it provides a clear
    benefit.

Keep this logic in a separate C++ personalization module so it can be
tested independently of the Qt interface.

## 12. How FlowType implements it

This section records what was built from the plan above, the values
chosen, and how they were checked. The code is in
`cpp/include/domain/SkillModel.h`, `cpp/include/application/SkillAssessor.h`,
`cpp/include/application/ExerciseGenerator.h` and
`cpp/include/application/KeySet.h`.

### What is recorded

For every position in a passage, `Attempt` keeps whether the first
keystroke there was right and how long the learner paused before it.
Pauses over 3 seconds are not timed. A correction does not erase the
slip: the position counts as an error, and also as corrected when the
final character is right.

After each passage or lesson screen, `SkillModel` updates three kinds
of target: keys, letter pairs and letter triples. A pair or triple is
counted only when the letters before it were typed cleanly, so one slip
is not charged to the next pair as well.

Each target keeps two decayed counts of presses and errors. Decay is
per press of that target: the recent count halves every 45 presses, the
long-term count every 200. It also keeps a decayed average pause,
lifetime totals, its count of clean sessions in a row, and the session
it was last seen in. The model keeps at most 600 targets: every key,
then the runs with the most evidence. It is saved in the profile's
`"skills"` section, one line of numbers per target, about 30 KB when
full.

### Weakness priority

A target's error rate is shrunk toward a baseline by 20 pretend presses
at the baseline rate. The baseline for a key is the learner's average.
For a pair it is the last key in every other context; for a triple, the
last pair in every other context. So a run is charged only with the
errors it adds beyond its last key. When little has been seen of that
key elsewhere, "elsewhere" is assumed to be like the key overall (5
pretend presses). This way a key weak everywhere does not make each of
its pairs look weak too.

When a pair is credibly weak, its errors are taken out of its last
key: "h" may be fine on its own and "th" hard.

```
excess   = shrunk error rate - baseline
priority = max(0, excess - caution) + uncertainty + 0.12 * max(0, ln slowness)
```

- **Uncertainty:** 0.5 standard errors, for keys only. A key with
  little evidence is worth checking.
- **Caution:** 0.25 standard errors, for runs only. With hundreds of
  runs, some always look bad by luck, so a run also needs at least 5
  presses before it is ranked.
- **Slowness:** the target's shrunk average pause divided by the
  baseline pause (the typical key's, or the last key's for a run).
- **Staleness:** evidence not refreshed for 20 sessions counts half,
  so old targets come back for review.

### Verdicts and mastery

The explanation the learner sees uses these verdicts:

- **Weak:** excess of at least 2 points, and at least 2.5 standard
  errors.
- **Slow:** a pause at least 1.25 times the baseline, over at least 10
  timed presses.
- **Tentative:** signs below these bars are shown as "you may be ...;
  this drill checks", never as findings.

A practice drill explains its focus targets above the passage
(`PracticeCoach`). Each target has a chip with the number behind it
("k · missed 29%", "p · 2.6× pause"), the clearest weakness first. Under
the chips, one target at a time, are the finding ("missed 29% of the
time · you average 5%") and a tip on how to work on it. Tips come from
the keyboard layout and the learner's most common wrong key:

- the finger to use;
- whether the slip lands on a neighbour, on the same finger's other
  row, or on the twin key of the other hand;
- whether a letter run stays on one finger, stays on one hand, or
  switches hands.

A slip on a focus key during the drill brings up that key's tip. When
the drill ends, each chip shows before and now ("29% → 5%"), and its
card gives the counts. A lesson screen's text column is narrow, so it
gets one sentence instead: the focus and the strongest finding behind
it.

A target is **mastered** when it is not slow and has at least 20
presses, 3 clean sessions in a row (under 5% errors each), and an error
rate under 8% including its uncertainty. A mastered target keeps a
quarter of its priority, so it is still reviewed now and then.

### Choosing focus and writing the passage

Three focus targets are drawn by priority, without repeats, from the top
nine. The strongest weakness is nearly always drawn, and the rest of
the pool still gets occasional practice.

The passage is about 70% focus words and 30% review words. Words come
from a built-in list of about 1,100 common English words, with common
words weighted more. Only keys the learner has been taught are used:
the lesson's keys in a lesson, and the learned and already-typed keys in
practice (any key before the first lesson is finished).

- Within the focus words, each target's share follows its priority,
  but is never under 40% of the strongest target's.
- No word is repeated within 4 words, and no word is used more than 3
  times in a passage.
- When too few words carry a focus, short made-up patterns fill in
  ("jfj", or the run with a letter on either side). Patterns that
  would spell something rude are drawn again.
- Digits are practised as numbers.
- A passage is never longer than asked, full stops included.
- Punctuation in focus follows a word.
- Once the full stop is taught the passage forms sentences, with
  capitals once shift is taught.

N-gram and Markov generation were not needed: real words cover the
focus, and patterns fill the gaps.

### How it was checked

`tests/application/PersonalizationSimulationTest.cpp` is the outside
judge. Simulated typists with weaknesses planted on purpose type real
passages through the real `Attempt`, keystroke by keystroke. The runs
are seeded and give the same numbers on every platform. The results
for 200 learners each (the slow-key and lesson-keys rows: 60):

| Check | Result |
|---|---|
| Two planted weak keys both in the top 3 after 4 ordinary sessions | 83% (an oracle with every lifetime count: 88.5%); in the focus pool 94% |
| A planted weak pair in the top 3 | 82.5%; above its own last key 88.5% |
| A planted slow key (twice the usual pause) in the top 2 | 59/60 |
| False alarms on an even typist | 0 |
| Sessions until a fixed weakness leaves the top 3 | median 3, nine in ten within 6, slowest 10 |
| Planted weakness left after 10 sessions | 17% with personalized passages, 27% with ordinary ones; personalized better for 95.5% |
| Inside a lesson's keys, a weak key found | 59/60 |

The test suite runs the same checks on 60 learners in about 11
seconds. Each pass bar is set below the measured rate, so that a
correct model fails it by chance about once in a hundred runs and a
drop of 15 points is usually caught. A change to the passages
reshuffles every learner, which moves the numbers by a few each time.

## Current status

Implemented as described in section 12. The schema version did not
change: profiles saved before the model existed are seeded from the
per-key counts in their saved results.
