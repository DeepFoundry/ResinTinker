## MODIFIED Requirements

### Requirement: Drain channels
With an active hole, E followed by a click on a model surface SHALL add a channel to that hole: a straight cylinder of
the hole's diameter from the hole's contact point (the center of its mouth on the surface) to the clicked point,
extended slightly outside the surface. While E is on, a semi-transparent preview of the channel SHALL run from the
contact point toward the cursor (to the surface point under it, or along the view ray when the cursor is off the
model); a click on the model adds the previewed channel. E SHALL stay active until Esc or the right button; each
channel SHALL be one undo step; X with a channel's end selected SHALL remove only that channel. Dragging a selected
channel SHALL slide its end along the surface (the surface point under the cursor nearest to the end, so an end on
the bottom can be dragged from any view) while it stays joined to the hole's mouth; the drag SHALL be one undo step
and Esc SHALL put the end back.

#### Scenario: Model on the plate
- **WHEN** a hollowed box stands on the plate, the user places a hole on its bottom face and adds a channel to its side
- **THEN** the sliced layers show the vertical hole from the bottom into the cavity and a channel from the hole's mouth to the side wall, and the trapped resin check reports no closed cavity

#### Scenario: Channel preview
- **WHEN** E is on and the cursor moves over the model
- **THEN** a semi-transparent channel runs from the active hole's mouth to the point under the cursor, and a click adds exactly that channel

#### Scenario: Drag a channel's end
- **WHEN** the user selects a channel and drags it across the side of the model
- **THEN** its end follows the cursor on the surface, the hole and its mouth stay where they are, and one undo puts
  the end back
