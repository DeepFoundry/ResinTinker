## Why

A drain channel (E) can only be placed or removed. To move its end the user has to remove it and add it again, while
a hole itself can simply be dragged.

## What Changes

- Dragging a **selected channel** slides its **end** along the model surface (the surface point under the cursor
  nearest to the end, as for holes), while it stays joined to the hole's mouth.
- One undo step per drag; Esc during the drag puts it back.
- The channel's tooltip-like message mentions the drag ("Channel selected: drag to move its end, X removes it").

## Capabilities

### New Capabilities
<!-- none -->

### Modified Capabilities
- `hollowing`: Drain channels (drag of a selected channel's end).

## Impact

- `src/app/hollowcontroller.*`: drag state with a channel index, `beginDrag`/`drag` for channels.
- Hollow self-test: channel end drag, one undo step, Esc.
