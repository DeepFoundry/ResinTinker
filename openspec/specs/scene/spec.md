# scene Specification

## Purpose
Manages the models on the build plate: adding several models, listing and selecting them, deleting, duplicating and arranging them, with one undo history.

## Requirements

### Requirement: Several models on the plate
The system SHALL hold any number of models on the build plate at the same time. Each model SHALL have its own placement (transform and unit) and a display name taken from its file name.

#### Scenario: Two models
- **WHEN** the user opens one STL file and then another
- **THEN** both models are on the plate and both appear in the model list

### Requirement: Placement of added models
A newly added model SHALL be placed resting on the plate at a free spot: the position closest to the plate center where its footprint, enlarged by the arrange spacing, does not overlap the footprints of the models already on the plate. When no such spot exists on the plate, it SHALL be placed at the plate center.

#### Scenario: Second model does not overlap
- **WHEN** a model is on the plate center and a second, smaller model is added
- **THEN** the second model is placed next to the first one without overlapping it

#### Scenario: Plate is full
- **WHEN** there is no free spot on the plate for a new model
- **THEN** the model is placed at the plate center and the user can move or arrange it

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

### Requirement: Selection
The user SHALL be able to select models by clicking them in the viewport or in the list. A plain click SHALL select only the clicked model; Ctrl+click SHALL toggle a model in the selection; Shift+click in the list SHALL select the range from the last clicked row; Ctrl+A SHALL select all models; Esc and a click on empty space in the viewport SHALL clear the selection. A click SHALL only select when the pointer moved less than 4 pixels between press and release, so that dragging still navigates. A newly added or duplicated model SHALL become the selection.

#### Scenario: Click in the viewport
- **WHEN** the user clicks a model in the viewport without dragging
- **THEN** that model becomes the only selected model and is highlighted in the viewport and in the list

#### Scenario: Drag does not select
- **WHEN** the user drags with the orbit button starting on a model
- **THEN** the view orbits and the selection does not change

#### Scenario: Multiple selection
- **WHEN** the user Ctrl+clicks a second model
- **THEN** both models are selected

#### Scenario: Clear selection
- **WHEN** the user clicks empty space in the viewport or presses Esc
- **THEN** no model is selected

### Requirement: Delete models
The system SHALL delete the selected models with the Delete key or *Edit → Delete* (in the Supports and Hollow modes these remove the selected supports or drain holes instead, never models) and, in the Transform mode only, with X, delete a single model with its row's delete button, and remove all models with "Clear plate". Deleting SHALL be undoable.

#### Scenario: Delete key
- **WHEN** two models are selected and the user presses Delete
- **THEN** both models are removed from the plate and the list

#### Scenario: Undo clear plate
- **WHEN** the user presses "Clear plate" and then `Ctrl+Z`
- **THEN** all models are back with their previous placements

#### Scenario: X deletes the selected model
- **WHEN** a model is selected in the Transform mode and the user presses X
- **THEN** the model is removed, and Ctrl+Z brings it back

#### Scenario: X does not delete models in other modes
- **WHEN** a model is selected in the Hollow or Supports mode with no drain hole or support selected and the user presses X
- **THEN** nothing is removed

### Requirement: Duplicate models
The system SHALL duplicate the selected models with `Ctrl+D` or *Edit → Duplicate*. A copy SHALL have the same orientation, scale and unit as its original, SHALL be placed at a free spot like a newly added model, and SHALL share the original's mesh data instead of copying it.

#### Scenario: Duplicate a model
- **WHEN** one model is selected and the user presses `Ctrl+D`
- **THEN** a second, identically oriented and scaled copy appears next to it, is selected, and memory use grows by much less than the model's mesh size

### Requirement: Arrange
The "Move" section of the Transform panel SHALL provide an "Arrange" button and a spacing field next to it (the arrange spacing from Preferences; editing it there changes and saves that preference). "Arrange" SHALL be available whenever models are on the plate, regardless of the selection, and SHALL lay out all models on the plate in rows, ordered by decreasing footprint depth, keeping the configured spacing between footprints and between footprints and the plate edge, without changing orientation or scale. The arrangement SHALL be centered on the plate. Models that do not fit SHALL be placed in further rows beyond the plate (and so be marked as outside the build volume).

#### Scenario: Arrange without a selection
- **WHEN** two models are on the plate and none is selected
- **THEN** "Arrange" and its spacing field in the Move section are enabled

#### Scenario: Arrange several models
- **WHEN** four small models overlap at the plate center and the user presses "Arrange"
- **THEN** the models are placed in rows on the plate with the configured spacing and none of them overlap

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

### Requirement: Multi-model performance
On the reference machine, with 20 models of 1,000,000 triangles each on the plate (or duplicates of one), orbiting the view SHALL keep at least 60 frames per second, and duplicating a model SHALL complete within one frame without copying mesh data.

#### Scenario: Twenty large models
- **WHEN** 20 models of 1,000,000 triangles are on the plate and the user orbits the view on the reference machine
- **THEN** the frame rate stays at or above 60 FPS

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
SHALL first add a plate named as when adding one. Dragging a model row onto another plate's row, or onto the
add-plate button for a new plate, SHALL do the same move, for models of the active plate (the selection when the row
is selected) and of inactive plates (that model) alike; the active plate SHALL stay active. The target under the
cursor SHALL be highlighted; a drop on the model's own plate or elsewhere SHALL change nothing. While the cursor is
near the top or bottom edge of the list during a drag, the list SHALL scroll.

#### Scenario: Move keeps the position
- **WHEN** the user moves a model at X 20, Y −10 from Plate 1 to Plate 2 and makes Plate 2 active
- **THEN** the model is on Plate 2 at X 20, Y −10 with its supports, and it is no longer on Plate 1

#### Scenario: Drag a model to another plate
- **WHEN** the user drags the selected model's row from Plate 1 onto the "Plate 2" row and releases it
- **THEN** the model is on Plate 2 at the same position, Plate 1 stays active, and `Ctrl+Z` brings it back

#### Scenario: Drag from an inactive plate
- **WHEN** Plate 2 was just added (active, empty) and the user drags a model row of Plate 1 onto the "Plate 2" row
- **THEN** the model is on Plate 2 at the same position and Plate 2 stays active

#### Scenario: Scroll while dragging
- **WHEN** the plate list is longer than its area and the user holds a dragged row near its bottom edge
- **THEN** the list scrolls down until the end, and releasing over a plate row moves the model there

#### Scenario: Drag to a new plate
- **WHEN** the user drags a model row onto the add-plate button
- **THEN** a new plate holds the model, and one undo removes the plate and brings the model back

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

### Requirement: Hide models
Each model row in the Plates list, of the active plate and of the other plates, SHALL have an eye button next to Delete that hides or shows the model. A hidden model SHALL keep its place on its plate and in the list (its name struck through and dimmed) but SHALL NOT be drawn, picked in the viewport, sliced, exported, checked (build volume, islands) or used for support placement; its supports and drain holes SHALL be hidden and left out with it. Hiding SHALL remove the model from the selection and Select all SHALL skip hidden models. Hiding and showing SHALL be one undo step each and mark the project modified; the hidden state SHALL be saved in the project (an older build opens such a project with the model shown). A plate whose models are all hidden SHALL slice to nothing ("all models are hidden") and Export all SHALL skip it; file names SHALL use the first shown model. While the active plate has hidden models, the Checks section of the Slice mode SHALL show a warning with their count, which the export confirmation lists and whose click opens the Transform mode; without hidden models the row is not shown.

#### Scenario: Reprint part of a plate
- **WHEN** two of five models failed in a print and the user hides the three good ones and slices
- **THEN** the slice and the exported file contain only the two shown models with their supports

#### Scenario: Show again
- **WHEN** the user presses the eye of a hidden model
- **THEN** the model is drawn again without a new vertex upload, and the slice is outdated

#### Scenario: Undo
- **WHEN** the user hides a model and presses Ctrl+Z
- **THEN** the model is shown again

#### Scenario: Warning before export
- **WHEN** a model of the active plate is hidden and the user exports
- **THEN** Checks shows "1 hidden model(s) on this plate: not sliced or exported" and the export asks for confirmation
