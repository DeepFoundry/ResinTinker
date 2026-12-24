## MODIFIED Requirements

### Requirement: View block
The left panel SHALL contain a View block with a row per display category — Models, Plate (grid and build volume
outline), Raft, Support stems (stems, joints, bases and model-to-model ends), Support tips and Drain holes — each with a
three-state switch: visible, semi-transparent or hidden. The block SHALL provide one transparency slider (opacity
of semi-transparent categories, 10–90 %, default 35 %), an Overhangs switch with an angle (in the Supports mode,
highlight downward model faces whose slope from the horizontal is below the angle, as in PrusaSlicer's support
threshold; on by default, 45°, 10–80°; the slope SHALL come from each face's exact normal, so long thin
triangles are tinted like the rest of their face, and faces within 0.1° of the angle SHALL NOT be tinted), an
Islands switch (automatic island check; on by default) with the minimum island size in pixels (smaller regions are
ignored as anti-aliasing specks; default 2, 1–100), a
Trapped resin switch (automatic closed-cavity check in the Hollow mode; on by default), a Section under the cursor
switch (the section outline and area at the hovered height, in every mode; on by default).
The settings SHALL apply immediately and persist between runs; they SHALL NOT be stored in project files.

#### Scenario: Hide the raft
- **WHEN** the user sets Raft to hidden
- **THEN** rafts are not drawn, stems and tips stay visible, and the next run starts with the raft hidden

#### Scenario: Semi-transparent model
- **WHEN** the user sets Models to semi-transparent
- **THEN** the models are drawn with the chosen opacity and the supports behind and inside them are visible through them

#### Scenario: Transparency slider
- **WHEN** the user moves the transparency slider
- **THEN** every semi-transparent category changes its opacity at once and the visible/hidden ones do not change

#### Scenario: Overhang highlight
- **WHEN** Overhangs is on with 45° in the Supports mode
- **THEN** the bottom of a sphere is tinted, its sides above the 45° line and its top are not, and no vertex buffer is uploaded

#### Scenario: Thin triangles in a face looking up
- **WHEN** Overhangs is on and a model's top face is made of long thin triangles (0.00005 mm wide, 6 mm long)
- **THEN** none of them is tinted

#### Scenario: Face at the angle
- **WHEN** Overhangs is on with 45° and a model has a 45° chamfer made of many triangles
- **THEN** none of its triangles is tinted

#### Scenario: Minimum island size
- **WHEN** the user raises the minimum island size from 2 to 20 pixels
- **THEN** the island check reruns and islands smaller than 20 pixels are no longer listed

#### Scenario: Overhang angle
- **WHEN** the user lowers the angle to 30°
- **THEN** a smaller part of the sphere bottom (only the flatter faces) is tinted in the next frame

#### Scenario: Turn off the trapped resin check
- **WHEN** the user turns Trapped resin off in the Hollow mode
- **THEN** a running check is cancelled, the closed cavity list is hidden, and real slices still report closed cavities in the Slice panel

#### Scenario: Section switch
- **WHEN** the user turns off Section under the cursor
- **THEN** no section outline or label is drawn while hovering a model, and the next run starts with it off

## ADDED Requirements

### Requirement: Camera block
The common panel SHALL contain a Camera block below the View block with the Fit and Reset view commands, the SpaceMouse status and two switches, both on by default and remembered between runs: Mouse (camera control with the mouse) and SpaceMouse (camera control with the SpaceMouse). With Mouse off, mouse drags and the double-click orbit center SHALL NOT move the camera, the wheel SHALL still zoom, and every left press and release SHALL count as a click even if the cursor moved. With SpaceMouse off, SpaceMouse motion and its buttons SHALL be ignored.

#### Scenario: Place supports while flying with the SpaceMouse
- **WHEN** Mouse is off and the user clicks a model in the Supports mode, moving the cursor a few pixels during the click, while turning the view with the SpaceMouse
- **THEN** the support is placed, and the view follows only the SpaceMouse

#### Scenario: Wheel with Mouse off
- **WHEN** Mouse is off and the user turns the wheel over the model
- **THEN** the view zooms as usual

#### Scenario: SpaceMouse off
- **WHEN** SpaceMouse is off and the cap is pushed
- **THEN** the camera does not move, and the switches keep their state after a restart
