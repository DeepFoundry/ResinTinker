## Why

Three support issues from printing with 0.1.0-alpha.7:
- Cross braces go to the nearest neighbours, so a tall trunk next to a ring of short ones can end up with no braces
  while the short ones spend their braces on each other.
- The only contact is a flat disc sunk into the model. It can tear out a crater when the support is removed, which
  then has to be filled and sanded. A ball head breaks off at a small patch and leaves a bump to sand off instead.
- Tuning supports means editing a field and then pressing "Apply to selected" each time to see the result.

## What Changes

- **Braces favour long trunks.** Pairs are chosen by the number of bays they get (more bays first), then by
  distance. "Max braces per trunk" is spent on the tallest neighbours first.
- **Contact shape** in the Tip section: **Flat** (today's disc, the default) or **Sphere** (a ball of the contact
  diameter sunk by the penetration, the tip cone starting from it). Stored per support, in profiles and projects.
- **Live edit** checkbox next to "Apply to selected": turning it on applies the panel to the selected supports;
  while it is on, the panel shows the selected supports (values that differ are empty) and every committed field
  change goes to all of them (only that field), a profile switch applies the whole profile; one undo step per
  change. The profile for new supports comes back when nothing is selected. The setting is remembered.
- Every new option has a tooltip.

## Capabilities

### New Capabilities
<!-- none -->

### Modified Capabilities
- `supports`: Cross bracing (pair order), Support types and Support profiles (contact shape), Apply profile to
  selected supports (live edit).

## Impact

- `src/core/support.hpp`/`support.cpp`: `SupportParams::contactShape`, tip geometry and picking with the ball,
  validation, field table; `planBraces` ordering.
- `src/settings/supportprofilestore`: JSON field (missing → Flat).
- `src/project`: support params JSON (missing → Flat); no format version change.
- App: `SupportController` live edit, `qml/SupportPanel.qml` (shape selector, checkbox, tooltips), settings key.
- Tests: core unit tests, supports self-test steps.
