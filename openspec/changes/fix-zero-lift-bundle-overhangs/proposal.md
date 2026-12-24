# Proposal

## Why

Three problems the user hit on a real model (`isco_adapter`):

- **A model cannot stand on the plate with supports and a raft.** The model elevation is raft top + lift, so with lift
  0 and a 1 mm raft the first support lifts the model by 1 mm onto the raft (where the raft does not even cover its
  footprint). The only way to keep it on the plate was to switch the raft off.
- **Save As Bundle… leaves the project without a file.** It wrote a copy and kept the open project's state: in a new
  project Ctrl+S asked for a file again and closing the window said the project was not saved.
- **Wrong overhang tint.** The viewport took the face normal from screen-space derivatives of the position; on long
  thin triangles (this model has ~800, 552 of them in faces looking up) the derivatives are noisy and faces looking up
  were tinted as overhangs.

## What Changes

- **Lift 0 = the model stands on the plate** (zero elevation, as in PrusaSlicer): supports and the raft are built as
  usual. A merged raft (the hull of all bases, which can reach under the model) keeps a **raft gap** (new plate
  setting, default 1 mm, 0–10 mm, stored in projects) away from the model in every raft layer of the slice, so it
  does not grow into the model's bottom; support stems are not cut and the raft under each support base always stays.
  Separate pads are never cut (keeping them away from the model when placing supports is part of the next change,
  together with avoiding crossing supports). The Model lift field explains this in a tooltip; the Raft gap field is
  enabled with a merged raft and lift 0.
- **Save As Bundle… is a Save As**: the bundle becomes the project's file, every model of the open project becomes
  embedded (one undoable step), and the project is not modified afterwards.
- **Face normals from the vertex data**: one packed normal per vertex (4 bytes, octahedral 2 × 16 bits, ~0.005°,
  computed in double precision when a mesh is uploaded); derivatives remain the fallback for degenerate triangles.
  Faces within 0.1° of the overhang angle are not tinted, so the triangles of one face at the angle (a 45° chamfer
  at 45°) do not come out half tinted. (A first version with 8 bits per axis still tinted such faces partly.)

## Non-goals

- Showing the raft gap in the 3D raft mesh (the layer preview shows it).
- Keeping separate pads away from a model on the plate: they are sliced whole, so pads placed close to the model
  fuse with it; placing supports with a raft clearance (and flagging supports that violate it) is the next change.
