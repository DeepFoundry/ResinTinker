## ADDED Requirements

### Requirement: SpaceMouse in the layer preview
While the Layers preview is shown, the SpaceMouse SHALL navigate the 2D layer view instead of the 3D camera: sliding
the cap pans the layer and pushing/pulling it zooms around the view's centre, smoothly and with speed proportional to
deflection, using the Preferences mapping (navigation mode, per-axis inversion, sensitivity, translation speed, dead
zone). Tilt and twist SHALL do nothing. The first two device buttons SHALL fit the layer to the view. The 3D camera
SHALL NOT move while the preview is shown. With the SpaceMouse switched off in the Camera block the preview SHALL
ignore the device as the 3D view does.

#### Scenario: Pan and zoom a layer
- **WHEN** the preview is shown and the user slides the cap to the right, then pushes it down
- **THEN** the layer moves sideways while the cap is deflected, then zooms, without rotating

#### Scenario: Rotation ignored
- **WHEN** the preview is shown and the user only twists or tilts the cap
- **THEN** the layer view does not change

#### Scenario: 3D view unchanged
- **WHEN** the user navigates the preview with the SpaceMouse and switches back to the 3D view
- **THEN** the 3D camera is where it was before

#### Scenario: Fit button
- **WHEN** the preview is zoomed in and the user presses the first SpaceMouse button
- **THEN** the layer fits the view

#### Scenario: Switched off
- **WHEN** the SpaceMouse is switched off in the Camera block and the user moves the cap over the preview
- **THEN** the layer view does not change
