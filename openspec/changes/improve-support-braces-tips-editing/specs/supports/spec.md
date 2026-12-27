## MODIFIED Requirements

### Requirement: Support types
The system SHALL offer three kinds of supports, each attached to a model:
- **column**: a tip on the model surface (a contact of the support's contact shape penetrating the model, cone along
  the surface normal), a
  vertical **trunk** down to the raft ending in a widened base. The end of the tip cone and the trunk top SHALL be one
  point, stored separately from the contact point: a new column has it on the surface normal at the tip length; once
  moved, the cone runs from the contact straight to it (there is no separate connector);
- **model-to-model**: placed automatically instead of a column when the vertical path from the trunk top down is
  blocked by the same or another model; the trunk ends on the model surface below with a small tip;
- **bridge**: created by picking two points on the model; each end has a tip along its surface normal and the tips
  are joined by a straight stem.
The **contact shape** SHALL be **Flat** (a disc of the contact diameter sunk by the penetration, the cone starting
from it) or **Sphere** (a ball of the contact diameter sunk by the penetration, the cone starting from its center);
it applies to every tip of the support (branches and both bridge ends included) and to the tip preview under the
cursor.
A column or model-to-model support MAY have **branches**: extra tips, each joined by a straight branch from the end
of its tip cone to a **node** on the trunk. Trunks SHALL always be straight and vertical.
A support whose geometry cannot be built (e.g. a tip below the raft top, or a bridge whose ends are closer than their
tips) SHALL not be created, and the reason SHALL be shown.

#### Scenario: Column
- **WHEN** the user places a support under an overhang with nothing below it
- **THEN** a column from the clicked point down to the raft is created, with the trunk directly under the tip cone

#### Scenario: Blocked path
- **WHEN** the user places a support whose way down hits another part of the model
- **THEN** a model-to-model support ending on that part is created

#### Scenario: Bridge
- **WHEN** the user chooses the bridge tool and clicks two points on the model
- **THEN** a support joining the two points is created, and the first point is shown as pending until the second click (Esc cancels)

#### Scenario: Tree
- **WHEN** a column has two branches
- **THEN** it is drawn, sliced and exported as one trunk with three tips, and stands on one base

#### Scenario: Sphere contact
- **WHEN** the user places a support with the Sphere contact shape, contact diameter 0.4 mm and penetration 0.1 mm
- **THEN** its tip ends in a ball of 0.4 mm diameter that sinks 0.1 mm into the model, and the ball is drawn, picked
  as the tip, sliced and exported

### Requirement: Support profiles
Support geometry SHALL come from support profiles, shown in collapsible sections: **Tip** (contact shape, contact diameter,
penetration, tip length), **Stem** (stem diameter, branch diameter, maximum branch angle from vertical), **Base**
(base diameter, base height) and **Bracing** (brace diameter, maximum distance between braced trunks, maximum trunk
length without a brace, maximum braces per trunk, maximum brace angle). Whether each section is expanded SHALL be
remembered. Built-in
profiles Light (contact 0.25 mm, stem 0.8 mm, branch 0.6 mm, brace 0.5 mm), Medium (0.35 mm, 1.0 mm, 0.7 mm, 0.6 mm)
and Heavy (0.5 mm, 1.4 mm, 1.0 mm, 0.8 mm) SHALL be provided (penetration 0.2 mm, tip length 2 mm, maximum branch
angle 45°; bracing 10 mm distance, 10 mm length, 2 braces for Light and Medium, 12 mm, 12 mm, 3 for Heavy, maximum
brace angle 45°). The user
SHALL be able to edit values on the fly (used for new supports and branches), save to a user profile, save as a new
profile, delete user profiles, and **export a profile to a JSON file and import profiles from such files**. The contact shape SHALL be Flat in the built-in profiles. With the Sphere shape the penetration SHALL be less than
the contact radius, else the value is refused with that reason; switching to Sphere with a deeper penetration SHALL
set it to half the contact radius. Every option SHALL have a tooltip. Placed
supports SHALL keep the values they were created with; a new branch SHALL use the values of its support.

#### Scenario: Export and import
- **WHEN** the user exports a support profile and imports the file on another computer
- **THEN** the profile appears there with the same values

#### Scenario: Profile edit does not change placed supports
- **WHEN** the user changes the stem diameter after placing supports
- **THEN** existing supports keep their stem diameter and new supports use the new one

#### Scenario: Profile without the new fields
- **WHEN** a support profile JSON file without branch diameter, maximum angle, the bracing fields or the contact
  shape is imported
- **THEN** it gets the Medium values for those fields and the Flat contact shape

#### Scenario: Collapsed section remembered
- **WHEN** the user collapses the Tip section and restarts the application
- **THEN** the Tip section is still collapsed and the other sections are as they were

#### Scenario: Sphere with too deep a penetration
- **WHEN** the contact shape is Sphere, the contact diameter 0.4 mm and the user enters a penetration of 0.25 mm
- **THEN** the value is refused with the reason that it must be less than the contact radius

#### Scenario: Switching Medium to Sphere
- **WHEN** the profile is Medium (contact 0.35 mm, penetration 0.2 mm) and the user picks the Sphere shape
- **THEN** the penetration becomes 0.09 mm and the values are valid

### Requirement: Apply profile to selected supports
The profile section SHALL have an "Apply to selected" button, enabled while supports are selected, that sets the
current profile values (including unsaved edits) on all selected supports as one undo step. Editing profile fields
SHALL NOT change placed supports, unless **Live edit** is on.
A **Live edit** checkbox next to the button (off by default, remembered across restarts, with a tooltip) SHALL:
- when turned on with supports selected, apply the current profile values to them, like "Apply to selected";
- while on and supports are selected, show the selected supports' values in the profile fields and the contact shape
  selector instead of the profile; a value that differs among them SHALL be shown empty ("—");
- while on, apply a committed field change (Enter, leaving the field, the arrows, the contact shape selector) to
  every selected support, changing only that field, as one undo step; a profile switch SHALL apply the whole profile
  to them; a change that would make a support invalid SHALL be refused with the reason;
- keep the profile for new supports unchanged meanwhile; it SHALL be shown again when nothing is selected or Live
  edit is off.
Text typed but not committed SHALL NOT change supports, and selecting supports SHALL NOT change them. While Live edit
is on, "Apply to selected" SHALL be disabled.

#### Scenario: Thicker stems for a group
- **WHEN** the user selects four supports, switches the profile to Heavy and clicks "Apply to selected"
- **THEN** the four supports get the Heavy values and the other supports keep theirs

#### Scenario: Live edit
- **WHEN** live edit is on, three supports are selected and the user sets the stem diameter to 1.2 mm and presses
  Enter
- **THEN** the three supports get the 1.2 mm stem at once, their other values and the other supports are kept, and
  one undo restores them

#### Scenario: Turning live edit on applies the panel
- **WHEN** the profile's contact shape is Sphere, a support with a flat contact is selected and the user turns live
  edit on
- **THEN** the support gets the profile values, a sphere contact included

#### Scenario: Selection shown in the panel
- **WHEN** live edit is on and the user selects a support with a flat contact and one with a sphere contact, both with
  a 1.0 mm stem
- **THEN** the contact shape selector shows "—", the stem diameter shows 1.0 mm, and picking Sphere makes both
  spheres

#### Scenario: Profile comes back
- **WHEN** live edit is on, the user edits the selected supports and then clears the selection
- **THEN** the panel shows the profile for new supports with its values from before the selection

#### Scenario: Live edit waits for the value
- **WHEN** live edit is on and the user types "1." into the stem diameter without pressing Enter
- **THEN** the selected supports do not change

#### Scenario: Live edit off
- **WHEN** live edit is off and the user changes a field with supports selected
- **THEN** the selected supports keep their values until "Apply to selected"

### Requirement: Cross bracing
Columns of a model that stand on the raft or the plate SHALL be tied to neighbouring columns of the same model by
X braces when their trunks are long. A pair of trunks SHALL be braced when their axes are at most the brace maximum
distance apart and their common span (above the bases, below the lower trunk top) is longer than the maximum length
without a brace; the span SHALL then be divided into equal bays no longer than that length, each with two crossing
diagonal braces of the brace diameter. Diagonals SHALL be no flatter than the maximum brace angle from vertical
(default 45°): when the trunks are far apart the bays SHALL be made taller, even beyond the maximum length without a
brace, and a pair whose common span is too short for one such bay SHALL NOT be braced. Each trunk SHALL have at most
its maximum number of braced neighbours, chosen by the number of bays of the pair (more first), then by distance
(nearest first); pairs that get no bay SHALL NOT use up a link. Diagonals that would pass through the model SHALL be left
out. A pair uses the smaller distance, length, angle and diameter of its two supports. Braces SHALL be shown in the Support stems view category, SHALL NOT be pickable, and
SHALL be sliced and exported with the supports. A maximum of 0 braces per trunk SHALL turn bracing off for that
support.

#### Scenario: Two long trunks
- **WHEN** two columns 6 mm apart have 25 mm of common trunk and the brace settings are 10 mm distance, 10 mm length,
  2 braces
- **THEN** they are joined by three bays of X braces, each about 8.3 mm high

#### Scenario: Distant trunks
- **WHEN** two columns 10 mm apart have 25 mm of common trunk with a 10 mm maximum length and a 45° maximum angle
- **THEN** they are joined by two bays of 12.5 mm, so no diagonal is flatter than 45°

#### Scenario: Short trunks
- **WHEN** two columns 6 mm apart have 8 mm of common trunk with a 10 mm maximum length
- **THEN** no braces are added

#### Scenario: Link limit
- **WHEN** five columns stand 5 mm from a central column whose maximum is 2 braces
- **THEN** the central column is braced to its two nearest neighbours only

#### Scenario: Brace through the model
- **WHEN** a part of the model hangs between two long trunks
- **THEN** the diagonals that would cross it are left out and the others remain

#### Scenario: Braces follow edits
- **WHEN** a braced support is deleted or moved
- **THEN** the braces are rebuilt at once and undo brings the previous braces back

#### Scenario: Tall neighbour first
- **WHEN** a column with a maximum of 1 brace stands 4 mm from a short column (common span for two bays) and 7 mm
  from a tall column (common span for three bays)
- **THEN** it is braced to the tall column
