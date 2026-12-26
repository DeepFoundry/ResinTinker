# Tasks

## 1. Island list and picking

- [ ] 1.1 `SliceController`: `islandModel` (QAbstractListModel: layer, heightMm, areaMm2), `islandLayers`,
  `pickedIsland`, `pickIsland(i)`, `stepIsland(±1)` (none picked: from the current layer), reset on a new island
  list; verified by `--self-test-export-checks` steps in 1.3
- [ ] 1.2 `SlicePanel.qml`: expander on the islands row, virtualised list (layer, height, area), ◀ ▶ buttons; a row
  click outside the expander keeps `goToCheck("islands")`
- [ ] 1.3 `--self-test-export-checks`: expand, click the first island → preview at its layer, centred; ▶ steps;
  row click still goes to Supports; minimum size change shrinks the list without a slice
- [ ] 1.4 CLAUDE.md: self-test description and layout notes

## 2. Islands in the Layers preview

- [ ] 2.1 `LayerPreviewItem`: centre on a picked island (plate mm mapping, zoom ≥ 4); rings for the shown layer's
  islands (binary search), picked one brighter, min 12 px radius
- [ ] 2.2 `LayerRangeSlider.qml`: tick Canvas from `Slicing.islandLayers` in single mode
- [ ] 2.3 `Main.qml`: `[` / `]` in the preview's key handler
- [ ] 2.4 `--self-test-slice` (or export-checks): ring pixel present around the island on its layer and absent one
  layer up, tick count equals the distinct island layers, `]` from a lower layer picks the next island; log the time
  from picking to the layer shown

## 3. SpaceMouse in the Layers preview

- [ ] 3.1 `LayerPreviewItem::navigate(dx, dy, zoomFactor)` (pan in item pixels, zoom around the centre, same clamp)
- [ ] 3.2 `ViewportItem`: `layerPreview` property; while it is visible, route `mapSpaceMouse` pan/zoom to it, drop
  rotation, buttons 0/1 → its `fit()`; the `spaceMouseCamera` switch applies; frames requested on the preview
- [ ] 3.3 Test hook for a fake SpaceMouse state; `--self-test-slice`: pan and zoom change the preview's view, a
  twist-only state changes nothing, the 3D camera is unchanged, SpaceMouse off ignores the state
- [ ] 3.4 CLAUDE.md: SpaceMouse routing note

## 4. Verification

- [ ] 4.1 Both suites locally (release and dev)
- [ ] 4.2 Manual check with the SpaceMouse and a model with islands (the user)
