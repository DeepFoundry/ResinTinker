## MODIFIED Requirements

### Requirement: Export flow
After slicing, the Slice panel SHALL offer *Export…* (disabled while slicing — automatic slicing included — and without a current result). When any check other than steep supports shows a warning, *Export…* SHALL first ask for confirmation, listing the warnings, with "Export anyway" and "Cancel"; Cancel SHALL write nothing. It SHALL then open a save dialog proposing the first model's name with the printer's extension — followed by `_` and the active plate's name when the project has more than one plate, with characters not allowed in file names replaced by `_` —, write the file in the background with progress and cancellation (a cancelled export leaves no file), and report success with the file name and size, or a readable error. Export SHALL be refused, with a message naming the format, when the current printer's output format is not in the output format registry.

#### Scenario: Export
- **WHEN** the user slices the mug and clicks *Export…* and confirms `leaf_mug.pwma`
- **THEN** the file is written and the panel shows "Saved leaf_mug.pwma (… MB)"

#### Scenario: Unsupported format
- **WHEN** the current printer profile says `goo`
- **THEN** *Export…* is disabled and the panel explains that `.goo` files cannot be written yet

#### Scenario: Export with warnings
- **WHEN** the slice has an unsupported island and the user clicks *Export…*
- **THEN** a confirmation lists "1 unsupported island"; "Export anyway" opens the save dialog and "Cancel" writes
  nothing

#### Scenario: Steep supports only
- **WHEN** the only warning is steep supports
- **THEN** *Export…* opens the save dialog without a confirmation

#### Scenario: Name with several plates
- **WHEN** the project has two plates and the active plate "Brackets" starts with the model `leaf_mug.stl`
- **THEN** the save dialog proposes `leaf_mug_Brackets.pwma`

## ADDED Requirements

### Requirement: Export all plates
With more than one plate, the Slice panel SHALL offer *Export all plates…*. It SHALL ask for a folder, then slice
every plate with models in order, in the background with the current printer and resin and each plate's raft,
lift and own lift and speed, run the checks on each slice, and write one file per plate named as *Export…* would propose for that plate.
When files with these names exist, it SHALL ask once before replacing them. It SHALL show progress ("Plate 2 of 3:
slicing" / "writing"), keep the app responsive, and be cancellable: a cancel stops at once, removes the file being
written and keeps the files already written. Plates without models SHALL be skipped. At the end it SHALL report every
written file with its size, the skipped plates and, per plate, the checks that warned; warnings SHALL NOT stop the
export. While it runs, a progress window SHALL block editing; each plate is sliced as the active plate in turn, and
at the end (or on cancel) the plate that was active before SHALL be active again.

#### Scenario: Two plates
- **WHEN** the project has "Plate 1" with the mug and "Brackets" with a bracket, and the user picks a folder
- **THEN** `leaf_mug_Plate 1.pwma` and `bracket_Brackets.pwma` are written there and the report lists both

#### Scenario: Warning on one plate
- **WHEN** one plate has an unsupported island
- **THEN** its file is still written and the report shows "1 unsupported island" under that plate

#### Scenario: Cancel
- **WHEN** the user cancels while the second of three plates is being written
- **THEN** the first file stays, the second is removed and the third is not written

#### Scenario: Empty plate skipped
- **WHEN** one of three plates has no models
- **THEN** two files are written and the report says the empty plate was skipped
