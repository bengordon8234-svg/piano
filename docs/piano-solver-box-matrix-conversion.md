# PianoSolver: Converting the Box Matrix to a GTE Aligned Box

The piano key's box is represented by a canonical unit cube. Its world matrix supplies the box dimensions through its scale. The collision calculation uses a box centered at the origin in box space, so this helper only extracts the scale and constructs the corresponding GTE aligned box.

```cpp
#include <maya/MMatrix.h>
#include <maya/MTransformationMatrix.h>
#include <maya/MSpace.h>

#include <Mathematics/AlignedBox.h>

#include <cmath>

gte::AlignedBox3<double> GetBoxFromMatrix(const MMatrix& matrix)
{
    MTransformationMatrix transform(matrix);

    double scale[3];
    transform.getScale(scale, MSpace::kTransform);

    // The canonical box is 1x1x1, so each half extent is half its scale.
    const gte::Vector3<double> halfExtents(
        std::abs(scale[0]) * 0.5,
        std::abs(scale[1]) * 0.5,
        std::abs(scale[2]) * 0.5
    );

    // Keep the box centered at the origin in box space.
    return gte::AlignedBox3<double>(
        -halfExtents,
        halfExtents
    );
}
```

For example, a matrix with scale (2, 4, 6) produces an aligned box with:

- Minimum: (-1, -2, -3)
- Maximum: (1, 2, 3)

Absolute scale values are used because box extents must be non-negative. This helper does not apply the matrix translation or rotation; those define the box's placement and orientation in world space and are handled separately when constructing the rigid box-space transform.

This is a draft helper. Verify the Maya and GTE API calls against the SDK/library versions used by the project when compiling.
