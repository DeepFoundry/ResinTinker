# Design

## Context

- `core::Placement` holds a base matrix (applied transforms), rotation (Euler, relative to the base), scale,
  position, `elevation` (lowest point above the plate, clamped to ≥ 0) and `keepOnPlate`. `solvePlacement` gives the
  world transform; the mesh is never modified.
- `volumeViolations` flags `kBelowPlate` when the world bounds go below z 0.
- The slicer cuts layers from z 0 up (`layerCount = ceil(zMax / lh)`, triangles crossing a layer plane); geometry
  below 0 is not rasterized already.
- The viewport clips models by the layer range (shaders discard outside, back faces painted as the cap).
- Overlay geometry (supports, hole previews) is drawn as extra `RenderItem`s with a style.

## Goals / Non-Goals

**Goals:** stable resting faces only; no UI stall on large meshes; one undo step per action; sinking without mesh
edits.

**Non-Goals:** cutting the mesh, auto-orientation for printability.

## Decisions

1. **Faces from the convex hull** (`core::convexHull(points)` → triangles and neighbours; `core::restingFaces(positions)`):
   quickhull over the vertices; facets grouped by adjacency with normals within 1° of the group's seed facet (not
   the running mean, which drifts along curved surfaces and merges whole bands); each group a face with area,
   normal, outline (2D hull of its vertices on the plane) and `stable` (the volume centroid projected along the
   normal falls inside the outline). Kept: stable faces ≥ 1% of the largest and ≥ (1.5% of the diagonal)², at least
   2% of the diagonal wide (drops hull slivers between an edge and a curved surface), at most 64. Rejected: picking
   any mesh triangle under the cursor — concave faces sink the model into the plate, and noisy scans have no flat
   triangle groups.
2. **Large meshes** (more than 300k vertex entries): the hull is built on the first vertex of every grid cell (cell =
   diagonal / 250; real vertices, so flat faces stay flat), curved coarse patches (vertices more than 1e-4 × diagonal
   off their plane) are dropped, and the kept faces are made exact in batched passes over all vertices: a plane no
   vertex lies outside of is exact and its outline is rebuilt from every vertex on it; otherwise the plane is refined
   from the hull of the vertices within 3 cells of it (dropped when more than 120k: a curved region) and checked
   again. Measured: 2 M triangle sphere with a box, 208 ms on 12 threads.
   **Cache** in `TransformController` per mesh (shared by duplicates), built with `QtConcurrent::run`; faces are in
   mesh coordinates, so they follow any placement.
3. **Rotation:** `rotationPuttingDown(n_world)` = shortest-arc rotation from the face's world normal to −Z (180°
   about X for n ≈ +Z). It is composed like a quick rotation about the plate axes: rotation fields = Euler angles of
   R · current rotation, base and scale unchanged (so the face normal, taken through the full linear part including
   scale, ends up pointing down). X/Y position kept, `keepOnPlate = true`.
4. **Hover and highlight:** one overlay mesh per face (a fan over the outline, lifted 0.1% of the diagonal along
   its normal against z-fighting), drawn as `RenderItem`s with the `PlaceFace`/`PlaceFaceHover` styles at alpha 0.55
   with the object's world matrix (not counted as model uploads; hover only changes the style). The
   face under the cursor: ray from `ViewportItem::rayAt` intersected with each face plane in world space, nearest hit
   inside its polygon and facing the camera (≤ a few hundred faces: plain loop on the GUI thread).
5. **Lay flat:** largest stable face per selected model; models whose hull is not ready wait for it (the button
   shows "Computing…"); one `Scene` step via a batched placement call (`Scene::setPlacements`).
6. **Sinking:** `Placement::clamp` allows a negative, finite `elevation`; the limit −(height − layer height) is
   applied where the height is known (`TransformController`, from the world bounds and the resin's layer height).
   `volumeViolations` flags `kBelowPlate` only when the model is entirely below the plate (the field limit keeps
   one layer above it). Viewport: a sunk model (`RenderItem::sunk`) gets a
   lower clip at z 0 in addition to the layer range clip, so the cap shows the cut. The tool key is L (F is Fit to
   View). Supports: `addSupport` already sets the
   elevation to the plate's model elevation, which lifts a sunk model.

**Performance targets:** tool activation shows faces within 300 ms for a 2 M triangle model (hull cached after);
hover update ≤ 2 ms; Place/Lay flat apply like any transform (no vertex upload).
