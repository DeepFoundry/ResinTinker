# Proposal

## Why

A print batch often does not fit one plate, or parts need different raft and lift settings. Today a project holds
exactly one plate, so the user keeps several projects and exports each one by hand. Several plates in one project,
with one active plate where all work happens and one command that exports every plate, keep a batch together.

## What Changes

- A project holds one or more plates. Each plate has a name, its models and its own raft and lift settings (the
  Supports panel's Raft and lift section). Printer and resin stay common to the project, but a plate can have its
  own platform motion: *Own lift and speed for this plate* in the Slice panel makes the lift and retract heights and
  speeds (bottom and normal layers) values of the plate instead of the resin's; exposure and the other resin values
  stay common.
- Exactly one plate is active. The viewport shows only its models, and every operation (adding models, transforms,
  hollowing, supports, slicing, checks, islands, export, arrange, select all, clear) works on it.
- The Plates block becomes a tree: plate rows with their models below. A click on a plate row makes it active.
  Buttons add a plate (it becomes active) and delete the active plate (with a confirmation when it has models; the
  last plate cannot be deleted); Clear empties the active plate.
- Plates and models can be renamed: double-click or F2 on the row.
- Move to plate: the context menu of a model (in the list and in the viewport) moves the selected models to another
  plate or to a new one, keeping their placement, supports and hollowing.
- Undo/redo stays one history for the project; undoing a step made on another plate makes that plate active.
- With more than one plate, the export file name proposed is `<first model>_<plate name>.<ext>`.
- *Export all plates…* (shown with more than one plate) slices every non-empty plate in turn in the background and
  writes one file per plate into a chosen folder, with progress, cancellation and a report that lists each plate's
  file and warnings.
- Projects store the plates and the active plate (format version 2; older builds refuse such projects by their
  version check). Version 1 projects still open as one plate "Plate 1".

## Non-goals

- Different printers or resins per plate (only the lift and retract motion can differ).
- Drag and drop of models between plates (the context menu does it; drag and drop can come later).
- Keeping slice results of inactive plates (switching plates slices again, as any scene change does).
- Showing several plates at once in the viewport.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `scene`: plates, the active plate, the tree in the Plates block, move to plate, renaming, history across plates.
- `supports`: raft and lift settings belong to each plate.
- `resin-profiles`: lift and retract motion of the resin can be overridden per plate.
- `project-files`: plates in the project file.
- `file-export`: file names with several plates, *Export all plates…*.
- `workspace-modes`: the common panel's Plates block shows the plates.

## Impact

- Core: `Scene`/`SceneState` hold plates (objects and `SupportPlate` each) and the active index; existing calls act
  on the active plate. Move, add/delete/rename plate, rename model as history steps.
- Project: format version 2 (`plates`, `activePlate`), version 1 read as one plate; tests in `tests/project`.
- App: `SceneController` (plate list model, active plate, missing models per plate), `qml/ScenePanel.qml` (tree,
  buttons, rename, context menu), viewport context menu, `SliceController` (file name, export-all job),
  `qml/SlicePanel.qml` (Own lift and speed switch), `ResinController` (effective resin with the plate's motion),
  `ProjectController` (plates in save/open, summary with the plate count).
- Self-test `--self-test-plates`; unit tests for the scene and the project format.
- No networking.
