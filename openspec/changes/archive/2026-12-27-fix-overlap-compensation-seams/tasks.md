## 1. Fix

- [x] 1.1 Classify outline pieces (≤ 2 px) against the rasterized layer before shrinking; offset only boundary pieces
- [x] 1.2 Unit tests: two overlapping boxes shrink like one box, a thin strip shrinks from both sides; benchmark with
  shrinking on every layer

## 2. Verification

- [x] 2.1 Both suites locally (release and dev)
- [x] 2.2 Manual check by the user (isco_adapter, model "cover", first six layers)
