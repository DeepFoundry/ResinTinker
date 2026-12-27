## 1. Fix

- [x] 1.1 `SupportPlate::modelElevation(placement)`: lift 0 keeps the model's own height (never sunk)
- [x] 1.2 `Scene`: first support, `setSupportPlate` (drop to the plate only when the lift goes from above 0 to 0),
  `moveToPlate` (drop only when coming from a lifted plate); `SupportController` validates at that height
- [x] 1.3 Unit tests: raised model keeps its height through supports and raft changes; a support at its lowest point
  places with lift 0 and separate pads

## 2. Verification

- [x] 2.1 Both suites locally (release and dev)
- [x] 2.2 Manual check by the user (isco_adapter, plate "cap and lock", model "cover")
