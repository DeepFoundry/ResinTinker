## ADDED Requirements

### Requirement: Islands in the layer preview
The Layers preview SHALL mark each island of the current result on the layer where it appears with a ring around its
centre, sized from its area and never smaller than a fixed number of screen pixels so that tiny islands stay visible
at any zoom. The picked island (from the Checks list or by stepping) SHALL be drawn brighter than the others. Islands
SHALL NOT be marked on the layers above the one where they appear. The layer slider SHALL show a tick at every layer
that has islands. In the Layers preview `]` SHALL pick the next island and `[` the previous one in the order of the
Checks list (with none picked: the first island at or above the current layer, or the last one below it), going to
its layer and centring on it. Markers and ticks SHALL follow island detection on the current result (minimum size
change included) and SHALL NOT cause a re-slice.

#### Scenario: Ring on the island layer
- **WHEN** the lifted asymmetric sphere is sliced without supports and the preview shows the lowest island's layer
- **THEN** a ring is drawn around the island, and on the next layer up it is gone

#### Scenario: Ticks on the slider
- **WHEN** a result has islands on layers 0 and 40 of 100
- **THEN** the layer slider shows ticks at those two layers and nowhere else

#### Scenario: Next island key
- **WHEN** the preview shows layer 10, islands start on layers 0 and 40, none is picked, and the user presses `]`
- **THEN** the island on layer 40 is picked, the preview shows layer 40 centred on it
