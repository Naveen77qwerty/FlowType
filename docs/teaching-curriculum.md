# Teaching Mode Curriculum

## Learning goal

Teach touch typing through short, repeatable lessons that explain hand placement, introduce a few keys at a time, and build those keys into useful typing. Learners can repeat completed lessons and review earlier keys whenever they want.

## Reference and originality

Typing.com is a reference for the broad learning pattern: an ordered course, small key groups, practice screens, and cumulative reinforcement. Its current lesson catalog demonstrates home-row introduction, focused key lessons, review lessons, and reinforcement sections ([Typing.com lessons](https://www.typing.com/student/lessons), [example home-row course](https://www.typing.com/student/lesson/134205/-learn-the-home-row--space-bar-%2525252425252526-enter-keys)). This project will create its own lesson text, examples, illustrations, and visual presentation. Do not copy their wording, screens, images, or lesson assets.

## Course shape

Each new-key unit has three parts:

1. **Learn:** show posture and hand placement, identify the finger for each target key, and explain the reach. Use an original keyboard/finger diagram.
2. **Practice:** short controlled drills focusing on the newly introduced keys and previously learned keys. Highlight the current target and correct errors as they happen.
3. **Bring it together:** use words, short sentences, and a cumulative review that mixes the new keys with all learned keys.

Every few units, include a review session spanning the entire course so far. A unit should initially introduce two or three letter keys; special keys such as Shift, Space, punctuation, and Enter may be taught as a related unit when appropriate.

## Suggested first curriculum

The exact order and lesson copy can be tuned after trying the course. This is an original starting sequence, not copied lesson content.

| Unit | New keys | Focus |
|---|---|---|
| 1 | F, J, Space | Home position, index fingers, space bar |
| 2 | D, K | Middle fingers and short reaches |
| 3 | S, L | Ring fingers |
| 4 | A, ; | Little fingers and full home row |
| Review 1 | A, S, D, F, J, K, L, ;, Space | Mixed home-row drills |
| 5 | E, I | Upper-row reaches with middle fingers |
| 6 | R, U | Upper-row reaches with index fingers |
| 7 | W, O | Upper-row reaches with ring fingers |
| 8 | Q, P | Upper-row reaches with little fingers |
| Review 2 | Home row + Q, W, E, R, U, I, O, P | Cumulative words and sentences |
| 9 | C, comma | Lower-row reaches and punctuation |
| 10 | V, M | Lower-row reaches |
| 11 | X, N | Lower-row reaches |
| 12 | Z, B, G, H, T, Y | Remaining letters in small sub-lessons, then review |

The implementation should represent each lesson's targeted keys as data so the curriculum can be revised without changing lesson-runner code. Add numbers, symbols, alternate keyboard layouts, and language-specific tracks after the letter course works well.

## Lesson completion and retakes

- Every screen can be restarted.
- A completed lesson can be repeated from the course map.
- Progress records lesson completion, best accuracy, latest accuracy, attempts, and completion time.
- Unlocking should encourage a sequence without trapping the learner; allow review and retakes at any time.
- Completion thresholds are configurable content values. Start with a proposed accuracy threshold and revise it through observed use rather than silently hardcoding it in widgets.
- Show mistakes as actionable feedback; avoid shaming language or speed-only goals.

## Data shape

Each lesson record should include:

- stable `id`, `title`, `order`, and optional `unitId`
- `kind`: instruction, focused practice, cumulative review, or assessment
- `targetKeys` and `previouslyLearnedKeys`
- original `instruction` and `fingerGuidance`
- ordered screens with prompts/drills and screen-specific goals
- completion criteria, including minimum accuracy and any optional duration goal
- `reviewOf` IDs for cumulative lessons

Store this in a versioned JSON format under `resources/lessons/`. Validate it on load and report the file and lesson ID when content is invalid.

## Interaction and feedback

- Show a compact keyboard diagram with target keys and suggested fingers.
- Color or otherwise distinguish correct input, incorrect input, and the next character; do not rely on color alone.
- Explain the key's finger and hand placement before asking for speed.
- Let learners pause between screens and restart the current screen.
- Keep practice material short enough for repetition; use varied generated combinations and words once the target keys support them.
