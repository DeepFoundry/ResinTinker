# Proposal

## Why

A model rarely comes in the orientation it should print in. FDM slicers offer "place on face": click a flat face and
the model lies on it. For resin this matters for flat parts printed directly on the plate (lift 0). Models with an
uneven bottom need a flat start; today the user has to cut them in another editor. Sinking the model partly below the
plate cuts that part off in the slice without editing the mesh.

## What Changes

- **Place on face** (Transform mode, key L and a button in the Rotate section): on the single selected model every
  flat face it can rest on is highlighted at once, the face under the cursor brighter; a click turns the model so
  that face is down and drops it to the plate (X/Y kept). One undo step. Esc or L leaves the tool. The faces are
  faces of the model's convex hull (coplanar facets merged, small and unstable ones dropped), so the model never sinks
  into the plate.
- **Lay flat** (button in the Rotate section): every selected model lies on its largest stable face. One undo step
  for all.
- **Sink below the plate**: with Keep on plate off, the Move section's Z accepts negative values down to the model
  height minus one layer. The part below the plate is not printed: the slice starts at the plate, the cut is drawn as
  a cap in the viewport, the build volume check does not warn for it, and the Transform panel shows "Sunk by N mm".
  Supports are not combined with sinking: placing the first support lifts the model as today.
- Models with supports keep the existing rule: a tilt marks their supports as made before the tilt.

## Non-goals

- Faces that are not on the convex hull (resting in a concavity is never stable on a flat plate).
- Cutting the mesh itself (export of the cut model, cut planes other than the plate).
- Automatic orientation for printability (overhang/area optimisation).

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `model-transform`: Place on face, Lay flat, sinking below the plate (Move Z, volume check).

## Impact

- Core: `src/core/hull.hpp` (quickhull on mesh vertices, merged faces with area, normal, outline, stability),
  `placement.hpp` (negative elevation allowed, rotation that puts a direction down), `kBelowPlate` only beyond the
  allowed sink; unit tests and a hull benchmark.
- App: `TransformController` (tool state, hull cache per mesh built in a worker, place/lay flat, sink limits and
  message), viewport (face overlay items, hover hit test in screen space, model clip at the plate with the cap),
  `qml/TransformPanel.qml` (Place on face, Lay flat, Z field limits, sunk note), L shortcut (F is Fit to View).
- Project files: negative elevation stored as is (no format change; older builds clamp it to 0).
- Self-test steps in `--self-test-transform` (or a new `--self-test-place`).
- No networking.
