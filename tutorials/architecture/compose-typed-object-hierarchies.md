# Compose object hierarchies with typed, instance-local references

**Task:** instantiate a reusable hierarchy of objects more than once, preserving its parent-child relationships and typed object references without accidentally linking one instance to another or reviving a stale handle.

**Applies to:** C and C++ component systems, scene editors, reusable object templates and other hierarchical data models. The examples are language-neutral pseudocode and synthetic data, not executable code. The pattern does not depend on a particular renderer, scripting runtime or storage format.

## Separate three kinds of identity

A template node identity belongs to the authored template. An instance identity belongs to a particular instantiation. A runtime handle belongs to a live owner and object incarnation. A numeric value alone is not enough to identify all three.

- Use stable template-local node IDs, unique within the template. Do not use display names, traversal order or array indexes as durable identities.
- Keep the instance's local-to-object map separate from every other instance's map. Record the template identity/version if later overrides or migration need it.
- Resolve runtime handles against the live owner, including its lifetime identity and the object's incarnation or generation. Reject mismatches and exhaustion; never wrap a generation into a value that an old handle could still carry. Reopening a document, deleting and recreating an object, or recycling a slot must not make an obsolete handle valid. Define how undo/redo changes incarnation when an object is destroyed and restored.
- For durable references, define a separate serializable identity and resolution contract. Do not serialize a process-local pointer or runtime slot/generation as though it were a portable object reference.

These domains can use similar integers internally while still representing different types. An object reference must be declared as such in the component schema. Do not remap an ordinary number because it happens to equal a node ID.

## Prepare the hierarchy before publishing it

Validate the template, its schema and the requested instance as a unit:

1. Check resource bounds (node count, depth, reference count, bytes and checked size arithmetic) before large allocations or recursion. Reject duplicate local IDs, self-parenting, cycles, missing parents, invalid types, and any root count the format does not permit.
2. Snapshot the target owner's identity, revision, attachment target and applicable policy together. Prepare an independent staged graph and allocate or reserve new object identities through that owner. Do not insert partially built objects into the live graph or expose staged handles.
3. Build the complete mapping from each template-local node ID to its staged object identity. Only then resolve every parent relationship and every typed local object reference, including forward references. Reject references to nonexistent nodes. Apply per-instance overrides under the same schema and local mapping; do not mutate the shared template.
4. External references are a separate, explicitly typed case. Either reject them, require an already valid same-owner reference, or use the application's documented external-resolution policy. Never silently look up a missing local reference in another instance or in global objects.
5. Validate the entire prepared graph against the target state, including attachments to existing parents and any resulting cycle, collisions, resource limits, and reference lifetime rules. Recheck the coherent owner/registry context within the serialized commit boundary.
6. Publish the complete prepared graph and its mapping, history and dirty state as one no-fail or genuinely transactional transition. On refusal, release only private resources/reservations owned by the attempt; preserve live objects, prior history and any independent intervening edit. If an identity was externally exposed, do not recycle it in a way that would validate a stale handle. Lifecycle callbacks, file persistence and other side effects require separate admission and failure contracts.

The public API should return an explicit success with instance identity and validated handles, or a refusal with no partial hierarchy. Allocation failures, malformed input and stale owner context are not successful empty instances.

## Synthetic example

Suppose a reusable lamp template has three local nodes and one adjustable property:

| Local node ID | Object | Parent | Typed object reference | Numeric property |
|---|---|---|---|---|
| 1 | Stand | None | None | None |
| 2 | Shade | 1 | None | None |
| 3 | Switch | 1 | Target = LocalRef(2) | Strength = 2 |

Instance A allocates new object identities A10, A11 and A12 for local nodes 1, 2 and 3. Instance B allocates B20, B21 and B22. The switch in A targets A11, and the switch in B targets B21. Both retain the numeric Strength value 2. Changing A's typed target override or deleting A's shade must not silently retarget B or mutate the template.

If runtime slot 11 was later recycled in the same owner for an unrelated object, A's old handle must fail generation/incarnation validation even though the slot number is the same. A stored durable reference has a separate contract for whether and how it can resolve after reload.

Illustrative preparation pseudocode:

```text
prepare(template, overrides, owner_snapshot):
    validate_bounds_and_graph(template)
    validate_schema_and_overrides(template, overrides)
    staged = reserve_private_instance(template, owner_snapshot)
    mapping = assign_each_local_node_once(staged)
    for each staged object:
        resolve_parent_through(mapping)
        remap_only_declared_typed_local_refs_through(mapping)
        validate_explicit_external_refs(owner_snapshot)
    validate_complete_graph(staged, owner_snapshot)
    return prepared(staged, mapping, owner_snapshot.stamp)

commit(owner, prepared):
    within owner.serialized_commit_boundary():
        recheck owner stamp, attachment target, policies and reservations
        if mismatch: return refused_without_live_mutation
        publish_prepared_instance_and_history_together()
```

Each validation step is fallible and must refuse or release staged work on failure. The mapping covers exactly the local node set, not just objects already visited in traversal. Overrides affecting parent or reference relationships must be included in final graph validation. The prepared result owns its data and private reservations; it cannot use references borrowed from an owner whose state may be replaced. For the underlying commit contract, see [Revision-bound detached UI drafts](revision-bound-detached-ui-drafts.md).

## Verification checklist

Use synthetic templates and the actual instantiation/resolve APIs, not just a detached mapping helper.

| Case | Expected result |
|---|---|
| Instantiate the same template twice | Disjoint instance maps; each parent and typed reference points only into its own instance |
| Reference a node declared later in the template | Resolve correctly after the complete map is built |
| Ordinary scalar equals a local node ID | Preserve the scalar; remap the typed reference only |
| Duplicate node ID, orphan parent, self-parent, cycle or nonexistent typed target | Refuse with no published identities or hierarchy |
| Invalid override or attachment to a stale/foreign parent | Refuse the entire operation |
| Valid explicit external reference (if supported) and a disallowed one | Resolve only under documented policy; refuse the other |
| Delete/recreate object with same slot ID, reopen owner, and undo/redo | Reject old runtime handles according to the declared incarnation policy |
| Force allocation/preparation failure or change owner revision before commit | Refuse; preserve existing state, dirty flag, history and independent intervening edit |
| Commit then serialize/reopen an instance | Verify durable identities and intended relationships through actual persistence, not merely runtime handles |

Inspect object counts, relationships, reference types and instance identity; assert no cross-instance links, no extra object initialization, and no unintended mutation on failed admission. Verify failure behavior and serialization independently, and measure large-hierarchy memory/time only if making a performance claim. [ProofRunKit](../../tools/proofrunkit.md) can orchestrate exact reproducible checks where appropriate.

## Evidence and limitations

This original, generalized lesson is based on source-level review of identity, typed remapping and hierarchy composition. The pseudocode and case table describe proposed verification procedures; no ALVERIT implementation was compiled or tested here, and no performance improvement is asserted.

This pattern does not define a scene format, entity allocator, scripting API, undo implementation, thread-safety guarantee or security sandbox. A runtime handle prevents stale or cross-owner resolution only when the allocator and every lookup enforce the same identity contract. Durable save/load, provider activation, concurrency and untrusted input require their own reviewed boundaries.
