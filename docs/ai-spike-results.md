# Optional AI Spike Results

**Date:** 2026-12-10  
**Purpose:** compare one compact local model with one opt-in API candidate without adding either provider to the app.

## Recommendation

Keep deterministic key analysis and curated drills as the shipped path. Drop SmolLM2 135M Q4 for this task: it was fast, but repeatedly failed to produce a drill or follow the requested JSON fields. Do not add an API provider yet. GPT-6 Luna is a plausible API candidate on price and structured-output support, but this machine had no API key, so live latency, quality, and failure behavior remain unmeasured.

The test used synthetic aggregate key counts only. No typed passage or personal history was sent to a remote service. The model weights live in the local Ollama cache and are not part of the repository.

## Candidate interface

The local request used the following aggregate-only input and expected result contract. The API candidate is described against the same contract but was not called because no API key was configured:

```json
{
  "weakKeys": [
    {"key": "a", "presentations": 20, "substitutions": 4, "misses": 0, "corrected": 1},
    {"key": "s", "presentations": 10, "substitutions": 0, "misses": 2, "corrected": 0}
  ],
  "learnedKeys": ["f", "j"]
}
```

Expected output:

```json
{"drill": "...", "reason": "..."}
```

A future provider interface should accept only these compact counts, return the two validated strings, run asynchronously, and support cancellation. It must reject invalid output and fall back to `AdaptivePracticeGenerator`. Neither provider should receive prompt text, typed text, prompt IDs, or account data.

## Local candidate: SmolLM2 135M Instruct, Q4_K_M

The selected Ollama tag is listed at 105 MB. The model card declares Apache-2.0. The Ollama runtime is MIT licensed. The app does not bundle either runtime or weights. [Ollama model tag](https://ollama.com/library/smollm2/tags), [model card and license](https://huggingface.co/HuggingFaceTB/SmolLM2-135M-Instruct), [Ollama license](https://github.com/ollama/ollama/blob/main/LICENSE).

### Machine and setup

- Linux x86_64; Intel Core i5-13500H, 12 cores / 16 threads; 16 GB RAM, about 6.9 GB available at measurement time.
- Ollama was already installed (`1.1.1-dev`, build 12977); llama.cpp CLI tools were also present.
- Pulled `smollm2:135m-instruct-q4_K_M` into `/var/lib/ollama`. The downloaded model blob was 105,454,144 bytes. No repository files contain model data.
- First-time setup requires an internet connection and a local inference runtime. After the model is cached, Ollama can run it offline.

This laptop is not a low-end reference machine, so the measurements below describe this machine only.

### Measurements

The request used aggregate counts for `a` and `s`, learned keys `f` and `j`, a JSON format request, temperature 0, and a fixed seed. The capped calls used `num_predict` so a malformed model response could not run indefinitely.

| Measurement | Cold request after `ollama stop` | Warm request |
|---|---:|---:|
| Wall time | 2.988 s | 0.953 s |
| Model load | 0.800 s | 0.002 s |
| Prompt evaluation | 0.831 s | 0.588 s |
| Generation | 1.341 s for 80 tokens | 0.315 s for 14 tokens |
| Runner peak RSS | Not sampled on cold run | 258.8 MiB |
| Runner CPU during warm request | — | 3.17 CPU-seconds / 0.953 wall-seconds, about 333% of one core |
| Model bytes resident, per `ollama ps` | 217 MB | 217 MB |

The 80-token request returned a recursively nested `aggregateCount` object instead of `drill` and `reason`. A separate CLI run returned unrelated key/value counts. The warm 14-token response was `{"key":"f","value":"20"}`. All three outputs failed the contract. A CLI request without a generation cap also began looping; it was stopped with `ollama stop`.

The model meets the five-minute latency ceiling on this hardware, but uses roughly 259 MiB of runner RSS and briefly consumed about 3.3 CPU cores. Output quality makes this specific 135M model unsuitable even before packaging and setup costs. A larger model may follow instructions better, but would need a new measurement and could exceed the project's memory and CPU budget.

### Reproduction

After installing Ollama, pull the tag and run the capped synthetic request:

```sh
ollama pull smollm2:135m-instruct-q4_K_M
ollama stop smollm2:135m-instruct-q4_K_M  # unload before the cold run
curl -sS -H 'Content-Type: application/json' \
  -d '{"model":"smollm2:135m-instruct-q4_K_M","prompt":"Weak key counts: a 4/20, s 2/10; learned keys f,j. Reply with JSON keys drill and reason. Make a readable 15-word drill.","stream":false,"format":"json","options":{"temperature":0,"num_predict":40,"seed":41}}' \
  http://127.0.0.1:11434/api/generate
```

Ollama's response includes `total_duration`, `load_duration`, `prompt_eval_duration`, `eval_duration`, and token counts. Runner RSS was sampled from `/proc/<llama-server-pid>/status` every 50 ms; CPU time was sampled from `/proc/<pid>/stat` across the same request interval. `ollama ps` reported 217 MB for the loaded model.

## API candidate: GPT-6 Luna

GPT-6 Luna is listed for focused, high-volume work and supports structured outputs through the Responses API. The current short-context standard rates are $0.05 per million input tokens and $0.25 per million output tokens. A small example of 120 input tokens and 60 output tokens would cost about $0.000021 at those rates, before any future pricing changes. [Model details](https://developers.openai.com/api/docs/models/gpt-6-luna), [structured outputs](https://developers.openai.com/api/docs/guides/structured-outputs), [pricing](https://developers.openai.com/api/docs/pricing?context-length=short).

No API key was configured in the environment, so no request was sent. API latency, output quality, network failure behavior, and cost under real responses were not measured. An API avoids model-weight downloads and local inference CPU/RAM, but it requires internet access and user configuration; local package-size impact was not measured.

OpenAI's API data controls state that API content is not used to train models by default. Default abuse-monitoring logs may retain prompts and responses for up to 30 days. Sending aggregates instead of typed passages reduces what this app discloses, but it does not make the request local or remove the need for clear opt-in and a privacy notice. [API data controls](https://developers.openai.com/api/docs/guides/your-data).

## Scope and follow-up

- No provider code, API key, model weight, new dependency, or default-app setting was added.
- Keep the local deterministic analyzer and drill generator as the fallback and current product behavior.
- Revisit a remote adapter only if the app adds explicit opt-in, secure platform credential storage, request timeouts, structured-output validation, and a cancellable worker. Measure live latency and costs with a user-owned test key before making a ship decision.
- Do not ship SmolLM2 135M Q4 for drill generation based on these results.
