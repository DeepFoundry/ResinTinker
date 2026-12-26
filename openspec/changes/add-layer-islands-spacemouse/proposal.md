# Proposal

## Why

A click on the islands check goes to the Supports mode, which is right when the island needs a support, but there is
no way to look at an island in the Layers preview: the preview does not show where islands are, and a small island on
a large layer is hard to spot. The Layers preview also ignores the SpaceMouse, so a SpaceMouse user has to switch to
the mouse to pan and zoom a layer (roadmap item from 2026-12-09).

## What Changes

- The islands row of the Checks section can be expanded into a list of islands (layer, height, area), bottom first.
  A click on an island opens the Layers preview at its layer, centred on it. A click on the row itself still goes to
  the Supports mode with the first island framed.
- The Layers preview marks every island on the layer where it appears with a ring; the island picked in the list (or
  by stepping) is drawn brighter.
- The layer slider shows a tick at every layer with islands.
- Next/previous island: `]` and `[` in the Layers preview and ◀ ▶ buttons in the expanded islands row step through
  the islands in list order.
- SpaceMouse in the Layers preview: sliding the cap pans the layer, pushing/pulling zooms, rotation axes do nothing;
  the first two device buttons fit the layer to the view. The Preferences mapping (mode, inversion, speeds, dead zone)
  and the Camera block's SpaceMouse switch apply. The hidden 3D view does not move meanwhile.

## Non-goals

- Island markers in the 3D view in the Slice mode (the Supports mode already shows them).
- Stepping layers with the SpaceMouse (twist or buttons); can come later.
- Fixing islands from the Layers preview (placing supports there).
- A Problems panel replacing the Checks section (separate roadmap item).

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `export-checks`: an expandable island list in the islands row, with a jump to the island's layer.
- `slicing`: island markers, slider ticks and next/previous island in the Layers preview.
- `spacemouse-input`: SpaceMouse pan and zoom in the Layers preview.

## Impact

- App: `SliceController` (island list model, selected island, next/previous), `LayerPreviewItem` (rings, centring on
  an island, SpaceMouse pan/zoom stepped per frame), `ViewportItem` (forwards SpaceMouse motion and buttons to the
  preview while it is shown), `qml/SlicePanel.qml` (expandable islands row), `qml/LayerRangeSlider.qml` (ticks),
  `qml/Main.qml` (`[` / `]`).
- Self-tests: `--self-test-export-checks` (list, click to layer, stepping), a SpaceMouse-free check of the preview's
  pan/zoom step in `--self-test-slice`.
- No core library changes; no networking.
