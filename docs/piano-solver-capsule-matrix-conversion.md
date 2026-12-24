# PianoSolver: Converting Capsule Matrices to a GTE Capsule

The capsule conversion helper takes the capsule's world matrix and the box's world matrix with scale stripped. It returns a `gte::Capsule3<double>` expressed in the box's axis-aligned local space.

## Assumptions

- The canonical capsule spine runs along local Y, from (0, -0.5, 0) to (0, 0.5, 0).
- The canonical capsule has a radius of 0.5.
- The capsule matrix supplies its world-space scale, rotation, and translation.
- The box matrix argument is already stripped of scale. Its inverse therefore transforms world-space points into box space without distorting distances.
- The capsule radius is kept in world units. This is valid because the world-to-box transformation is rigid.

## Implementation

```cpp
#include <maya/MMatrix.h>
#include <maya/MPoint.h>
#include <maya/MTransformationMatrix.h>
#include <maya/MSpace.h>

#include <Mathematics/Capsule.h>

#include <algorithm>
#include <cmath>

gte::Capsule3<double> GetCapsuleFromMatrices(
    const MMatrix& capsuleMatrix,
    const MMatrix& boxMatrixWithoutScale)
{
    // Extract the capsule's world scale.
    MTransformationMatrix capsuleTransform(capsuleMatrix);

    double scale[3];
    capsuleTransform.getScale(scale, MSpace::kTransform);

    // Calculate the capsule's world-space radius.
    const double radius =
        0.5 * std::max(std::abs(scale[0]), std::abs(scale[2]));

    // Transform the canonical capsule spine endpoints into world space.
    const MPoint worldP0 = MPoint(0.0, -0.5, 0.0) * capsuleMatrix;
    const MPoint worldP1 = MPoint(0.0,  0.5, 0.0) * capsuleMatrix;

    // Transform the endpoints from world space into box space.
    const MMatrix inverseBoxMatrix = boxMatrixWithoutScale.inverse();

    const MPoint boxP0 = worldP0 * inverseBoxMatrix;
    const MPoint boxP1 = worldP1 * inverseBoxMatrix;

    // Construct the GTE capsule in box space.
    const gte::Vector3<double> p0(boxP0.x, boxP0.y, boxP0.z);
    const gte::Vector3<double> p1(boxP1.x, boxP1.y, boxP1.z);

    return gte::Capsule3<double>(p0, p1, radius);
}
```

## Coordinate-space notes

- The endpoints are transformed by the full capsule matrix, so capsule translation, rotation, and scale are applied.
- Only the capsule's X and Z scales contribute to its radius; the larger absolute scale is used to preserve a conservative circular cross-section.
- The capsule's Y scale affects the spine endpoints through the full matrix transformation.
- The box matrix must have scale removed before inversion. The resulting box-space transform preserves world-space distances, so the world-space radius can be passed directly to GTE.
- The box's own translation and rotation are still present in the scale-stripped matrix and therefore define the box-space coordinate frame.

This is a draft helper. Verify the Maya and GTE API calls against the SDK/library versions used by the project when compiling.
