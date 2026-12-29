# Validate provider identity before committing state

**Task:** admit a component configuration that names a provider, without selecting an unrelated provider, starting it twice, or changing the document on a refused operation.

**Applies to:** pluggable libraries and component systems in C or C++ (including static registries), independent of OS and hardware. The examples are language-neutral pseudocode, not an executable implementation. Providers are trusted code, not isolated or authenticated by this pattern.

## Preserve identity and intent

A provider name is a stable application identifier, not a display label, array position, pointer value, filename or authorization credential. Resolve registered identifiers using one canonical policy. Distinguish these four input states:

| Stored intent | Admission result |
|---|---|
| Omitted identifier (legacy document) | Apply only an explicitly defined legacy policy; inference is optional |
| Explicit None | Use no provider; do not infer |
| Valid named identifier with exactly one registered entry, which is usable | Bind that entry |
| Invalid, unavailable, duplicate or incompatible named entry | Refuse activation; preserve the original authored identifier and data |

Reject empty or invalid registry identifiers, duplicate identities and missing implementations. Count matching registry entries before filtering for usability; an unusable duplicate does not make a named request unambiguous. Validate direct API calls as well as registry lookup: a pointer to an implementation does not establish the identity a document requests. The application's identifier policy should define case sensitivity, allowed characters and version compatibility; do not silently normalize two distinct identifiers into one.

Keep authored intent separate from runtime availability. A missing provider may be an admissible editing state, with a clear diagnostic and preserved data, while activation must refuse. Explicitly choosing None must never activate an empty-name provider.

## Prepare, check, then commit

The owner supplies a coherent snapshot of the document, provider registry and revision/generation. Determine what can be admitted without calling provider lifecycle functions. Validate common configuration fields and the selected provider's schema through a side-effect-free contract. Prepare any fallible state before publication; check admission limits before constructing an active instance.

Illustrative pseudocode:

```text
prepare(request, registry_snapshot):
    if not validate_common_values(request.values):
        return REFUSED
    if request.intent == NONE:
        return valid_plan(no_provider, request.values)
    if request.intent == UNSPECIFIED:
        return prepare_using_explicit_legacy_policy(request, registry_snapshot)
    entry = unique_valid_entry(registry_snapshot, request.identifier)
    if entry is absent or incompatible:
        return REFUSED
    if not validate_without_activation(request.values, entry.schema):
        return REFUSED
    return valid_plan(entry.identity, request.values)

commit(owner, plan, stamp):
    within owner.serialized_commit_boundary():
        recheck stamp, registry generation, edit policy and plan validity
        if any mismatch: return REFUSED
        publish prepared state, revision and dirty status together
```

The plan owns its values and binds an entry whose lifetime is guaranteed; never save a borrowed reference into a replaced registry. Use a prepared no-fail commit or a transactional primitive. Do not publish half a state. If a legacy migration infers a provider, retain the original saved representation and mark the new in-memory representation as unsaved and undoable; never claim that inference already changed disk.

Activation is a separate operation. Before calling any lifecycle hook, recheck the current document revision, registry generation, selected provider identity, and activation policy under the owner's serialized authority. Refuse stale or unavailable plans before starting. For each admitted instance, atomically reserve its transition from inactive to starting; only the request that acquires this reservation may call the start hook. Repeated or reentrant requests while starting or active observe the existing state and must not start another instance. Complete the reservation as active on success or failed on error, with explicit cleanup of resources acquired by that attempt. Keep the instance and provider lifetime valid throughout; an explicit retry requires a separately defined transition and policy, not an implicit second start. If lifecycle hooks have external side effects, state rollback alone cannot reverse them. Do not call a start hook simply to discover whether admission will succeed.

## Verification checklist

Use synthetic providers A and B, each with an observable start counter. Reuse the actual production admission entry points rather than proving a detached helper alone.

| Case | Expected outcome |
|---|---|
| Request A, registered unique A | Accepted; activation starts A once, B zero |
| Request A, supply B directly | Refused before either start counter changes |
| Explicit None with an invalid empty registry name | No provider; no start |
| Duplicate A entries (even if only one is usable), or A without an implementation | Refused; no start |
| Invalid common values with None, omitted identifier, or A | Refused; no start |
| Unavailable A reopened for editing | Preserve A and its data; activation refused |
| Legacy omission, uniquely inferred A | Unsaved/undoable migration; original saved bytes unchanged |
| Registry replaced or owner revision advanced after preparation | Refused; preserve intervening changes and history |
| Validation/preparation fails | No partially committed state, no activation |
| Repeated or reentrant activation of the same starting/active instance | Observe existing state; exactly one start |
| Owner revision or registry generation changes before activation | Refused; no start; preserve newer state |
| Accepted activation fails after an acquired resource | Release only the resources acquired by that instance; report failed state |

Exercise negative cases through direct APIs, configuration loading and real caller integration, with exact case IDs and observable counters. Confirm that refusal leaves canonical values, history, revision and dirty status unchanged unless an independent operation legitimately changed them. Compare serialization independently; actual save/reopen/GUI behavior needs its own tests. Use [ProofRunKit](../../tools/proofrunkit.md) for reproducible verification where it fits.

## Evidence and limitations

This original guidance is a generalized design lesson from source review. The pseudocode and synthetic case matrix are proposed verification procedures, not executed tests, performance measurements, or a claim that any particular project implements this contract. No private source is needed to apply it. The related [revision-bound draft tutorial](revision-bound-detached-ui-drafts.md) describes the owner and commit boundary in more detail; this tutorial focuses on identity, intent, admission and activation.

This pattern is not a security sandbox, a dynamic loader, an authentication scheme or a guarantee of thread safety. It cannot make an untrusted provider safe or undo arbitrary external effects. Concurrent registration changes require a coherent snapshot and a correctly synchronized owner; plugin trust, provenance and lifecycle resource management need separate review.
