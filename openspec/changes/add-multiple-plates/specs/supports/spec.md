## ADDED Requirements

### Requirement: Raft and lift per plate
The Raft and lift settings (raft enabled, merged/separate, height, margin, chamfer, lift, raft gap) SHALL belong to
each plate: the Supports panel SHALL show and edit the active plate's values, a new plate SHALL start with the values
of the plate that was active when it was added, and moving models to another plate SHALL apply that plate's raft and
lift to them (re-applying the lift to models with supports).

#### Scenario: Different lift per plate
- **WHEN** Plate 1 has lift 5 mm, the user makes Plate 2 active and sets its lift to 0
- **THEN** models with supports on Plate 2 stand on the plate, Plate 1's stay lifted by 5 mm, and switching back
  shows lift 5 mm in the panel

#### Scenario: Moved model takes the plate's lift
- **WHEN** a model with supports is moved from Plate 1 (lift 5 mm) to Plate 2 (lift 0)
- **THEN** on Plate 2 it stands on the plate with its supports on Plate 2's raft
