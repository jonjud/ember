# Task 9 — Lua Runtime Improvement Design Note

**Status:** Proposed; maintainer approval required before implementation  
**Scope:** `EMBER_AI_TASKS.md`, Task 9  
**Baseline:** `develop` at `a9e264259aa3a913dac9ed2a142d40b1c5cec2b8`

This note resolves the three design choices required before changing the Lua runtime. It is intentionally documentation-only. No runtime behavior is changed by this proposal.

## 1. One calling convention: dot-style, no implicit self

### Decision proposed

All new and canonical host API calls use dot-style functions. Functions receive only their documented arguments; they do not expect a Lua table as an implicit `self`.

```lua
entity.get_name()
entity.get_position()
entity.set_position(x, y)
entity.get_local_position()
entity.set_local_position(x, y)

input.is_down("MoveRight")
input.was_pressed("Jump")
input.was_released("Jump")
```

The existing `entity.id` and `entity.name` fields remain readable properties.

### Compatibility for existing scripts

The current runtime's entity setters expect colon syntax (for example, `entity:set_position(x, y)`). To honor the one-release compatibility requirement without making the new API inconsistent:

- Canonical dot-style calls use the new semantics below.
- Existing colon-style entity calls remain accepted as a deprecated compatibility path for one release.
- A colon-style call is detected by the entity API wrapper, routed using the old local-transform behavior, and emits one deprecation warning per script instance (not one warning per call).
- The compatibility path is removed after the announced deprecation release. Existing projects should migrate to dot-style calls before then.
- Input functions already use dot-style calls and remain unchanged.

This compatibility behavior is transitional only; documentation and all new examples use dot-style calls.

## 2. Position semantics: world by default, explicit local access

### Decision proposed

- `entity.get_position()` returns the Entity's **world-space** position.
- `entity.set_position(x, y)` sets the Entity's **world-space** position.
- `entity.get_local_position()` returns the local transform position.
- `entity.set_local_position(x, y)` sets the local transform position.

This matches physics queries and avoids a surprising mismatch between the visible/physical world and the default scripting position API. The old colon-style compatibility path retains the old local-space behavior for the deprecation window described above.

### Required host plumbing

An Entity alone cannot resolve its ancestors: `Entity` exposes its parent ID, while hierarchy traversal and world-transform conversion belong to `Scene`. The Lua backend must therefore receive a non-owning Scene context through the engine-owned `ScriptRuntime` lifecycle boundary (including instance creation and `OnCreate`, not only `OnUpdate`). It will use:

- `Scene::GetWorldTransform(entityId)` for world-space reads.
- `Scene::SetWorldTransform(entityId, transform)` for world-space writes.
- `Entity::GetTransform()` for explicit local-space reads/writes.

The Scene remains the owner of the Entity and outlives its script instances. No Lua types or Logger types are added to Lua-facing public headers.

Rotation and scale getters/setters retain their current local-transform semantics in this slice. Their world/local naming should be addressed in a separate transform-API design rather than silently broadening Task 9.

## 3. C-library time policy: trusted scripts, remove Lua pattern matching

### Decision proposed

Document clearly that **game scripts are trusted project code**. The Lua sandbox is defense-in-depth against accidental access and resource abuse; it is not a security boundary for running hostile third-party scripts. Do not advertise it as safe for untrusted code.

For the specific uninterruptible C-library risk:

- Remove `string.find`, `string.match`, `string.gmatch` and `string.gsub` from the exposed string library. All use Lua's pattern engine; limiting only the subject length does not provide a reliable execution-time bound for pathological patterns.
- Keep `string.rep`, but wrap it with a named maximum output size of **1 MiB per result**. Reject negative counts, overflow and results exceeding the cap with a Lua error before allocation.
- Keep the existing per-instance memory cap as an independent backstop.
- Do not expose `io`, `os`, `package`, `debug` or `coroutine`.

This intentionally trades a few convenience functions for predictable behavior. If pattern matching is needed later, add a separately reviewed bounded implementation rather than re-exposing the unbounded C function.

## 4. Logging, tracebacks, cache and instruction budget

These are implementation details with the following proposed contracts:

### Logging

- Add global `log.info(msg)`, `log.warn(msg)` and `log.error(msg)`; require a string message.
- Route through the Engine-owned Logger using category `Script` and the corresponding Info/Warning/Error level.
- Add a Logger setter to the engine-owned `ScriptRuntime` host contract (or an equivalent host callback); Scene forwards its current Logger to the runtime. The Lua backend stores only a non-owning pointer and does not expose Logger in Lua-facing headers.
- Replace global `print` with a wrapper that formats its arguments using Lua-style tab separation and sends the result through `log.info`.

### Tracebacks

- Add a Lua message handler based on `luaL_traceback`.
- Use it as the error handler for protected execution of the script chunk and `OnCreate`, `OnUpdate` and `OnDestroy`.
- Preserve the source/chunk name and line information in the diagnostic. Syntax/compile errors should retain their native source-line message.

### Source cache

- Cache source text by stable Script asset ID in `LuaScriptRuntime`; all instances for the same unchanged asset share the read source.
- Store the resolved source path, file size and last-write timestamp with each entry.
- Re-read when any of those values changes. Re-check metadata before using the cached entry; keep the existing safe path resolution, 1 MiB source limit and NUL-byte rejection.
- Cache source text only; each Entity continues to own an independent Lua VM and independent globals/state.

### Instruction budget

- Lower the default callback budget from 1,000,000 to **200,000 VM instructions**, represented by a named constant.
- Reset the budget independently for each lifecycle callback. Preserve the existing protection that prevents nested `pcall`/`xpcall` from swallowing budget exhaustion.
- The budget does not preempt arbitrary C functions; the string-library policy above addresses the known pattern-matching risk. The trusted-code policy remains explicit.

## 5. Acceptance tests to add

1. Dot-style calls work for all entity and input functions; setters consume arguments starting at index 1.
2. World position reads/writes match `Scene::GetWorldTransform` / `SetWorldTransform` for a parented Entity; local functions still affect only the local transform.
3. Existing colon-style entity calls still work with their old local semantics during the deprecation window and produce only one warning per script instance.
4. `log.info/warn/error` reach the configured Logger with category `Script` and correct levels; `print` reaches Info.
5. A runtime error in the chunk and in each lifecycle callback includes a traceback with the source line.
6. N instances of the same unchanged asset cause one source read; changing size, timestamp or resolved source path invalidates the cache.
7. `string.find/match/gmatch/gsub` are unavailable; oversized `string.rep` is rejected promptly; normal bounded use still works.
8. The default callback budget is 200,000 and nested `pcall`/`xpcall` cannot swallow exhaustion.
9. Existing Lua, sandbox and Scene ScriptRuntime tests continue to pass.

## Maintainer decisions requested

Please approve or request changes to these three choices before implementation:

1. **API migration:** dot-style canonical API; world-space `get_position/set_position`; local-space compatibility retained only for old colon-style calls for one release.
2. **C-library policy:** remove `find/match/gmatch/gsub` and cap `string.rep` output at 1 MiB, with scripts explicitly documented as trusted code.
3. **World-transform plumbing:** pass Scene context through the engine-owned ScriptRuntime lifecycle boundary so OnCreate and updates can resolve world transforms correctly.

Once approved, implementation will be delivered in small commits/PRs with focused tests, followed by the full existing Windows Debug/Release and Linux sanitizer CI matrix.
