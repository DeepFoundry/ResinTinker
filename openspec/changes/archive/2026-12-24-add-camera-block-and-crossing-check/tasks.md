# Tasks

## 1. Crossing check

- [x] 1.1 Core: `supportCapsules`, `crossedSupport`, `placeSupport`; unit tests (crossing columns, moved trunk, no
  room → Crossing) and a worst-case perf test
- [x] 1.2 `SupportGeometry::crossing` + flagged ids in `buildSupportChunk`; sliced
- [x] 1.3 `SupportController`: check on placement, flags, message, flag cleanup; display item with the invalid style
- [x] 1.4 Setting `avoidCrossing` (ViewSettings, SettingsStore, Preferences), checkbox in the Place tool options
- [x] 1.5 `--self-test-supports`: a column 0.2 mm from another → moved (or flagged); option off → straight

## 1b. Raft clearance on the plate

- [x] 1b.1 Core: model cross-section in the raft layers (`contours.hpp`), pad-to-model distance; part of the trunk
  search's acceptance test; unit tests
- [x] 1b.2 App: refuse with a message when no position keeps the gap; Raft gap editable with separate pads
- [x] 1b.3 Unit tests: lift 0, pad near the bottom moved; no room → RaftTooClose; merged raft not checked

## 2. Camera block

- [x] 2.1 Settings `mouseCamera`, `spaceMouseCamera` (+ tests in `tests/settings`)
- [x] 2.2 `ViewportItem`: mouse and SpaceMouse switches
- [x] 2.3 `CameraBlock.qml`; Fit/Reset/status moved out of `ViewBlock.qml`
- [x] 2.4 `--self-test-view`: Mouse off (drags with every button and a double-click leave the camera, a jittery
  click selects, the wheel zooms), Mouse on drags, persistence

## 3. Verification

- [x] 3.1 Both suites locally
- [x] 3.2 Manual check with the SpaceMouse
