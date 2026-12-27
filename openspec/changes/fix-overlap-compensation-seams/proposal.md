## Why

In the isco_adapter project (model "cover") the raft pads of the two lowest supports overlap, and the first six layers show seams between the pads. Shrinking (the elephant foot on the bottom layers, a negative XY compensation on all layers) subtracts a band around every outline segment of every solid, including the segments of one pad that lie inside the other, so it cuts lines into the merged region.

## What Changes

- Before shrinking, outline segments are classified against the rasterized layer: only the parts on the boundary of the lit region (dark 1.5 px to one side) are offset; parts inside the region are skipped.
- Growing is unchanged (adding inside the region changes nothing).

## Capabilities

### New Capabilities

### Modified Capabilities
- `slicing`: Layer rasterization — the offset acts on the lit region as a whole; overlapping solids do not get seams.

## Impact

- `src/core/src/slicer.cpp` (compensation pass); unit tests and the compensation benchmark in `tests/core/slicer_test.cpp` (shrinking on every layer measured: ×2.06 against ×2.5 allowed).
