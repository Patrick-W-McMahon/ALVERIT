# Research and tutorial contribution standard

An agent-first document should be useful without reading an entire repository or guessing environmental details.

## Required sections for a tutorial

- **Task:** the problem being solved and expected behavior.
- **Applies to:** language/version, target hardware/runtime, prerequisites and exclusions.
- **Concept:** a short explanation, invariants and resource/error model.
- **Procedure:** concise step-by-step instructions and original focused example code when needed.
- **Verification:** actual commands or test procedure, expected outcomes and negative cases; if not executed, mark that clearly.
- **Evidence:** authoritative source links, version or date, actual test or measurement evidence where applicable.
- **Limitations:** unsupported configurations, remaining issues, and when the advice must not be applied.

## Dogfood and refine

Use ALVERIT on real projects. When an implementation or review produces new insight, distill only the transferable knowledge into an original tutorial. Identify the source of the lesson, scope, evidence and constraints. Correct or tighten previous guidance when evidence improves; do not keep conflicting recipes indefinitely.

Prefer primary standards, project/vendor docs, original research and executable tests. Summarize in original words, link sources and check their licenses. Separate observed result from hypothesis and distinguish measured optimization from an expectation. Never publish private source, personal data, credentials, proprietary artifacts or unreviewed sensitive details.

Use a version-controlled, tidy repository with one authoritative entry for each topic. Useful sources and corrections are welcome; a long uncurated link dump is not a tutorial.
