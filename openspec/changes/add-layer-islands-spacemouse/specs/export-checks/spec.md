## ADDED Requirements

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
