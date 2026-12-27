## Context

`planBraces` collects candidate trunk pairs within the brace distance and sorts them nearest first; each trunk takes
pairs until it has `braceMaxLinks`. A tip is a frustum from `contact − n·penetration` (contact radius) to the cone end.
"Apply to selected" sets the current profile values on the selected supports through `Scene::setSupports` (one step).

## Goals / Non-Goals

**Goals:** the braces follow trunk height; a ball contact that leaves no crater; immediate feedback when tuning the
selected supports.

**Non-Goals:** other contact shapes (the user sees no need now); per-support editing UI that shows the selected
supports' own values in the panel; changing how braces are drawn.

## Decisions

- **Brace order:** sort candidates by the bay count of the pair (computed as for building: common span, max
  unbraced length, max angle), descending, then by distance, then by ids. The bay count is discrete, so trunks of
  similar height still pair nearest first (the existing "Link limit" scenario keeps its result), while a pair with a
  longer common span wins over a nearer short one. Pairs with zero bays are dropped before sorting, so a short trunk
  no longer uses up a link on a pair that gets no braces. Alternatives: a weighted score of span and distance
  (needs a tuning constant, harder to predict); tallest trunk first (ignores the partner's height).
- **Sphere contact:** a ball of radius r = contact diameter / 2 whose center is at `contact + n·(r − penetration)`,
  so it sinks by the penetration; the tip cone runs from the ball center (radius r·0.6) to the cone end. Validation:
  with Sphere, penetration < r ("Penetration must be less than the contact radius for a sphere"); picking Sphere
with a deeper penetration sets it to r / 2 (Light and Medium have 0.2 mm, deeper than their radius). The ball is part
  of the tip for picking, drawing, slicing and the "overlapping contacts" trimming (the trimming keeps the ball). The
  tip preview under the cursor shows the ball too. Mesh: a UV sphere of 8×12 segments (low count, many supports).
- **Storage:** `SupportParams::contactShape` (enum Flat/Sphere), JSON `"contactShape": "sphere"` written only when
  not flat; profiles and projects without it read as Flat; no project format version change (older builds ignore it
  and build a flat contact).
- **Live edit:** a checkbox "Live edit" next to "Apply to selected", stored in `ui/supportLiveEdit` (off by default).
  Turning it on with a selection applies the panel like Apply. While it is on with a selection
  (`SupportController::editingSelection`), `values()` comes from the selected supports (a field that differs is NaN,
  the shape ""; `NumberField` shows NaN as an empty field with a "—" placeholder, the arrows do nothing), and
  `setField`/`setContactShape` change only that field on every selected support (one `setSupports` step; refused
  with a message if a result is invalid); a profile switch applies the whole profile. The profile (`m_effective`)
  stays untouched and is shown again when the selection is cleared or Live edit is off. Chosen over always showing
  the selection (user, 2026-12-28): without Live edit the panel stays the profile for new supports. Typing without
  committing does nothing (same as slicing fields).

## Risks / Trade-offs

- [Live edit with a large selection is slow] → it reuses Apply's chunk rebuild; a self-test checks 200 selected
  supports rebuild within the Apply budget.
- [Profile switch with live edit changes supports unexpectedly] → the checkbox tooltip says so; undo reverts it.
- [Brace order change alters existing projects' braces on open] → braces are derived, not stored; accepted, the user
  asked for it.
