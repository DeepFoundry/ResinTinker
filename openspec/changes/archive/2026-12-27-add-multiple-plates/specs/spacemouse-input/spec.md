## ADDED Requirements

### Requirement: Stale motion guard
The 3D view SHALL stop SpaceMouse motion when no motion event has arrived for 2 s while the last state still moves
the camera (a lost release event), and log it. Fit and Reset view SHALL also stop any SpaceMouse motion in progress.
Simulated states (self-tests) are not stopped by the guard.

#### Scenario: Lost release event
- **WHEN** the last SpaceMouse event pushes forward and no further event arrives
- **THEN** the camera stops moving after 2 s at most

#### Scenario: Reset view stops it
- **WHEN** the camera keeps moving from a SpaceMouse state and the user clicks Reset view
- **THEN** the view is reset and stays put until the next SpaceMouse event
