# Tasks

## 1. Core: plates in the scene

- [x] 1.1 `Plate`, `SceneState{plates, active}`, `Scene::objects()/plate()` on the active plate; `History::replaceCurrent`;
  `setActivePlate`, `addPlate`, `removePlate`, `renamePlate`, `renameObject`, `moveToPlate` (lift re-applied),
  `sameContent`; unit tests in `tests/core/scene_test.cpp` (add/remove/rename, undo restores the active plate,
  switching is no step, move keeps placement and takes the lift, ids unique, last plate not removable)
- [x] 1.2 Callers in `src/app`/`src/project` that need all plates (grep `objects()`, `replaceAll`, `plate()`):
  updated; release build and existing unit tests pass

- [x] 1.3 `core::PlateMotion`, `motionOf`, `applyMotion`, `Plate::motion` (history steps); unit tests (copy on, apply,
  unsupported option still forced by the printer, new plate copies it)

## 2. Project format 2

- [x] 2.1 `project.json` v2 write/read (plates with settings and motion, activePlate, summary.plates), v1 read as one plate; tests in
  `tests/project` (round trip with two plates and different lifts, v1 file, newer version refused)
- [x] 2.2 `ProjectController`: save/open/recovery with plates, missing models per plate, switching not modified;
  `--self-test-project` still passes

## 3. Plates block and renaming

- [x] 3.1 `SceneController`: `PlateListModel`, `activePlate`, `addPlate`, `removePlate` (confirmation in QML),
  `renamePlate`, `renameModel`, `moveSelectedToPlate`; missing models under their plate
- [x] 3.2 `ScenePanel.qml`: plate tree, active mark, click to activate, + / delete / Clear plate, rename (double-click,
  F2, Enter, Esc, empty keeps), *Move to plate* in the list menu; viewport context menu entry
- [x] 3.3 Viewport: keep mesh buffers of all plates; switching without upload
- [x] 3.4 `--self-test-plates`: add/switch (only the active plate drawn and selectable, select all), rename both
  kinds + undo, move keeps the position, undo on another plate switches back, delete with undo, lift per plate,
  switch time and no vertex upload; CLAUDE.md notes

## 4. Export

- [x] 4.1 `fileNameFor(plate)`, `suggestedFileName()` with the plate name; `--self-test-export-checks` passes
- [x] 4.2 Export all (plate by plate through the slice and export jobs, restore the active plate, progress popup, cancel,
  replace confirmation, report with sizes and skipped plates); `SlicePanel.qml` button and report
- [x] 4.3 `--self-test-plates` (or a new step set): export all with two plates + an empty one, a warning on one plate,
  cancel during the second plate, file names, GUI stays responsive; CLAUDE.md notes

## 5. Lift and speed per plate

- [x] 5.1 Effective resin per plate in `ResinController`/`SliceController` (slice, stats, export, fingerprint,
  export-all uses each plate's); `SlicePanel.qml` switch and plate-marked fields, edits as undo steps
- [x] 5.2 Self-test steps: switch on copies values, edit changes the time and the exported lift speed, other plate
  unchanged, Save as without it, undo, round trip in the project

- [x] 5.3 Drag and drop of model rows (active and inactive plates) onto another plate's row or the add-plate button
  (one undo step, highlight, no drop on the source plate, edge scrolling); self-test steps with real mouse events
- [x] 5.4 SpaceMouse stale motion guard (2 s without events), Fit/Reset view stop motion
- [x] 5.5 Hide models: `SceneObject::hidden`, `Scene::setHidden` (one step), project `hidden`, eye buttons in the
  Plates list; left out of drawing, picking, slicing, export, checks, supports and holes; warning in Checks
  (confirmed before export); self-test steps

## 6. Verification

- [x] 6.1 Both suites locally (release and dev)
- [x] 6.2 Manual check by the user (plates, rename, move, per-plate raft/lift and motion, export all)
