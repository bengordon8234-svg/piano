# PianoSolver Node: initialize()

This is the initial attribute setup for the Maya `PianoSolver` node. The method assumes the node class declares the following static `MObject` members:

```cpp
static MObject aPivotMatrix;
static MObject aPivotAxis;
static MObject aCustomAxis;
static MObject aPositiveRotation;
static MObject aMinAngle;
static MObject aMaxAngle;
static MObject aBoxMatrix;
static MObject aCapsuleMatrices;
static MObject aOutputMatrix;
```

Define those static members in the node's `.cpp` file as well.

## Node cache structures

The node stores cached solver inputs and per-capsule results as members. Capsule cache entries are keyed by Maya array logical index, so sparse indices are supported without shifting entries.

Add these includes:

```cpp
#include <maya/MPoint.h>
#include <maya/MVector.h>

#include <unordered_map>
```

Add the following structures to the `PianoSolver` class:

```cpp
struct CapsuleCache
{
    MMatrix matrix;
    double angle = 0.0;
    bool valid = false;
};

struct SolverCache
{
    // Shared inputs that can invalidate every capsule's cached angle.
    MPoint pivotPoint;
    short pivotAxis = 0;
    MVector customAxis;
    bool positiveRotation = true;
    MMatrix boxMatrix;
    double minAngle = 0.0;
    double maxAngle = 0.0;

    bool valid = false;

    // Keyed by the capsuleMatrices logical array index.
    std::unordered_map<unsigned int, CapsuleCache> capsules;
};

SolverCache m_cache;
```

The shared cache stores the pivot point rather than the entire pivot matrix because only its translation contributes to the solver's pivot position. The pivot matrix's orientation is not used.

When a shared input changes, all capsule angle entries must be recomputed. When only one capsule matrix changes, only that capsule's entry needs to be recomputed. A capsule entry is marked invalid until its first successful calculation.

These structures define storage only. Cache invalidation, stale logical-index removal, and evaluation-context/thread-safety handling belong in the `compute()` implementation.


## Attribute initialization

```cpp
MStatus PianoSolver::initialize()
{
    MStatus status;

    MFnMatrixAttribute matrixAttr;
    MFnEnumAttribute enumAttr;
    MFnNumericAttribute numericAttr;
    MFnUnitAttribute unitAttr;

    // Pivot matrix (world space).
    aPivotMatrix = matrixAttr.create(
        "pivotMatrix",
        "pivm",
        MFnMatrixAttribute::kDouble,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    matrixAttr.setStorable(true);
    matrixAttr.setKeyable(true);

    // Rotation axis, expressed in box-local space.
    aPivotAxis = enumAttr.create(
        "pivotAxis",
        "pax",
        0,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    enumAttr.addField("X", 0);
    enumAttr.addField("Y", 1);
    enumAttr.addField("Z", 2);
    enumAttr.addField("Custom", 3);
    enumAttr.setStorable(true);
    enumAttr.setKeyable(true);

    // Custom rotation axis, expressed in box-local space.
    aCustomAxis = numericAttr.create(
        "customAxis",
        "cax",
        MFnNumericData::k3Double,
        0.0,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttr.setDefault(0.0, 1.0, 0.0);
    numericAttr.setStorable(true);
    numericAttr.setKeyable(true);

    // Selects the positive or negative rotation direction.
    aPositiveRotation = numericAttr.create(
        "positiveRotation",
        "posrot",
        MFnNumericData::kBoolean,
        true,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    numericAttr.setStorable(true);
    numericAttr.setKeyable(true);

    // Angle attributes use Maya's angle unit. Values are converted to
    // radians in compute() before calling CalculateRequiredAngle().
    aMinAngle = unitAttr.create(
        "minAngle",
        "mina",
        MFnUnitAttribute::kAngle,
        MAngle(0.0, MAngle::kDegrees),
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    unitAttr.setStorable(true);
    unitAttr.setKeyable(true);

    aMaxAngle = unitAttr.create(
        "maxAngle",
        "maxa",
        MFnUnitAttribute::kAngle,
        MAngle(90.0, MAngle::kDegrees),
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    unitAttr.setStorable(true);
    unitAttr.setKeyable(true);

    // Piano-key box transform (world space).
    aBoxMatrix = matrixAttr.create(
        "boxMatrix",
        "boxm",
        MFnMatrixAttribute::kDouble,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    matrixAttr.setStorable(true);
    matrixAttr.setKeyable(true);

    // Connected capsule transforms (world space).
    aCapsuleMatrices = matrixAttr.create(
        "capsuleMatrices",
        "capm",
        MFnMatrixAttribute::kDouble,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    matrixAttr.setArray(true);
    matrixAttr.setUsesArrayDataBuilder(true);
    matrixAttr.setIndexMatters(false);
    matrixAttr.setStorable(true);

    // Resulting rigid world-space matrix. The output does not carry scale.
    aOutputMatrix = matrixAttr.create(
        "outputMatrix",
        "outm",
        MFnMatrixAttribute::kDouble,
        &status
    );
    CHECK_MSTATUS_AND_RETURN_IT(status);
    matrixAttr.setWritable(false);
    matrixAttr.setStorable(false);

    // Register attributes.
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aPivotMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aPivotAxis));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aCustomAxis));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aPositiveRotation));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aMinAngle));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aMaxAngle));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aBoxMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aCapsuleMatrices));
    CHECK_MSTATUS_AND_RETURN_IT(addAttribute(aOutputMatrix));

    // Any input change may affect the output matrix.
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aPivotMatrix, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aPivotAxis, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aCustomAxis, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aPositiveRotation, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aMinAngle, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aMaxAngle, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aBoxMatrix, aOutputMatrix));
    CHECK_MSTATUS_AND_RETURN_IT(attributeAffects(aCapsuleMatrices, aOutputMatrix));

    return MS::kSuccess;
}
```

## Reading the angle values in compute()

The node uses Maya angle attributes so their displayed values follow Maya's current angle display unit. Convert them to radians before passing them to the geometry calculation:

```cpp
const double minAngle =
    dataBlock.inputValue(aMinAngle).asAngle().asRadians();

const double maxAngle =
    dataBlock.inputValue(aMaxAngle).asAngle().asRadians();
```

`CalculateRequiredAngle()` therefore continues to receive radians, matching the `std::sin` and `std::cos` calculations it uses.

## Notes

- The axis enum selects one of the box's local axes; it is not relative to the pivot matrix's orientation.
- `customAxis` is also expressed in box-local space.
- `capsuleMatrices` is an input matrix array. Only connect capsules that can affect this key's solver.
- The output is a world-space matrix with unit scale.
- This is an attribute-initialization draft. Compile against the Maya SDK version used by the project to verify API compatibility; the node's class declaration, static member definitions, and `compute()` implementation are separate pieces.
