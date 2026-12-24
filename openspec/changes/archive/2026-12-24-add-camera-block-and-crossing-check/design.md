# Design

## Crossing check (core, `support.hpp`)

- `supportCapsules(const BuiltSupport&)`: capsules (segment + radius) for the trunk (trunk top → foot or → tip b),
  the main tip cone (contact → trunk top, radius between contact and stem radius), branches (contact → end → node,
  branch radius), bridge span and model-to-model tip. Bases are left out: overlapping bases merge on the raft.
- `crossedSupport(candidate, others, clearance)`: first support whose capsules come closer than the sum of radii +
  clearance (0.2 mm) to the candidate's; segment–segment distance.
- `placeSupport(s, self, objects, plate, rules)`: when the support as asked crosses another one or its pad is too close
  to the model, tries trunk tops around the default one: drops from 3/4 to 3 tip lengths below the contact in 0.25 mm
  steps, rings in steps of half a stem diameter up to the maximum angle, 16 directions, nearest to the default first;
  the first that resolves without a problem, is not steep, keeps the trunk on the raft (or on the model below) as asked
  and satisfies the rules wins (`Support::trunkTop` in mesh coordinates). Neighbour capsules are collected once
  (supports near the contact only) with a Z range for culling: the worst case (no room among 2,000 trunks, every
  candidate tried) takes ~3.5 ms.
- Raft clearance: `raftLayerOutline` (sections of all models at 1/4 and 3/4 of the raft height via `sliceContours`),
  `outlineDistance` (XY distance, 0 inside by winding), `padReach` (base radius + margin + positive chamfer).

## App

- `SupportController::click` (Place): after `resolveSupport`, with the option on, check against the built supports of
  all models (geometry caches); move the trunk or flag it. Flags: `m_crossing` (object, support) ids; rebuilding an
  object's geometry drops flags that no longer cross. Flagged supports are built into a new `SupportGeometry::crossing`
  mesh (sliced, drawn with the invalid style), passed to `buildSupportChunk` like the selection.
- Settings in `ViewSettings` (like the collapsed sections): `avoidCrossing` (`ui/supportAvoidCrossing`),
  `mouseCamera` (`view/mouseCamera`), `spaceMouseCamera` (`view/spaceMouseCamera`); `Preferences` properties.
- `ViewportItem`: mouse navigation off → no orbit/pan in `mouseMoveEvent`, no pivot on double-click, a left release is
  a click regardless of movement; SpaceMouse off → `onSpaceMouseMotion`/`onSpaceMouseButton` stop the motion and
  return.
- QML: `CameraBlock.qml` in the common panel below the View block; `ViewBlock.qml` loses Fit/Reset/status.

- Moves never cross a wall: a candidate is rejected when a ray from the contact to its trunk top hits a model, or
  when the first surface below the trunk top faces down (the trunk top is inside the material).
- A refused pad reports the largest pad-to-model distance among the positions tried
  (`PlacementResult::bestPadGap`), so the user can see how far the raft gap is from possible.
