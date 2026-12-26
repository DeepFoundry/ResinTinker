# Tasks

## 1. Core: plates in the scene

- [ ] 1.1 `Plate`, `SceneState{plates, active}`, `Scene::objects()/plate()` on the active plate; `History::replaceCurrent`;
  `setActivePlate`, `addPlate`, `removePlate`, `renamePlate`, `renameObject`, `moveToPlate` (lift re-applied),
  `sameContent`; unit tests in `tests/core/scene_test.cpp` (add/remove/rename, undo restores the active plate,
  switching is no step, move keeps placement and takes the lift, ids unique, last plate not removable)
- [ ] 1.2 Callers in `src/app`/`src/project` that need all plates (grep `objects()`, `replaceAll`, `plate()`):
  updated; release build and existing unit tests pass

- [ ] 1.3 `core::PlateMotion`, `motionOf`, `applyMotion`, `Plate::motion` (history steps); unit tests (copy on, apply,
  unsupported option still forced by the printer, new plate copies it)

## 2. Project format 2

- [ ] 2.1 `project.json` v2 write/read (plates with settings and motion, activePlate, summary.plates), v1 read as one plate; tests in
  `tests/project` (round trip with two plates and different lifts, v1 file, newer version refused)
- [ ] 2.2 `ProjectController`: save/open/recovery with plates, missing models per plate, switching not modified;
  `--self-test-project` still passes

## 3. Plates block and renaming

- [ ] 3.1 `SceneController`: `PlateListModel`, `activePlate`, `addPlate`, `removePlate` (confirmation in QML),
  `renamePlate`, `renameModel`, `moveSelectedToPlate`; missing models under their plate
- [ ] 3.2 `ScenePanel.qml`: plate tree, active mark, click to activate, + / delete / Clear plate, rename (double-click,
  F2, Enter, Esc, empty keeps), *Move to plate* in the list menu; viewport context menu entry
- [ ] 3.3 Viewport: keep mesh buffers of all plates; switching without upload
- [ ] 3.4 `--self-test-plates`: add/switch (only the active plate drawn and selectable, select all), rename both
  kinds + undo, move keeps the position, undo on another plate switches back, delete with undo, lift per plate,
  switch time and no vertex upload; CLAUDE.md notes

## 4. Export

- [ ] 4.1 `fileBaseFor(plate)`, `suggestedFileName()` with the plate name; `core::exportChecks` factored out of
  `checks()`; `--self-test-export-checks` passes
- [ ] 4.2 Export-all job (snapshots, per-plate slice + islands + checks + write `.part` → rename, progress, cancel,
  replace confirmation, report); `SlicePanel.qml` button and report
- [ ] 4.3 `--self-test-plates` (or a new step set): export all with two plates + an empty one, a warning on one plate,
  cancel during the second plate, file names, GUI stays responsive; CLAUDE.md notes

## 5. Lift and speed per plate

- [ ] 5.1 Effective resin per plate in `ResinController`/`SliceController` (slice, stats, export, fingerprint,
  export-all uses each plate's); `SlicePanel.qml` switch and plate-marked fields, edits as undo steps
- [ ] 5.2 Self-test steps: switch on copies values, edit changes the time and the exported lift speed, other plate
  unchanged, Save as without it, undo, round trip in the project

## 6. Verification

- [ ] 6.1 Both suites locally (release and dev)
- [ ] 6.2 Manual check by the user (plates, rename, move, per-plate raft/lift and motion, export all)
