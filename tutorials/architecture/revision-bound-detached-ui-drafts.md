# Revision-bound detached UI drafts

**Use this pattern when:** a settings panel or editor must let users change a group of values without mutating live state on every keystroke, and the underlying document can change while the panel is open.

## Principle: one authority, many drafts

Keep one authoritative configuration in the document or session owner. A UI draft contains ordinary typed edit values copied from the current valid configuration, plus a private context stamp issued by that owner. The draft is not the document, not an authentication credential, and not permission to read or write files.

Use a stamp whose owner/session identities cannot be reused while an old draft may exist, plus a checked revision. A filename, display name, array index, or timestamp alone is not a robust identity. Reopening the same document must invalidate drafts from the previous session. Advance revision on genuine canonical changes; never allow wraparound.

For example, a preferences panel could edit integer window dimensions and a Boolean indicator flag. If another action changes the preferences or replaces the document, the previous panel must not silently overwrite the newer state.

## Apply as a single transaction

The following is **illustrative pseudocode**, not an executable library or a claim of thread safety. A snapshot is an owned, coherent copy of the configuration, editable values, stamp and relevant policy state. The owner's synchronization and lifetime contract must guarantee this snapshot is internally consistent.

```text
begin_edit(owner):
    snapshot = owner.snapshot_under_contract()
    return detached(snapshot.editable_values, snapshot.stamp)

apply_edit(owner, draft):
    snapshot = owner.snapshot_under_contract()
    if draft.stamp.owner_or_session != snapshot.stamp.owner_or_session:
        return WRONG_CONTEXT
    if draft.stamp.revision != snapshot.stamp.revision:
        return STALE
    if not snapshot.editing_allowed:
        return REFUSED

    try:
        candidate = copy(snapshot.config)
        replace_only_intended_fields(candidate, draft.values)
        if not validate_canonical_config(candidate):
            return INVALID
        changed = not semantically_equal(candidate, snapshot.config)
        if changed:
            prepared = prepare_all_fallible_commit_work(candidate)
    catch preparation_failure:
        return REFUSED

    with owner.serialized_commit_boundary():
        if owner.current_stamp_locked() != snapshot.stamp:
            return STALE
        if not owner.editing_allowed_locked():
            return REFUSED
        if not changed:
            return NO_CHANGE
        if owner.revision_would_wrap_locked():
            return REFUSED
        owner.commit_prepared_state_locked(prepared,
             revision = snapshot.stamp.revision + 1, unsaved = true)
        return CHANGED
```

All reads and copies must obey the owner's synchronization and lifetime contract. The initial snapshot is the only source for the candidate and semantic comparison; there are no unlocked reads of the live configuration. Preparation must not mutate or borrow mutable live state. Recheck the stamp and edit policy, including any other state needed for the real operation, under the same lock or serialized command authority that performs the final commit. Even a no-change result must first recheck that context. Check exhaustion before actual mutation; a genuine no-op need not advance revision.

The final transition should not fail midway: use an already prepared replacement and a proven no-throw swap, or a transactional storage primitive. The revision, dirty flag and canonical state must change together. A preparation failure makes no change caused by this operation; it must not restore a snapshot over a different update. This example does not establish implementation thread safety.

Use the canonical validator, not independently maintained copies of its bounds or rules inside widgets. Semantic equality compares meaningful values, not memory padding. A no-op or Cancel must not create history, increment revision or dirty the document. An invalid or stale edit should give an explicit result and offer reload/cancel; avoid silent rebasing. Preserve fields not edited by the panel.

## Durable save is a separate contract

An accepted in-memory edit is not proof of persistence. Mark it unsaved until the corresponding serializer/storage transaction succeeds and the owner acknowledges that exact saved revision. A late completion for an older revision must not mark newer changes clean. Do not expose unsupported Save, Undo or runtime controls as though they work.

## Verification checklist for agents

- Start from nondefault values, apply a real change, and confirm untouched fields and canonical state before commit are preserved.
- Reject wrong owner, reopened session, stale revision, malformed typed values and exhausted counter. Assert that the attempted operation does not change configuration, history or dirty state.
- Confirm no-change and Cancel do not increment revision or create history; verify a new draft observes the committed values. At the maximum revision, a no-op still need not mutate.
- Exercise failed allocation/preparation and a competing revision change where the architecture permits it. Verify exactly one valid commit or explicit refusal, not a partial update. In the stale case, preserve the competing operation's result.
- Independently verify actual owner integration and any GUI/persistence behavior. Passing tests for a detached preparation helper does not establish that the owner, UI, or durable storage use it correctly.

**Evidence rule:** this original tutorial is inspired by a detached typed preparation technique with scoped native test evidence for context rejection, validation, no-op and candidate independence. The pseudocode and proposed owner, GUI, concurrency and persistence tests are illustrative verification procedures, not recorded runs of an ALVERIT implementation or proof of a complete editor or save pipeline.

Use [ProofRunKit](../../tools/proofrunkit.md) to orchestrate actual reproducible verification commands and the [feedback loop](../../docs/workflow/feedback-loop.md) to improve the evidence-backed implementation.

## Runnable C++17 example: session identity and revision

The [small standalone example](revision-bound-draft.cpp) uses a private shared session token owned by a single noncopyable, nonmovable store, with each detached draft retaining only a weak reference. Closing and reopening the store creates a new token even if the storage address and initial revision are reused. A draft does not prolong the owner's lifetime. Its address is never used as its authority. The same stamp, validation, no-op and checked-revision decisions precede a scalar commit that cannot throw. An invalid restored value is explicitly rejected rather than normalized silently. This integer-only example is serialized by its caller and has no concurrent use, authentication, storage, UI or synchronization guarantee. Its single shared token per store is not a recommendation to add shared ownership to every object.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g revision-bound-draft.cpp -o draft-debug
./draft-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG revision-bound-draft.cpp -o draft-release
./draft-release
```

Direct Linux x86-64 GCC 14.2 Debug and Release runs each exited zero with `TOTAL 29/29`. Three separately compiled deliberate defect controls (omitting session, stale revision, or exhaustion checks) each exited 1 and failed their intended cases. The executable covers actual same-storage reopening, wrong live owner, stale no-op, dirty state preservation, input bounds, cancellation and last admissible revision. This does not validate an editor, file persistence, thread safety, sanitizers or Windows.
