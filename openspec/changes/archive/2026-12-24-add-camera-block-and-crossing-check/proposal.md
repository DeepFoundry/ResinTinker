# Proposal

## Why

- **Supports crossing each other.** A new column sometimes goes with its trunk (or its tip cone) through a support
  that is already there. Nothing warns about it; the user notices it only in the layer preview or not at all.
- **Camera control while placing supports.** The user navigates with the SpaceMouse and clicks with the mouse to place
  supports. A click with a slight cursor movement becomes a mouse orbit that fights the SpaceMouse motion. There is no
  way to switch mouse navigation off for a while. The camera commands (Fit, Reset view) and the SpaceMouse status are
  mixed into the display settings of the View block.

## What Changes

- **Avoid crossing supports** (Place tool option in the Supports panel, on by default, remembered between runs): when
  a new column or bridge would cross another support (trunk, tip cone, branch, bridge or model-to-model span of any
  model, with a small clearance), the trunk is **moved away**: the nearest trunk top position around the default one,
  within the support's maximum angle (the tip cone runs slanted to it, as after a trunk drag), where the support is
  valid, not steep and crosses nothing. When there is no such position, the support is placed as it is, **shown red**
  (still sliced) and the panel says which support it crosses; the red mark goes away when it no longer crosses (drag,
  move, delete). Only placing checks crossings; editing never does. Option off: no check.
- **Raft clearance for a model on the plate** (lift 0, separate pads), part of the same check and the same trunk
  search: a support's pad (base radius + raft margin + a positive chamfer) must stay at least the raft gap away from
  the model's cross-section in the raft layers, When the trunk cannot be moved so that the pad keeps the gap, the support is **not placed**,
  with a message. The Raft gap field becomes editable with separate pads too. (A merged raft keeps the gap by being cut
  in the slice, see `fix-zero-lift-bundle-overhangs`.) Supports placed before are not checked or marked.
- **Camera block** in the common panel (below the View block): Fit and Reset view (moved from the View block), the
  SpaceMouse status (moved), and two switches, remembered between runs:
  - **Mouse**: off — mouse drags and the double-click orbit center do not move the camera (the wheel still zooms);
    every left press and release counts as a click even if the cursor moved.
  - **SpaceMouse**: off — SpaceMouse motion is ignored (device buttons too).

## Non-goals

- Checking crossings when supports are dragged, moved with G, or when the model moves.
- Moving bridges or model-to-model supports away (they are only marked).
- Keyboard shortcuts for the switches (can be added later).
