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
    Real intersectionTolerance,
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

    // Distance query between the capsule spine and the aligned box.
    gte::DCPQuery<Real,
        gte::Segment3<Real>,
        gte::AlignedBox3<Real>> distanceQuery;

    // Return the distance between the rotated capsule spine and the box.
    auto GetDistance = [&](Real angle) -> Real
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

        // The capsule intersects the box when this distance is <= its radius.
        auto result = distanceQuery(rotatedSegment, box);
        return std::sqrt(result.sqrDistance);
    };

    // If the capsule is already clear at the minimum angle, no further
    // rotation is required.
    if (GetDistance(minAngle) > capsule.radius)
    {
        return minAngle;
    }

    // If the capsule still intersects at the maximum angle, clamp to maxAngle.
    if (GetDistance(maxAngle) <= capsule.radius)
    {
        return maxAngle;
    }

    // Binary search for the smallest non-intersecting angle.
    Real lower = minAngle;
    Real upper = maxAngle;

    while (upper - lower > static_cast<Real>(0))
    {
        Real mid = (lower + upper) * static_cast<Real>(0.5);
        Real distance = GetDistance(mid);
        Real distanceFromBoundary = std::abs(distance - capsule.radius);

        // Stop once the capsule is within the requested spatial tolerance
        // of the intersection boundary.
        if (distanceFromBoundary <= intersectionTolerance)
        {
            return mid;
        }

        if (distance <= capsule.radius)
        {
            lower = mid;
        }
        else
        {
            upper = mid;
        }

        // Stop if floating-point precision can no longer shrink the interval.
        if (mid == lower || mid == upper)
        {
            break;
        }
    }

    return upper;
}
