# Single Capsule–Box Piano Solver

## Goal

Implement the first geometric building block for the piano rig: solve one capsule interacting with one piano-key box. This is the initial design specification; implementation details and exact GTE API calls remain to be verified against the GTE version used by the project.

## Inputs

### Geometry
- Capsule, represented by its spine segment and radius.
- Aligned box.
- Box pivot point.
- Box pivot axis.

The box is defined in the coordinate space in which it is axis-aligned. Transform the capsule into that space before evaluating the distance query, or otherwise ensure both primitives are expressed in the same coordinate space.

### Solver settings
- `positiveDirection` (boolean): selects the positive or negative rotational search direction.
- `maxRotation` (angle): maximum magnitude of rotation to search.
- Iteration count: initially 15.

## Intersection test

Use GTE's segment-to-aligned-box distance query on the capsule spine and the box.

Let:
- `d2` be the squared minimum distance between the capsule spine segment and the box.
- `r` be the capsule radius.

The capsule intersects the box when:

`d2 <= r * r`

Using squared distance avoids a square root.

Relevant GTE headers to include (verify exact paths and API against the vendored GTE version):
- `Mathematics/Capsule3.h`
- `Mathematics/AlignedBox.h`
- `Mathematics/Segment3.h`
- `Mathematics/DistSegment3AlignedBox3.h`

## Search

1. Test the original capsule against the box.
2. If there is no intersection, return zero rotation.
3. Otherwise, search the interval from zero to `maxRotation`.
4. At each iteration, calculate the midpoint angle.
5. Rotate the capsule about the box pivot point and pivot axis, using `positiveDirection` to choose the sign.
6. Re-evaluate the segment-to-box distance.
7. If the capsule still intersects, increase the lower bound; otherwise decrease the upper bound.
8. Repeat for 15 iterations.
9. Return the upper bound, representing the smallest non-intersecting angle found to the search precision.

If the capsule still intersects at `maxRotation`, return `maxRotation`; no valid separating angle was found within the configured limit.

## Important implementation considerations

- The user describes rotating the capsule around the box pivot. This is equivalent to rotating the box in the opposite direction relative to a stationary capsule, but the implementation and output sign convention must be kept consistent.
- The distance query requires the segment and box to be in the same coordinate space.
- The pivot point and pivot axis must be expressed in that same space, or transformed appropriately.
- Normalize the pivot axis before constructing the rotation.
- Confirm that the collision predicate is monotonic over the searched angular interval. Binary search assumes that once the capsule becomes non-intersecting, it does not re-enter the box before the maximum angle. If that assumption does not hold for a particular setup, a bounded binary search may not find the globally smallest separating angle.
- Clarify the intended result when the capsule is still intersecting at the maximum rotation: the current proposal is to clamp the result to the maximum.

## Future node integration

The eventual Maya `PianoSolver` node will expose at least:
- `positiveDirection` (boolean)
- `maxRotation` (angle)

This document specifies a single capsule–box interaction. Handling multiple capsules and selecting the greatest required angle is a later aggregation step.
