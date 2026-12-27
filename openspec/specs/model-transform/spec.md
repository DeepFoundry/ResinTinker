# model-transform Specification

## Purpose
Lets users place a model on the build plate: move, rotate and scale it, choose its units, undo changes and see when it leaves the build volume.

## Requirements

### Requirement: Base state and current transform
The system SHALL keep, for each model on the plate, a base state and a current transform on top of it consisting of a rotation, a scale and a position. Rotation and scale SHALL be applied around the center of the model's bounding box, rotation around the plate axes and scale along the plate axes. After loading, the base state is the model as stored in the file (in the chosen units) and the current transform is identity rotation, 100% scale, resting on the plate at the spot chosen when it was added. The Transform panel SHALL show and edit the placement of the single selected model.

#### Scenario: Freshly loaded model
- **WHEN** a model has been loaded onto an empty plate
- **THEN** the rotation fields show 0°, the scale fields show 100%, X and Y show 0 mm and the model rests on the plate

#### Scenario: Placement per model
- **WHEN** the user rotates model A, then selects model B
- **THEN** the panel shows B's own values and A keeps its rotation

### Requirement: Move
The Transform panel SHALL provide a "Move" section with X, Y and Z fields in millimeters. X and Y SHALL be the center of the model's bounding box footprint relative to the plate center; Z SHALL be the height of the model's lowest point above the plate. The section SHALL provide a "Center" button (X = Y = 0), a "Drop to plate" button (Z = 0) and a "Keep on plate" option, enabled by default, which keeps Z at 0 after every rotation and scale and disables the Z field. With "Keep on plate" off, Z SHALL accept negative values down to the model's height minus one layer height (the model is sunk below the plate); lower values SHALL be limited to that.

#### Scenario: Enter a position
- **WHEN** the user enters 20 in the X field and confirms
- **THEN** the model moves so that its footprint center is 20 mm to the right of the plate center

#### Scenario: Keep on plate
- **WHEN** "Keep on plate" is enabled and the user rotates the model
- **THEN** the model's lowest point stays on the plate and Z shows 0

#### Scenario: Lift the model
- **WHEN** the user disables "Keep on plate" and enters 5 in the Z field
- **THEN** the model's lowest point is 5 mm above the plate

#### Scenario: Sink the model
- **WHEN** the user disables "Keep on plate" and enters −2 in the Z field of a 30 mm tall model
- **THEN** the model's lowest point is 2 mm below the plate

#### Scenario: Below the plate
- **WHEN** the user enters −40 for a 30 mm tall model with 0.05 mm layers
- **THEN** Z is limited to −29.95

### Requirement: Rotate
The Transform panel SHALL provide a "Rotate" section with X, Y and Z angle fields in degrees, showing the rotation of the current transform relative to the base state, applied in the order X, then Y, then Z around the plate axes, each in the range (−180°, 180°]. Each axis SHALL have − and + buttons that rotate the model by the rotation step around that plate axis; the step SHALL be editable and default to 45°, with presets 90°, 45° and 15°. After a quick rotation or a gizmo turn the fields SHALL show, of the angle triples giving the same orientation, the one closest to the angles before it (at Y ±90° the X angle stays), so that turning about one axis changes mainly that axis' field.

#### Scenario: Quick rotation
- **WHEN** the user presses "+" next to X twice with the default step
- **THEN** the model turns 90° around the plate X axis and the X field shows 90

#### Scenario: Quick rotation after other rotations
- **WHEN** the model is already rotated and the user presses a quick rotation button
- **THEN** the model turns around the plate axis (not its own axis) by the step, and the angle fields show the resulting combined rotation

#### Scenario: Turning about one axis reads naturally
- **WHEN** the model has no rotation and the user presses "−" next to Y with the step 90° twice
- **THEN** the fields show X 0, Y 180, Z 0 (not X 180, Y 0, Z 180)

#### Scenario: Enter an angle
- **WHEN** the user enters 30 in the Z field and confirms
- **THEN** the model's orientation becomes the base orientation turned by the X and Y field angles and then 30° around the plate Z axis

### Requirement: Scale
The Transform panel SHALL provide a "Scale" section with, per axis, a percent field and a size field in millimeters showing the model's bounding box size along the plate axis. Editing either field SHALL update the other. With "Proportional" enabled (the default) a change on one axis SHALL scale all axes by the same factor. Scale factors SHALL be limited to the range 1%–10000%.

#### Scenario: Proportional scale
- **WHEN** "Proportional" is on and the user enters 200 in the X percent field
- **THEN** the model doubles in size along all axes and all percent fields show 200

#### Scenario: Size in millimeters
- **WHEN** the user enters a size in the Z millimeter field with "Proportional" off
- **THEN** only the Z scale changes so that the model's height equals the entered size

#### Scenario: Scale keeps the footprint center
- **WHEN** the model is scaled
- **THEN** its X and Y position stay the same, and with "Keep on plate" it still rests on the plate

### Requirement: Apply and Reset
The Transform panel SHALL provide an "Apply" button that makes the current rotation and scale part of the base state, after which the rotation fields show 0° and the scale fields show 100% while the model stays exactly where it is. Position SHALL NOT be reset by Apply. A "Reset" button SHALL return rotation and scale to the base state (0°, 100%). Both buttons SHALL be disabled when there is nothing to apply or reset.

#### Scenario: Apply
- **WHEN** the model is rotated 90° around X and scaled to 150% and the user presses "Apply"
- **THEN** the model does not move, the rotation fields show 0°, the scale fields show 100%, and later rotations are measured from the new orientation

#### Scenario: Reset
- **WHEN** the user presses "Reset" after rotating and scaling
- **THEN** the model returns to its base orientation and size and keeps its X/Y position

### Requirement: Model units
The Scale section SHALL let the user choose the unit the model's file coordinates are in: millimeters, centimeters or inches (factor 1, 10 or 25.4 to millimeters). Changing the unit SHALL rescale the model while keeping the percent scale. A newly loaded model SHALL use the default unit from Preferences. When a newly loaded model is smaller than 10 mm along every axis in the chosen unit, and that unit is not inches, the system SHALL show a non-modal hint naming that model and offering to switch it to inches; the hint SHALL be dismissable and SHALL disappear on its own once that model is transformed or deleted, or another model is loaded.

#### Scenario: Switch to inches
- **WHEN** the user selects "inch" for a model that is 3.7 × 2.8 × 3.3 mm in millimeters
- **THEN** the model becomes 94 × 71 × 84 mm (rounded) and the scale fields still show 100%

#### Scenario: Inch hint
- **WHEN** the user loads a model that is smaller than 10 mm along every axis with the default unit "mm"
- **THEN** a hint naming the model and offering "scale ×25.4" appears with buttons to accept or dismiss it, and the model can be used normally while it is shown

### Requirement: Undo and redo
Every transform action (field edit, quick rotation, gizmo drag, Center, Drop to plate, Keep on plate, Apply, Reset, unit change, accepting the inch hint) SHALL be a step of the scene history and so be undoable with `Ctrl+Z` and redoable with `Ctrl+Shift+Z` (also `Ctrl+Y` on Windows), and via *Edit → Undo/Redo*. Consecutive changes of the same field of the same model within 1 second (for example mouse-wheel steps) SHALL merge into one undo step; a gizmo drag SHALL always be one undo step, regardless of its duration.

#### Scenario: Undo a rotation
- **WHEN** the user presses "+90" on X and then `Ctrl+Z`
- **THEN** the model returns to its previous orientation and the fields show the previous values

#### Scenario: Undo Apply
- **WHEN** the user presses "Apply" and then `Ctrl+Z`
- **THEN** the rotation and scale fields show the values from before Apply and the model does not move

#### Scenario: Undo a gizmo drag
- **WHEN** the user rotates the model with the rotate gizmo and then presses `Ctrl+Z`
- **THEN** the model returns to its orientation before the drag

### Requirement: Field input
Transform fields SHALL accept both "." and "," as the decimal separator, SHALL commit on Enter or focus loss, SHALL revert to the current value on Escape or invalid input, and SHALL change by a step with the arrow keys and the mouse wheel while hovered (Move: 1 mm, Rotate: 1°, Scale: 1%; Shift: ×10), and with ▲/▼ arrows inside the field (a click steps once, holding repeats). Every numeric parameter field in the app SHALL behave the same way.

#### Scenario: Comma decimal
- **WHEN** the user types "12,5" in a Move field and presses Enter
- **THEN** the value 12.5 mm is applied

#### Scenario: Invalid input
- **WHEN** the user types text that is not a number and presses Enter
- **THEN** the field shows the current value again and nothing changes

#### Scenario: Step arrows
- **WHEN** the user clicks ▲ on the Move X field
- **THEN** the model moves by 1 mm along X, as with one wheel step

### Requirement: Build volume check
The system SHALL check the transformed model against the printer's build volume (plate width × depth × build height). When any part of the model is outside, the model SHALL be tinted red in the viewport and the Transform panel SHALL show a warning naming the exceeded directions. A model sunk below the plate within the allowed depth SHALL NOT count as outside downwards.

#### Scenario: Model off the plate
- **WHEN** the user moves the model so that it crosses the plate edge
- **THEN** the model is tinted red and the panel shows a warning

#### Scenario: Back inside
- **WHEN** the model is moved back inside the build volume
- **THEN** the tint and the warning disappear

#### Scenario: Sunk model
- **WHEN** the model is sunk 2 mm below the plate and otherwise inside the volume
- **THEN** it is not tinted red and the Checks section shows no volume warning

### Requirement: Transform responsiveness
Transforming the model SHALL NOT rewrite or re-upload its vertex data. On the reference machine, with a 2,000,000-triangle model, the viewport SHALL show the result of a transform edit in the next frame, and the system SHALL compute the transformed bounding box in at most 5 ms.

#### Scenario: Rotate a large model
- **WHEN** the user presses a quick rotation button with a 2,000,000-triangle model loaded
- **THEN** the rotated model is shown without a visible delay and the bounds benchmark stays within 5 ms

### Requirement: Place on face
The Transform mode SHALL offer *Place on face* (key L, and a button in the Rotate section) for the single selected
model. While it is active, every face the model can rest on SHALL be highlighted at once, the face under the cursor
more strongly; such faces are the faces of the model's convex hull, with coplanar facets (within 1°) merged, faces
smaller than 1% of the largest one or narrower than 2% of the model's bounding-box diagonal dropped, and faces dropped on which the model's center of mass does not project
inside the face. A click on a highlighted face SHALL turn the model so that face points straight down, keep its X and
Y position, put it on the plate (Keep on plate on), and leave the tool; this SHALL be one undo step and the rotation
fields SHALL show the resulting rotation. Esc, L or another tool SHALL leave the tool without a change. The faces
SHALL be computed in the background; until they are ready the tool SHALL say so. A model with supports SHALL have its
supports marked as placed before the tilt, as for any tilt.

#### Scenario: Lay a part on a side
- **WHEN** a box standing on its small end is selected, the user presses L and clicks its large side
- **THEN** the box lies on that side on the plate, at the same X and Y, and Ctrl+Z restores the previous orientation

#### Scenario: Concave face not offered
- **WHEN** the model has a flat face inside a recess
- **THEN** that face is not highlighted

#### Scenario: Leave without change
- **WHEN** the tool is active and the user presses Esc
- **THEN** the highlight disappears and the model is unchanged

### Requirement: Lay flat
The Rotate section SHALL offer *Lay flat*, enabled with at least one model selected. It SHALL turn every selected model
onto its largest face as defined for *Place on face*, keep each model's X and Y, put it on the plate, and record one
undo step for all of them.

#### Scenario: Two models
- **WHEN** a tilted box and a cylinder lying on its side are selected and the user clicks *Lay flat*
- **THEN** the box lies on its largest side, the cylinder stands on an end face only if that is larger than any other
  hull face, and one Ctrl+Z restores both

### Requirement: Sinking below the plate
The part of a model below the plate SHALL NOT be printed: slicing SHALL start at the plate, so the first layer is the
model's section at the plate. The viewport SHALL hide the part below the plate and draw the cut as a cap. The
Transform panel SHALL show "Sunk by N mm — the part below the plate is not printed" while the selected model is sunk.
Adding the first support to a sunk model SHALL lift it to the raft as today. Projects SHALL store the negative height.

#### Scenario: Flat start for an uneven bottom
- **WHEN** a model with a 1 mm uneven bottom is sunk by 1 mm and sliced
- **THEN** the first layer is the model's full section 1 mm above its lowest point, and no layer shows the part below

#### Scenario: Project round trip
- **WHEN** a project with a model sunk by 2 mm is saved and opened again
- **THEN** the model is still 2 mm below the plate
