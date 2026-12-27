## ADDED Requirements

### Requirement: Lift and speed per plate
The Slice panel SHALL offer *Own lift and speed for this plate* (off by default), applying to the active plate.
Turning it on SHALL copy the current values of the lift and retract fields (bottom and normal layers: lift height and
speed, lift 2 height and speed, retract speed, retract 2 height and speed) from the resin as it is now, edits
included, into the plate; while it is on, those fields SHALL show and edit the plate's values, marked as the plate's,
and slicing, time estimates and export of that plate SHALL use them in place of the resin's (options the printer does
not support still follow the printer profile). Exposure, light-off delays, layer settings and size compensation
SHALL stay the resin's. Turning it off SHALL return the plate to the resin's values. Changing the switch or a plate
value SHALL be one undo step and SHALL mark the project modified; the values SHALL be stored in the project, copied to
a new plate from the active plate, and never written into a resin profile by *Save* or *Save as…*. Resin edits made
while the switch is off SHALL not change plates that have it on.

#### Scenario: Slower lift on one plate
- **WHEN** Plate 2 is active, the user turns on *Own lift and speed for this plate* and sets the normal lift speed to
  1 mm/s while the resin has 2 mm/s
- **THEN** Plate 2's estimated time grows, its exported file holds 1 mm/s, Plate 1 still uses 2 mm/s, and the resin
  shows no pending edit

#### Scenario: Switch off
- **WHEN** the user turns the switch off on Plate 2
- **THEN** Plate 2 uses the resin's lift and speeds again, and undo brings back 1 mm/s

#### Scenario: Save as keeps the resin's motion
- **WHEN** the plate overrides the lift speed and the user chooses *Save as…* for the resin
- **THEN** the new profile has the resin's lift speed, not the plate's
