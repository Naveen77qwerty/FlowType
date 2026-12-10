# AI Review and Provider Decision — On Hold

The owner is reviewing [`ai-spike-results.md`](../ai-spike-results.md) personally. Wait until they share a decision before changing the product or running another model/API experiment.

When the owner resumes this task:

1. Confirm whether they want no AI, an opt-in API provider, or a new local-model investigation.
2. Record the decision, privacy expectations, and resource limit in `docs/personalization-and-ai.md`.
3. If they choose no AI, document that choice and stop without adding provider code.
4. If they choose a provider, write a small implementation prompt for that provider. Keep deterministic offline drills as the fallback; send only the aggregate key statistics the owner approves; do not add secrets or model weights to the repository.

Do not implement a provider, request an API key, download another model, or prepare a release as part of this waiting brief.
