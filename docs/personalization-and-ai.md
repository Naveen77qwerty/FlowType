# Personalization and Optional AI

## Product rule

Personalized practice must be useful without a model, internet connection, or API key. Start with deterministic key-error analysis. Treat a model as a small, separately measured learning experiment, not as the source of truth for scores or course progress.

## Local key analysis

For each completed attempt, compare target and typed input and record:

- wrong-key substitutions (expected key and typed key)
- missed target keys
- corrected mistakes, if backspace correction is allowed
- counts per key and the number of times each key was presented
- the lesson/practice context and a timestamp or rolling window

Normalize counts by exposure so frequently shown keys do not automatically dominate. Keep a configurable recent-history window and minimum sample count. The first implementation should use a transparent score such as error count divided by presentations, then choose the highest-scoring keys with a tie-breaker that favors recent mistakes. Display why a key was selected.

The initial local analyzer uses the most recent 20 saved attempts and requires at least 3 presentations of a key. Both values are configurable. Its score is `(substitutions + misses) / presentations`; ties favor the key with the more recent error, then use alphabetical key order for a stable result. Each ranked item includes its counts and a plain-language reason. Saved results contain per-key aggregates, including which typed keys were substitutions, but do not retain the original prompt or typed passage. Older save files remain usable and simply have no per-key analysis until newer attempts are recorded.

## Skill model

Alongside the per-key analysis above, a skill model follows keys, letter pairs and letter triples: first-try slips, corrections, and the pause before each press, decayed so recent typing counts most. It ranks targets by what each adds beyond its baseline and how sure that is, and says why each was chosen. Lesson screens teach it as well as practice. The algorithm, its values and how it was checked are in [`FlowType_Algorithm_README.md`](FlowType_Algorithm_README.md), section 12.

## Adaptive drill generation

Generate a short, local drill from up to the three weakest eligible keys plus already learned keys. Once the skill model has enough evidence, the drill is written for the learner: real words that carry the focus targets, using only keys they have learned, with patterns only where no word fits. Otherwise the curated path applies: it searches the existing original passage library, prefers passages that cover more weak keys and learned keys, and avoids repeating matching passages until that set is exhausted. The course's personalized lessons write their passages the same way, within the lesson's keys. The practice screen offers three sources:

- **Fresh sentences**, the default: new sentences every time, written by `SentenceGenerator` from hand-written sentence frames over seven topics and three levels. No sentence or passage repeats in a session.
- **Classic passages**: the hand-written library.
- **My weak spots**: the drill, loaded at once. Above the passage it says why each focus target was chosen and how to work on it, and after the run how each one went (see section 12 of the algorithm README).

A finished passage of any source offers a drill on the learner's weak spots. With no eligible error history, the drill source says so and offers an easy fresh-sentence passage instead. If no curated passage covers a weak key, leave regular practice available and explain that no focused content was found. Feed completed drill results back into the same local history and key statistics. Do not produce nonsensical strings when a readable passage is available.

## AI experiment boundary

**Current status:** AI integration is on hold pending the user's personal review. The deterministic analyzer and drill generator remain active. Do not add a local model or API provider until the user resumes this work.

The optional AI task should first compare two providers behind one interface:

1. **Local small model:** explore a quantized model with a constrained runtime such as ONNX Runtime only if it can fit an explicitly measured memory/CPU budget and package legally for each target OS.
2. **Remote API:** require the user to configure an API key, show the provider and data being sent, never bundle a shared secret, and send only aggregate key statistics by default.

The output schema should be narrow: a short drill prompt, a reason tied to supplied key statistics, and optional next-lesson suggestion. Validate outputs and fall back to the deterministic drill generator on timeout, invalid output, missing model, or network failure. Never let generated text change scores or unlock lessons.

## Measurement before commitment

The prompt 12 comparison and current keep/drop decision are recorded in [`ai-spike-results.md`](ai-spike-results.md). The measured 135M local candidate was rejected for invalid drill output; an API candidate remains deferred pending a separately configured live evaluation.

Before deciding what ships, record for a small set of representative low-end machines:

- cold-start and warm-run latency
- peak additional resident memory
- average and peak CPU during one recommendation
- package-size increase
- offline behavior and failure recovery
- setup effort and license obligations
- privacy implications and whether any text leaves the device

The user's initial expectation is that a recommendation can take up to about five minutes without consuming excessive resources. Treat that as a ceiling for an experiment, not a reason to keep the UI blocked: run work asynchronously, show progress, allow cancellation, and use a shorter cached/local fallback. Set concrete memory/CPU limits after measuring the target machines in the AI spike.

## API configuration

- No API provider is enabled by default.
- Store keys using the platform's secure credential store when available; never write a key into source control, logs, or plain preference JSON.
- Explain the exact aggregate data sent and request explicit opt-in before the first request.
- Include request timeout, cancellation, and clear error states.
- Keep provider-specific SDKs outside the domain/application core.

## Success criteria

- Offline analysis and targeted drills work for every user.
- The AI experiment has reproducible measurements and a written keep/drop decision.
- AI failure never blocks a practice or teaching session.
- The app clearly distinguishes observed typing statistics from generated suggestions.
