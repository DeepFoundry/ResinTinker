# Design

## Context

- Islands come with every slice job (`SliceController::islands()`: layer, z, area, pixel count, world centre), sorted
  bottom first, then by X. `Slicing.checks` only exposes counts; `goToCheck("islands")` frames the first island in
  the Supports mode.
- `LayerPreviewItem` draws the layer image with its own zoom and pan (`m_zoom`, `m_pan`, wheel zoom around the
  cursor, `fit()`), and already maps between plate millimetres (front-left origin) and item pixels for the rulers.
- The SpaceMouse source lives in `ViewportItem`: motion is integrated per frame in `advanceSpaceMouse()` (driven by
  `QQuickWindow::afterAnimating`) through `core::mapSpaceMouse`, which already applies mode, inversion, speeds and
  dead zone; buttons 0/1 are Fit/Reset. The Camera block's `spaceMouseCamera` switch is read there.
- The Layers preview covers the 3D viewport in the same window while `Slicing.previewActive`.

## Goals / Non-Goals

**Goals:** reuse the existing island data and SpaceMouse mapping; no extra slicing or detection; per-frame smooth
SpaceMouse motion in the preview.

**Non-Goals:** a second SpaceMouse source or connection; changes to island detection.

## Decisions

1. **Island list as a `QAbstractListModel`** (`Slicing.islandModel`: layer, heightMm, areaMm2), reset when the island
   list changes. A `ListView` in the expanded row virtualises delegates, so thousands of islands stay cheap. Rejected:
   a `QVariantList` property (copies every island into QML on each change).
2. **Picked island in `SliceController`** (`pickedIsland` index, -1 none; `pickIsland(i)`, `stepIsland(±1)`).
   Picking sets `previewActive`, `currentLayer` and emits `islandPicked(x, y mm)` that the preview turns into a
   centred view. Keeping it in the controller lets the Checks row, the keys and the preview share one state. Reset to
   -1 when the island list changes. Stepping with none picked starts from the current layer as the spec says.
3. **Centring:** convert the island's world X/Y to plate mm (the same mapping the rulers use), set the pan so it is at
   the item centre, and raise the zoom to at least 4 (keep a higher zoom). Rejected: zooming to fit the island
   (area alone gives no shape, and tiny specks would zoom to 400×).
4. **Rings drawn by the preview item itself** in its scene graph node (a few line segments per ring, one geometry
   node for all rings of the shown layer, one for the picked ring), radius `max(12 px, sqrt(area/π) × scale + 6 px)`.
   Islands of a layer are found by binary search on the sorted list. Rejected: QML `Repeater` of rings (one item per
   island, re-laid out on every pan/zoom frame).
5. **Slider ticks:** `Slicing.islandLayers` (distinct layer numbers, an int list) drawn by one `Canvas` in
   `LayerRangeSlider.qml` only in single mode, repainted when the list or the slider size changes — no animation.
6. **SpaceMouse routing:** `ViewportItem` keeps owning the device. It gets a `layerPreview` property (set in QML) and,
   while that item is visible, `advanceSpaceMouse()` computes `core::mapSpaceMouse` as today and passes only
   `panX/panY` and `zoomFactor` to `LayerPreviewItem::navigate(dx, dy, zoomFactor)` instead of the camera; yaw, pitch
   and roll are dropped. Pan units: `mapSpaceMouse` scales pan by a speed distance; for the preview it is the visible
   plate width in mm, converted to item pixels, so a full deflection crosses the view in a fixed time at any zoom.
   Zoom is around the item centre with the same 0.5…400 clamp as the wheel. Buttons 0/1 call the preview's `fit()`.
   The `spaceMouseCamera` switch is checked before either path. Rejected: a second libspnav connection in the preview
   (two readers of one device) or moving the integration into QML.
7. **Keys:** `[` / `]` in the existing `Keys.onPressed` of the `LayerPreview` in `Main.qml` (plain keys; Ctrl+[ / ]
   stay the panel shortcuts).

**Threading:** everything here is O(islands) or O(islands on one layer) on the GUI thread: list model reset, binary
search per frame, a few hundred line vertices. Nothing approaches 16 ms for 10 000 islands; no workers needed.

**Performance targets:** a preview frame with SpaceMouse motion keeps the per-frame update (no 100 ms stepping);
picking an island shows its layer within the existing "time to a layer" budget of the preview. Measured in
`--self-test-export-checks` (time from the click to the layer shown, logged) and by hand with the SpaceMouse.

## Risks / Trade-offs

- [The viewport item may stop requesting frames while hidden behind the preview, so `afterAnimating` stops firing]
  → the SpaceMouse step calls `update()` on the preview item (which keeps the window rendering) instead of on the
  viewport; checked by hand with the device.
- [A self-test cannot inject SpaceMouse motion] → expose the per-frame step through a test hook
  (`ViewportItem` already integrates from `m_smState`; the self-test sets a fake state and advances frames), and keep
  a manual check task.
- [Many islands on one layer (AA specks) clutter the view with rings] → the minimum island size already filters them;
  rings are thin.
