## Why

With a model lift of 0 the first support puts a model on the plate. On a plate where one model is printed from the plate (lift 0) and another one is raised by hand in Transform to stand on supports, clicking the raised model's bottom says "the tip is below the raft", higher up "its pad always touches the model", and a support placed even higher presses the model onto the plate. The plate cannot be printed as intended.

## What Changes

- With lift 0, a supported model keeps the height it was given in Transform: the first support, other raft setting changes and the placement checks use that height.
- Setting the lift from above 0 to 0, or moving a model from a lifted plate onto a lift-0 plate, still puts the model on the plate.

## Capabilities

### New Capabilities

### Modified Capabilities
- `supports`: Raft and lift — a model raised by hand keeps its height at lift 0.

## Impact

- `core::SupportPlate::modelElevation(const Placement&)`, `Scene` (`applyLift`, `addSupport`, `setSupportPlate`, `moveToPlate`), `SupportController` placement validation.
- Unit tests in `tests/core/support_test.cpp`; no project format change.
