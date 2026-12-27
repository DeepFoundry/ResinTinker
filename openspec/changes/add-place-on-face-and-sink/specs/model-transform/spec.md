## MODIFIED Requirements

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

## ADDED Requirements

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
