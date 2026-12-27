## Context

`HollowController` picks holes and channels (`Pick::channel`), selects a channel end with a click (`m_channel`) and
drags selected holes along the surface (`beginDrag`/`drag`/`endDrag`, gesture `kDragKey`). A channel is stored as its
end point on the surface (`DrainHole::channels`, mesh coordinates); its cylinder runs from there to the hole's mouth.

## Goals / Non-Goals

**Goals:** move a channel's end the way a hole is moved.

**Non-Goals:** a separate handle for the channel; moving the channel's start (it is always the hole's mouth).

## Decisions

- **Press on the selected channel starts the drag.** `beginDrag` accepts a pick on a channel when that channel is
  the selected one (`m_channel`); `Drag` gets the channel index. A press on an unselected channel keeps today's
  behaviour (the click selects it). Same pattern as holes, where only selected holes are dragged.
- **Slide like a hole:** of the surface points under the cursor (up to 16 along the ray), the one nearest to the
  end's current world position, so an end on the bottom or the far side keeps sliding there. Off the model the end
  stays. The result goes through the same `edit(..., kDragKey, true)` gesture, so the drag is one undo step and
  Esc cancels it.

## Risks / Trade-offs

- [A channel end dragged next to the mouth gives a very short channel] → allowed, as when placing one with E.
