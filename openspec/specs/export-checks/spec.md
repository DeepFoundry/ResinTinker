# export-checks Specification

## Purpose
Checks of the slice result and the scene shown before export in the Slice mode, with navigation to where each problem is fixed.

## Requirements

### Requirement: Checks section
The Slice panel SHALL show a *Checks* section above *Export…* while a slice result exists. It SHALL list, in this
order, each with ✓ when clean or ⚠ with a count: models outside the build volume (parts outside are cut), unsupported
islands (detected on the current slice with the minimum island size from the View block), closed cavities in
hollowed models, invalid supports (not sliced) and steep supports. The list SHALL follow the current result and scene:
it SHALL update when a new result arrives or when models, supports or the minimum island size change, and while the
result is outdated or being made it SHALL show the last values dimmed. A click on a warning SHALL switch to the mode
where it is fixed and point at the first problem: Transform with the first model outside the volume selected; Supports
with the first island framed; Hollow with the first closed cavity framed; Supports with the invalid or steep supports
selected.

#### Scenario: Clean model
- **WHEN** a model on the plate with supports holding every island is sliced
- **THEN** every check shows ✓

#### Scenario: Unsupported island
- **WHEN** the asymmetric sphere is lifted without supports and sliced
- **THEN** the islands check shows ⚠ with at least one island, and a click on it switches to the Supports mode and
  frames the lowest island

#### Scenario: Model outside the volume
- **WHEN** a model is moved partly beyond the plate edge and sliced
- **THEN** the volume check shows ⚠ 1, and a click on it switches to the Transform mode with that model selected

#### Scenario: Minimum size change
- **WHEN** the user raises the minimum island size in the View block after slicing
- **THEN** the islands count updates without slicing again

### Requirement: Islands on every slice
Every real slice SHALL detect islands in the background as part of the slicing job, before the result is shown, using
the minimum island size from the View block. The Supports mode's automatic check SHALL adopt these islands together
with the slice when the slice is current, and the Slice mode SHALL adopt the check's islands with its slice. Island
detection SHALL add at most 0.5 s to the slicing of a 2-million-triangle model at 0.05 mm layers on the reference
machine.

#### Scenario: Shared both ways
- **WHEN** the user slices in the Slice mode and switches to Supports with Islands on
- **THEN** the islands are shown at once, without another slice or detection

### Requirement: Island list
The islands row of the Checks section SHALL have an expander when it has islands. Expanded, it SHALL list the islands
of the current result bottom first (then by X), each with its layer number, height in mm and area in mm², and SHALL
offer ◀ and ▶ buttons that pick the previous and next island in that order. The list SHALL stay responsive with
thousands of islands. A click on an island (or a step with ◀ ▶) SHALL switch the Slice mode to the Layers preview, go
to the island's layer and centre the view on the island, zooming in so that it is easy to see when the view is
zoomed out. A click on the row itself, outside the expander, SHALL keep going to the Supports mode with the first
island framed. The list SHALL follow the islands of the current result (new result, minimum island size change).

#### Scenario: Jump to an island
- **WHEN** the asymmetric sphere is lifted without supports and sliced, and the user expands the islands row and
  clicks the first island
- **THEN** the Layers preview is shown at that island's layer, centred on the island

#### Scenario: Step through islands
- **WHEN** the island list has three islands, the first one is picked and the user presses ▶ twice
- **THEN** the third island is picked and the preview shows its layer, centred on it

#### Scenario: Row click still goes to Supports
- **WHEN** the user clicks the islands row outside its expander
- **THEN** the Supports mode is shown with the first island framed, as before

#### Scenario: Minimum size change
- **WHEN** the list is expanded and the user raises the minimum island size so that one island is no longer counted
- **THEN** the list loses that island without slicing again
