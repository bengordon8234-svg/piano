#pragma once

#include <Mathematics/AlignedBox.h>
#include <Mathematics/Capsule3.h>
#include <Mathematics/DistSegment3AlignedBox3.h>

#include <cmath>

template <typename Real>
Real CalculateRequiredAngle(
    const gte::AlignedBox3<Real>& box,
    const gte::Capsule3<Real>& capsule,
    const gte::Vector3<Real>& pivot,
    const gte::Vector3<Real>& rotationAxis,
    Real minAngle,
    Real maxAngle,
    Real angleTolerance,
    Real distanceTolerance,
    bool positiveDirection)
{
    // Normalize the rotation axis.
    Real axisLength = std::sqrt(gte::Dot(rotationAxis, rotationAxis));

    if (axisLength <= static_cast<Real>(0))
    {
        return static_cast<Real>(0);
    }

    gte::Vector3<Real> axis = rotationAxis / axisLength;

    // Select the rotation direction.
    Real direction = positiveDirection
        ? static_cast<Real>(1)
        : static_cast<Real>(-1);

    // Expand the capsule radius by the distance tolerance.
    Real effectiveRadius = capsule.radius + distanceTolerance;
    Real effectiveRadiusSquared = effectiveRadius * effectiveRadius;

    // Distance query between the capsule spine and the aligned box.
    gte::DCPQuery<Real,
        gte::Segment3<Real>,
        gte::AlignedBox3<Real>> distanceQuery;

    // Test whether the rotated capsule intersects the box.
    auto Intersects = [&](Real angle) -> bool
    {
        // Rotate a point around the pivot using Rodrigues' rotation formula.
        auto RotatePoint = [&](const gte::Vector3<Real>& point)
        {
            gte::Vector3<Real> v = point - pivot;

            Real signedAngle = angle * direction;
            Real cosAngle = std::cos(signedAngle);
            Real sinAngle = std::sin(signedAngle);

            return pivot
                + v * cosAngle
                + gte::Cross(axis, v) * sinAngle
                + axis * (gte::Dot(axis, v) * (static_cast<Real>(1) - cosAngle));
        };

        // Rotate both endpoints of the capsule spine.
        gte::Segment3<Real> rotatedSegment;
        rotatedSegment.P0 = RotatePoint(capsule.segment.P0);
        rotatedSegment.P1 = RotatePoint(capsule.segment.P1);

        // Compare squared distance against the tolerance-adjusted radius.
        auto result = distanceQuery(rotatedSegment, box);

        return result.sqrDistance <= effectiveRadiusSquared;
    };

    // If the capsule is already clear at the minimum angle, return it.
    if (!Intersects(minAngle))
    {
        return minAngle;
    }

    // If the maximum angle does not separate the capsule, clamp to maxAngle.
    if (Intersects(maxAngle))
    {
        return maxAngle;
    }

    // Binary search for the smallest non-intersecting angle.
    Real lower = minAngle;
    Real upper = maxAngle;

    while (upper - lower > angleTolerance)
    {
        Real mid = (lower + upper) * static_cast<Real>(0.5);

        if (Intersects(mid))
        {
            lower = mid;
        }
        else
        {
            upper = mid;
        }
    }

    return upper;
}
