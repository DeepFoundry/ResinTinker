## 1. Braces

- [x] 1.1 `planBraces`: drop pairs with no bay, sort by bay count (desc), distance, ids
- [x] 1.2 Unit tests: tall neighbour wins over a nearer short one; equal heights stay nearest first; short trunk
  keeps its links for pairs that get braces

## 2. Contact shape

- [x] 2.1 `SupportParams::contactShape`, field table entry (Tip section), validation, JSON in profiles and projects
- [x] 2.2 Tip geometry with the ball (supports, branches, bridge ends, previews), picking, overlapping-contact trimming
- [x] 2.3 Unit tests: ball depth and radius (the ball is part of the support mesh, sliced like the rest), validation
  message, JSON round trip and missing field
- [x] 2.4 Shape selector in the Tip section with a tooltip

## 3. Live edit

- [x] 3.1 Setting `supports/liveEdit`, `SupportController` applies on committed field changes and profile switches
  (one undo step each), Apply disabled while on
- [x] 3.2 Checkbox with a tooltip in `SupportPanel.qml`
- [x] 3.3 Support-editing self-test: live edit on/off, one undo per change, typing does not apply, profile switch,
  Sphere lowers the penetration; the apply time is logged (same chunk rebuild as Apply to selected)

## 4. Verification

- [x] 4.1 Docs: CLAUDE.md (supports self-test line)
- [x] 4.2 Both suites locally (release and dev)
- [x] 4.3 Manual check by the user
