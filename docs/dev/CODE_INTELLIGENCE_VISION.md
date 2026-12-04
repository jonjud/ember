# EMBER Code Intelligence Vision

**Product direction:** Context-Aware Code Intelligence  
**Progression:** Quiet Intelligence (A) → Active Intelligence (B) → Adaptive Intelligence (C)  
**AI policy:** No LLM dependency.

## The experience we want

EMBER should feel unusually attentive to what a developer is doing. It should understand enough of the active file, caret position, selected symbol and project structure to surface the right related file, symbol, action or explanation at the right moment.

The intended reaction is: "How did it know I was about to need that?"

This is focused developer assistance, not an autonomous programmer and not a research-grade static-analysis platform.

## Stage A — Quiet Intelligence

This is the first target.

- Understand the immediate Editor context: active file, caret, selected symbol, current project and recent explicit navigation.
- Find relevant symbols, declarations, definitions and related files using compiler/language-service evidence already available to EMBER.
- Offer focused navigation, code actions, diagnostics and concise explanations when they are directly relevant.
- Prefer inline hints, unobtrusive panels and user-invoked actions over popups or interruptions.
- Explain why a suggestion appeared and show the source/range or rule that supports it.
- Allow dismissing suggestions; do not repeat dismissed noise during the same context.

Success means the assistance feels timely and surprisingly relevant without demanding attention.

## Stage B — Active Intelligence

Only after Stage A is useful and stable:

- Proactively surface a small number of high-confidence next-step suggestions.
- Recognize straightforward work patterns from current code and explicit Editor actions.
- Suggest related files, likely code actions or useful checks.
- Make proactive behavior opt-in and configurable, with clear controls for frequency and scope.
- Use explicit accept/dismiss feedback to evaluate usefulness.

The Editor must never take an action or modify source code just because it predicted intent.

## Stage C — Adaptive Intelligence

A later, optional enhancement:

- Let users opt in to local preference learning from accepted and dismissed suggestions.
- Adapt ranking and presentation, not program semantics or project files.
- Keep learned preferences inspectable, resettable and local.
- Preserve a complete non-adaptive mode.

Adaptive behavior must not require account profiling, cloud services or hidden telemetry.

## How it works without an LLM

Use a small combination of deterministic sources:

1. **Editor context:** active document, caret, selection, current tool and explicit navigation history.
2. **Language facts:** clangd/LSP diagnostics, symbols, definitions, references, call hierarchy and type hierarchy where supported.
3. **Project relationships:** the existing Code Relationship Graph and bounded include information.
4. **Focused rules:** small, testable rules that rank relevant actions and related context.
5. **Evidence presentation:** every suggestion records its trigger, source and confidence/coverage limitations.

This is not a requirement to implement every analysis technique. Add a new index or analysis only when a concrete user-facing suggestion needs it and a smaller existing source cannot support it.

## Lightweight architecture rules

- Code Intelligence is Editor-side; Engine/runtime libraries must not depend on it.
- clangd remains optional and external. Missing clangd must not prevent ordinary Editor use.
- Prefer incremental queries and bounded caches over full-project scans.
- All background work must be cancellable and must not block the Editor frame loop.
- Keep modules behind narrow interfaces so individual capabilities can be omitted.
- Do not introduce LLVM/Clang library linkage solely for speculative future features.
- No network, LLM API, cloud service or mandatory account is required.
- Any future code transformation must be explicitly requested and presented as a reviewable diff.

## Explicit non-goals

The current vision does not require:

- LLM chat or natural-language free-form conversation.
- Autonomous code editing or autonomous development agents.
- Whole-program data-flow/control-flow analysis.
- A general-purpose static-analysis suite.
- Continuous project-wide indexing on project open.
- Learning or storing personal behavior without explicit opt-in.

These may be reconsidered only if real user workflows demonstrate a clear need; they are not roadmap prerequisites.

## Delivery and acceptance principles

Build from the current compiler-aware foundation in small vertical slices. Each suggestion capability must have:

- A concrete user scenario and a narrowly defined trigger.
- Deterministic tests for the trigger and ranking behavior.
- Evidence that can be inspected in the UI.
- A clear fallback when language-service information is missing or partial.
- A low-noise interaction design and a way to dismiss or disable it.
- Performance bounds and cancellation coverage.
- Windows Debug, Windows Release and Linux Clang ASan + UBSan CI coverage.

Do not measure success by graph size, number of rules or amount of analysis. Measure it by whether the Editor repeatedly offers useful help at the right time, with little friction and no loss of trust.
