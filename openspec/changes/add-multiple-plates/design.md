# Design

## Context

- `core::Scene` keeps a `History<SceneState>`; `SceneState` is `{objects, plate}` (plate = `SupportPlate`, the raft
  and lift settings). Every controller, the viewport, slicing, islands and the project code read
  `scene.objects()` / `scene.plate()`.
- `SceneController` adds missing project models (`m_missing`) beside the scene's objects, and a `ModelListModel` for
  the Plates block, which today shows a fixed "Plate 1" row.
- `ProjectController` snapshots the scene for saving in a worker; `project.json` is format version 1 with one
  `supportPlate` and a `models` array.
- The export file name comes from `SliceController::suggestedFileName()` (first model's name).

## Goals / Non-Goals

**Goals:** plates without touching the many readers of `objects()` / `plate()`; one undo history; no mesh re-upload
when switching plates; export of all plates in the background.

**Non-Goals:** per-plate printer or resin (beyond the motion override); caching slice results per plate.

## Decisions

1. **Plates inside `SceneState`.** `SceneState { std::vector<Plate> plates; std::size_t active; }`, with
   `Plate { PlateId id; std::string name; std::vector<SceneObject> objects; SupportPlate settings; }`.
   `Scene::objects()` and `Scene::plate()` return the active plate's, so the existing operations (add, transform,
   supports, arrange, clear, …) act on the active plate unchanged. New calls: `plates()`, `activePlate()`,
   `setActivePlate(i)`, `addPlate()`, `removePlate(i)`, `renamePlate(i, name)`, `renameObject(id, name)`,
   `moveToPlate(ids, i)` (i = −1: new plate). Object ids stay unique across plates. Rejected: a `Project` holding
   several `Scene`s — it would need a second history and every reader would have to pick the scene.
2. **Active plate in the history state, switching without a step.** `setActivePlate` rewrites the active index of the
   current history state in place (a `History::replaceCurrent` that keeps the undo stack). Undo/redo then restore the
   active index stored with each snapshot, which is exactly "the plate where the step was made". Snapshots copy the
   plates' `SceneObject` vectors (meshes, supports, hollowing are shared pointers), so a step stays cheap.
   For "modified since saved", the comparison ignores the active index (`SceneState::sameContent`).
3. **Settings per plate:** `SupportPlate` lives in `Plate`, next to `std::optional<core::PlateMotion> motion`:
   the 14 lift/retract fields of `ResinProfile` (bottom and normal: lift height/speed, lift 2 height/speed, retract
   speed, retract 2 height/speed), with `applyMotion(ResinProfile&, const PlateMotion&)` and
   `motionOf(const ResinProfile&)`. The resin used for slicing, time estimates, export and the fingerprint is
   `printerAdjusted(applyMotion(effective resin, plate motion))`, so unsupported options still win. Turning the switch
   on copies `motionOf(effective resin)`; turning it off drops the values. These are scene history steps like the
   raft settings; resin Save/Save as never include them. Rejected: per-plate resin pending edits — exposure would
   then drift between plates of one batch, and Save would become ambiguous.
   `SupportPlate` lives in `Plate`. A new plate copies the active plate's settings. Moving
   models re-applies the target plate's lift to models with supports (same function used when the lift changes).
4. **Missing models per plate:** `MissingModel` gets the plate id; the list model shows them under their plate;
   locating one adds it to its plate (`addPlaced` gets a plate argument).
5. **Plates block:** a `PlateListModel` (name, model count, active) in `SceneController`; QML shows a `Repeater` of
   plate rows, each followed by its models' rows — the active plate's from `ModelListModel` (as today, with selection,
   markers, delete), the inactive plates' from a light per-plate list (names, markers, context menu, rename).
   Rename: an in-place `TextField` on double-click / F2. Viewport context menu: a right click without drag (no support/hollow
   tool active) waits the double-click interval (a right double-click still resets the orbit center), then asks a
   pick (`PickPurpose::Context`); on a model it selects it and emits `contextMenuRequested`; Main.qml
   shows *Move to plate*, Duplicate and Delete.
6. **Viewport and switching:** the renderer keeps GPU buffers per mesh. Switching hides the other plate's items; the
   buffers of meshes of any plate in the project are kept (released only when no plate uses the mesh), so a switch is
   an item list change, no vertex upload. Measured by `vertexUploads()` and a timed switch in the self-test.
7. **Slicing:** `SliceController` slices `scene.objects()` (active plate) and the active plate's settings; switching
   changes the fingerprint, so the result becomes outdated and auto-slicing in the Slice mode slices again.
8. **Export all plates:** a small state machine in `SliceController` over the plates with models: make the plate
   active, slice it with the normal slice job (islands included, so the checks are those of the Checks section),
   take `exportWarnings()`, write it with the normal export job (`QSaveFile`: a cancelled write leaves no file), go to
   the next plate; at the end restore the plate that was active. A modal progress popup blocks editing meanwhile;
   automatic slicing is paused (`scheduleAuto` returns while it runs). A plate whose current result matches is
   written without slicing again. Rejected: snapshots sliced in a worker without switching — supports, their raft and
   braces are built by `SupportController` from the active plate (incremental chunk caches on the GUI thread); doing
   that for inactive plates would duplicate it. Switching costs no upload (decision 6), so the visible switch is cheap.
9. **File names:** `fileBaseFor(plate)` = first model's base name, plus `_` + sanitized plate name when there is more
   than one plate; used by `suggestedFileName()` and the export-all job.
10. **Project format 2:** `plates: [{name, supportPlate, models: [...]}]`, `activePlate`; a version 1 file becomes one
    plate "Plate 1". `summary.plates` added. Older builds refuse version 2 by their existing version check.

**Threading:** switching, renaming, moving are O(objects) on the GUI thread. Export all slices and writes with the
existing worker jobs (each plate can take seconds); the GUI thread only switches plates and receives progress.

**Performance targets:** switching plates ≤ 100 ms with 2 M triangles in total and no vertex upload (self-test logs
the time and checks `vertexUploads()`); export all: per plate the slicing budget of `slicing` plus the write, no UI
stalls (the self-test checks the GUI thread keeps processing timers while it runs).

## Risks / Trade-offs

- [Many readers assume one plate, e.g. `replaceAll`, recovery copies, Home previews] → the project and recovery code
  move to `plates()`; Home previews and the thumbnail use the active plate; a grep for `objects()` in `src/app` and
  `src/project` is part of the tasks.
- [Undo making another plate active may surprise] → that is the spec'd behaviour (shows what was undone).
- [Checks factored out of `SliceController`] → existing `--self-test-export-checks` guards the behaviour.
- [Export all with many plates takes long] → progress per plate and cancel; files already written stay.
