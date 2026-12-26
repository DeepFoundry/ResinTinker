## MODIFIED Requirements

### Requirement: Model list
The Plates block of the right panel SHALL show the project's plates as a tree: a row per plate (its name and the
number of models on it) with the plate's models listed below it in the order they were added. The active plate's row
SHALL be marked. Each model row SHALL show the model name, a warning marker when the model is outside the build
volume, the supports marker, and a delete button. The block SHALL provide buttons to add a plate, to delete the active
plate and to clear the active plate ("Clear plate"). A plate without models SHALL show a hint on how to add models.

#### Scenario: Out-of-volume marker
- **WHEN** a model is moved partly off the plate
- **THEN** its row shows a warning marker

#### Scenario: Empty plate
- **WHEN** no model is on the active plate
- **THEN** the plate shows a hint on how to add models and "Clear plate" is disabled

#### Scenario: Two plates in the tree
- **WHEN** the project has "Plate 1" with two models and "Plate 2" with one, and Plate 2 is active
- **THEN** the block lists both plates with their models below them, and Plate 2's row is marked active

### Requirement: Scene history
Adding (including loading a file), deleting, duplicating, arranging, every transform action, adding, deleting and
renaming a plate, renaming a model and moving models to another plate SHALL be steps of one project-wide undo/redo
history (`Ctrl+Z`, `Ctrl+Shift+Z`, `Ctrl+Y` on Windows, *Edit → Undo/Redo*). Undo and redo SHALL restore model
placements exactly. Undoing or redoing a step SHALL make active the plate that was active when the step was made.
Selection changes and switching the active plate SHALL NOT be undo steps; after undo or redo, models that no longer
exist are removed from the selection.

#### Scenario: Undo adding a model
- **WHEN** the user opens a file and then presses `Ctrl+Z`
- **THEN** the new model is removed from the plate and the previously present models are unchanged

#### Scenario: Undo a transform of another model
- **WHEN** the user rotates model A, selects model B and presses `Ctrl+Z`
- **THEN** model A returns to its previous orientation

#### Scenario: Undo on another plate
- **WHEN** the user moves a model on Plate 1, makes Plate 2 active and presses `Ctrl+Z`
- **THEN** Plate 1 becomes active and the model returns to where it was

## ADDED Requirements

### Requirement: Plates
A project SHALL hold one or more plates, each with a name, its models and its raft and lift settings. A new project
SHALL have one plate, "Plate 1". Adding a plate SHALL create an empty plate named "Plate N" (N one more than the
highest number in the existing "Plate N" names) and make it active. Deleting the active plate SHALL remove it with its
models, after a confirmation when it has models, and make the previous plate active; the last plate SHALL NOT be
deletable. Plates SHALL keep the order in which they were added.

#### Scenario: Add a plate
- **WHEN** the project has "Plate 1" and the user adds a plate
- **THEN** an empty "Plate 2" appears below it and becomes active

#### Scenario: Delete a plate with models
- **WHEN** the active plate has two models and the user deletes it and confirms
- **THEN** the plate and its models are gone, the previous plate is active, and `Ctrl+Z` brings both back

#### Scenario: Last plate
- **WHEN** the project has one plate
- **THEN** deleting a plate is not possible

### Requirement: Active plate
Exactly one plate SHALL be active. A click on a plate row SHALL make it active. The viewport SHALL show only the active
plate's models, and every operation SHALL act on the active plate only: adding models, selection (including select
all), transforms, duplicate, delete, arrange, clear, hollowing, supports, raft and lift settings, slicing, the island
check, the checks before export and export. Switching the active plate SHALL clear the selection and SHALL NOT upload
model meshes that were already uploaded for any plate of the project; it SHALL show the plate within 100 ms for
plates of up to 2 million triangles in total on the reference machine.

#### Scenario: Switch plates
- **WHEN** Plate 1 has a mug and Plate 2 has a bracket, and the user clicks Plate 2's row
- **THEN** the viewport shows only the bracket, and Select all selects only the bracket

#### Scenario: Slice the active plate
- **WHEN** Plate 2 is active and the user enters the Slice mode
- **THEN** only Plate 2's models are sliced

#### Scenario: New models go to the active plate
- **WHEN** Plate 2 is active and the user opens an STL file
- **THEN** the model is added to Plate 2 at a free spot

### Requirement: Move models to another plate
The context menu of a model, in the Plates list and in the viewport, SHALL offer *Move to plate* with every other
plate and *New plate*. It SHALL move the selected models (the clicked one when it is not selected) to that plate,
keeping their placement, supports and hollowing, in one undo step; the active plate SHALL stay active. *New plate*
SHALL first add a plate named as when adding one.

#### Scenario: Move keeps the position
- **WHEN** the user moves a model at X 20, Y −10 from Plate 1 to Plate 2 and makes Plate 2 active
- **THEN** the model is on Plate 2 at X 20, Y −10 with its supports, and it is no longer on Plate 1

#### Scenario: Move to a new plate
- **WHEN** two models are selected and the user picks *Move to plate → New plate*
- **THEN** a new plate holds both models, and Plate 1 stays active without them

### Requirement: Rename plates and models
A double-click or F2 on a plate row or a model row SHALL edit its name in place; Enter or leaving the field SHALL
apply it as one undo step, Escape SHALL cancel. An empty or whitespace-only name SHALL keep the previous name. Plate
names need not be unique.

#### Scenario: Rename a plate
- **WHEN** the user double-clicks "Plate 2", types "Brackets" and presses Enter
- **THEN** the row shows "Brackets", and `Ctrl+Z` brings back "Plate 2"

#### Scenario: Rename a model
- **WHEN** the user presses F2 on the model row "isco_adapter.stl", types "adapter" and presses Enter
- **THEN** the row shows "adapter"

#### Scenario: Empty name
- **WHEN** the user clears the name field and presses Enter
- **THEN** the previous name stays
