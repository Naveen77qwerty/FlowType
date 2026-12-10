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

## Adaptive drill generation

Generate a short, local drill from the weakest one to three keys plus already learned keys. Use curated syllables/words/passages and controlled combinations; do not produce nonsensical strings when a valid word list can reinforce the same pattern. Feed drill results back into the same local key statistics. Let the user start a recommended drill, dismiss it, or choose another lesson.

## AI experiment boundary

The optional AI task should first compare two providers behind one interface:

1. **Local small model:** explore a quantized model with a constrained runtime such as ONNX Runtime only if it can fit an explicitly measured memory/CPU budget and package legally for each target OS.
2. **Remote API:** require the user to configure an API key, show the provider and data being sent, never bundle a shared secret, and send only aggregate key statistics by default.

The output schema should be narrow: a short drill prompt, a reason tied to supplied key statistics, and optional next-lesson suggestion. Validate outputs and fall back to the deterministic drill generator on timeout, invalid output, missing model, or network failure. Never let generated text change scores or unlock lessons.

## Measurement before commitment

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
