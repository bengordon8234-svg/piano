# Capsule–Box Broad-Phase Intersection Test

## Purpose

Before running the more expensive capsule–box distance calculation, perform a cheap test to determine whether the capsule could intersect the box.

The test constructs an axis-aligned bounding box around the capsule and checks it against the key's axis-aligned box using GTE's existing aligned-box intersection query.

This is a broad-phase test:
- If the bounds do not intersect, the capsule cannot intersect the box.
- If the bounds intersect, the capsule might intersect the box, so the narrow-phase distance calculation should run.
- False positives are possible, but false negatives are not.

Both the box and capsule must already be expressed in the same box-space coordinate system.

## Method

```cpp
#include <Mathematics/AlignedBox.h>
#include <Mathematics/IntrAlignedBox3AlignedBox3.h>

#include <algorithm>

bool MightIntersect(
    const gte::AlignedBox3<double>& box,
    const gte::Capsule3<double>& capsule)
{
    const auto& p0 = capsule.segment.p[0];
    const auto& p1 = capsule.segment.p[1];

    const double radius = capsule.radius;

    const gte::Vector3<double> radiusVector(
        radius, radius, radius
    );

    const gte::Vector3<double> capsuleMin(
        std::min(p0[0], p1[0]),
        std::min(p0[1], p1[1]),
        std::min(p0[2], p1[2])
    );

    const gte::Vector3<double> capsuleMax(
        std::max(p0[0], p1[0]),
        std::max(p0[1], p1[1]),
        std::max(p0[2], p1[2])
    );

    const gte::AlignedBox3<double> capsuleBounds(
        capsuleMin - radiusVector,
        capsuleMax + radiusVector
    );

    gte::TIQuery<double,
        gte::AlignedBox3<double>,
        gte::AlignedBox3<double>> query;

    return query(box, capsuleBounds).intersect;
}
```

## Bounding-box construction

Given capsule spine endpoints (P_0) and (P_1), and radius (r), the capsule's axis-aligned bounds are:

[
B_{min} = \min(P_0,P_1) - (r,r,r)
]

[
B_{max} = \max(P_0,P_1) + (r,r,r)
]

The minimum and maximum are component-wise. Expanding the spine's bounds by the radius on every axis guarantees that the resulting box contains the entire capsule.

## GTE compatibility

The method uses GTE's `TIQuery` specialization for two `AlignedBox3<double>` objects. Confirm the include path and API against the exact GTE version used by the project when compiling; this documentation has not yet been compile-verified.
