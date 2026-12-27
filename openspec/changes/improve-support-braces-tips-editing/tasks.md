## 1. Braces

- [ ] 1.1 `planBraces`: drop pairs with no bay, sort by bay count (desc), distance, ids
- [ ] 1.2 Unit tests: tall neighbour wins over a nearer short one; equal heights stay nearest first; short trunk
  keeps its links for pairs that get braces

## 2. Contact shape

- [ ] 2.1 `SupportParams::contactShape`, field table entry (Tip section), validation, JSON in profiles and projects
- [ ] 2.2 Tip geometry with the ball (supports, branches, bridge ends, previews), picking, overlapping-contact trimming
- [ ] 2.3 Unit tests: ball depth and radius, validation message, JSON round trip and missing field, slice area at the
  contact layer
- [ ] 2.4 Shape selector in the Tip section with a tooltip

## 3. Live edit

- [ ] 3.1 Setting `supports/liveEdit`, `SupportController` applies on committed field changes and profile switches
  (one undo step each), Apply disabled while on
- [ ] 3.2 Checkbox with a tooltip in `SupportPanel.qml`
- [ ] 3.3 Supports self-test: live edit on/off, one undo per change, typing does not apply, 200 supports time

## 4. Verification

- [ ] 4.1 Docs: CLAUDE.md (supports self-test line)
- [ ] 4.2 Both suites locally (release and dev)
- [ ] 4.3 Manual check by the user
