# Tasks

## 1. Core

- [x] 1.1 `src/core/hull.hpp`: quickhull, `restingFaces` (merge, area, outline, stability, volume centroid); unit
  tests (box: 6 faces; cylinder; recess not a face; unstable wedge face dropped) and a benchmark (2 M triangles)
- [x] 1.2 `Placement::putDown`, placement update keeping X/Y; negative elevation in `Placement::clamp`;
  `volumeViolations` with an allowed sink depth; `Scene::setPlacements` (one step); unit tests

## 2. App

- [x] 2.1 Faces cache per mesh (worker build) in `TransformController`: Place on face tool state, hovered face, apply, Lay flat,
  sink limit and "Sunk by" message
- [x] 2.2 Viewport: face overlay items and styles, hover hit test, L / Esc, model lower clip at z 0 with the cap
- [x] 2.3 `TransformPanel.qml`: Place on face and Lay flat buttons, Z field limits, sunk note
- [x] 2.4 Rotation fields after a step or gizmo turn: closest equivalent angles (`eulerFromRotation(r, near)`),
  default step 45°; unit tests

## 3. Verification

- [x] 3.1 Self-test steps (`--self-test-place`): sphere with a box → L → click the largest face facing the camera
  (orientation, X/Y, undo), Esc no change, Lay flat on two models (one undo), sink 2 mm (no volume warning, note, Z
  limit), faces and hover timings, no vertex upload; first layer of a sunk model and the project round trip as unit
  tests; CLAUDE.md notes
- [x] 3.2 Both suites locally (release and dev)
- [x] 3.3 Manual check by the user (rotation fields, step 45°)
