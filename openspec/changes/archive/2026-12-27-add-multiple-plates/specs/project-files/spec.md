## ADDED Requirements

### Requirement: Plates in projects
`project.json` SHALL use format version 2 and store the plates in order, each with its name, its models and its raft
and lift settings, and the index of the active plate. Opening a project SHALL restore the plates and make the saved
active plate active. Version 1 projects SHALL open as one plate "Plate 1" with their models and raft and lift. The
summary SHALL also give the number of plates; the thumbnail SHALL show the active plate. Switching the active plate
alone SHALL NOT mark the project modified.

#### Scenario: Round trip with plates
- **WHEN** the user saves a project with "Plate 1" (two models, lift 5 mm) and "Brackets" (one model, lift 0), with
  Brackets active, and reopens it
- **THEN** both plates come back with their names, models, placements and lifts, and Brackets is active

#### Scenario: Version 1 project
- **WHEN** the user opens a project saved by 0.1.0-alpha.6
- **THEN** it shows one plate "Plate 1" with the saved models and raft and lift settings

#### Scenario: Switching is not a change
- **WHEN** the user opens a project with two plates and clicks the other plate's row
- **THEN** the project is not marked modified
