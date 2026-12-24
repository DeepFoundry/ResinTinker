# Tasks

## 1. Lift 0 and the raft gap

- [x] 1.1 `SupportPlate`: `raftGap` (default 1 mm, clamp 0–10), `modelOnPlate()`, `modelElevation()` 0 for lift 0
- [x] 1.2 Slicer: `SliceObject::Role` (Model, Support, Raft), `SliceInput::raftGapMm`; rafts minus models grown by the
  gap in the raft layers; unit tests (gap ring, stems kept, lifted model unchanged)
- [x] 1.3 App: raft meshes sliced as Raft, gap set for lift 0, slice fingerprint; project JSON `raftGap`
- [x] 1.4 Supports panel: Model lift tooltip, Raft gap field
- [x] 1.5 The raft under support bases is never cut (bases near the model hung in the air with a large gap)
- [x] 1.6 Only a merged raft is cut; separate pads are sliced whole (they were cut down to the bases)

## 2. Save As Bundle

- [x] 2.1 Bundle save returns the embedded sources; on success the scene switches to them in one step, the bundle
  becomes the file and the project is saved (`Scene::replaceSources`)
- [x] 2.2 `--self-test-project`: the bundle becomes the file, not modified, model embedded

## 3. Overhang tint

- [x] 3.1 `core::packedVertexNormals` (unit tests incl. a sliver, perf test)
- [x] 3.3 Octahedral 16-bit normals (read as four normalized bytes: an integer attribute broke OpenGL drawing), 0.1° margin at the overhang angle (faces at the angle were partly tinted)
- [x] 3.2 Renderer: second vertex buffer, normal matrix in the uniforms; shaders use it, derivatives as the fallback

## 4. Verification

- [x] 4.1 Both suites (release, dev) locally
- [x] 4.2 Manual check on `isco_adapter`: overhang tint, model display on OpenGL and Vulkan, lift 0 on the plate, support
  bases in the first layers (separate pads touching the model are left to `add-camera-block-and-crossing-check`)
