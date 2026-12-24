# PianoSolver TODO and Implementation Notes

This document tracks remaining implementation work and the agreed outline for the `PianoSolver::compute()` method. Update the checklist as methods are implemented and reviewed.

## Compute method outline

1. **Read the current inputs**
   - Pivot matrix / pivot point.
   - Pivot axis and custom axis.
   - Rotation direction.
   - Minimum and maximum angles.
   - Box matrix.
   - Capsule matrix array, preserving each element's Maya logical index.

2. **Detect changes against the node cache**
   - Changes to shared solver inputs invalidate every capsule's cached angle.
   - Shared inputs include pivot point, pivot axis, custom axis when applicable, rotation direction, box matrix, and angle limits.
   - Changes to an individual capsule matrix invalidate only that capsule's cached angle.
   - A capsule with a valid cache and unchanged matrix can reuse its cached angle.

3. **Calculate or reuse each capsule's angle**
   - For each current capsule logical index, find or create its cache entry.
   - If the entry is valid and no relevant input changed, reuse its cached angle.
   - Otherwise, run the capsule/box broad-phase bounds intersection test.
   - If the broad phase rejects the capsule, use the minimum angle of the permitted range for that capsule.
   - If the broad phase reports a possible intersection, run the full capsule/box angle calculation.
   - Store the resulting angle and current capsule matrix in that capsule's cache entry.
   - Remove cache entries for logical indices that are no longer present in the input array.

4. **Choose the final rotation angle**
   - Gather the per-capsule angles.
   - Select the limiting angle according to the requested rotation direction.
   - Confirm the exact min/max selection rule against the signed-angle convention used by `CalculateRequiredAngle()`, especially when the permitted range crosses zero.

5. **Construct the output matrix**
   - Use the pivot point for world-space translation.
   - Use the box's world-space orientation as the base orientation.
   - Apply the calculated rotation around the selected box-local pivot axis.
   - Output a rigid matrix with unit scale.

6. **Update the shared cache**
   - Store the current shared input values after the evaluation has completed successfully.
   - Mark the shared cache valid.
   - Per-capsule matrices and calculated angles are stored in their corresponding capsule cache entries during step 3.

## TODO

- [ ] Implement a method that constructs the output world-space matrix from the pivot point, box orientation, selected pivot axis, and calculated angle. The result must have unit scale.
- [ ] Implement shared-input change detection and invalidation for the capsule angle caches.
- [ ] Implement per-capsule cache lookup, update, and removal of stale logical indices.
- [ ] Implement the `compute()` workflow described above.
- [ ] Verify the signed-angle convention and whether selecting the minimum or maximum per-capsule angle is correct for each rotation direction.
- [ ] Decide and implement the cache's evaluation-context and thread-safety strategy for Maya's Evaluation Manager.

## Notes

- Capsule cache entries are keyed by Maya array logical index, not physical iteration position.
- The capsule/box broad phase is a conservative bounds intersection test in box space. A rejection means the capsule cannot intersect the box; a positive result only means the full collision calculation may be necessary.
- Changes to any shared input that affects the angle invalidate all per-capsule angle results. A change to one capsule matrix invalidates only that capsule's result.
- Do not mark cache entries valid until their corresponding values have been successfully computed.
