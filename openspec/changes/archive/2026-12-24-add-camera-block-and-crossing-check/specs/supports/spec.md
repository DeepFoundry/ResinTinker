## ADDED Requirements

### Requirement: Avoid crossing supports
The Place tool SHALL offer "Avoid crossing supports" (on by default, remembered between runs). With it on, a new column or bridge that would cross another support of any model (trunk, tip cone, branch, bridge span or model-to-model span; bases excepted) with less than 0.2 mm clearance SHALL get its trunk moved: the trunk top position nearest to the default one, within the support's maximum angle, where the support is valid, not steep, keeps its trunk on the raft (or on the model below) as asked, crosses nothing, and whose tip does not pass through a model nor end inside one. When no such position exists, the support SHALL be placed as it is, shown red but still sliced, and the panel SHALL name the support it crosses; the red mark SHALL disappear once the support no longer crosses. Crossings SHALL be checked only when placing; with the option off, they SHALL NOT be checked.

#### Scenario: Trunk moved away
- **WHEN** the user places a column whose trunk would go through an existing column
- **THEN** the new column's tip cone slants to a trunk top beside the existing column, and the two do not touch

#### Scenario: No room
- **WHEN** every trunk position within the maximum angle would cross another support
- **THEN** the support is placed red, the panel says which support it crosses, and slicing includes it

#### Scenario: Option off
- **WHEN** "Avoid crossing supports" is off and the user places a crossing column
- **THEN** it is placed straight down, not red, without a message

### Requirement: Raft clearance on the plate
With the model lift 0 and separate raft pads, placing a column SHALL keep its pad (base radius plus raft margin plus a positive chamfer) at least the raft gap away from the model's cross-section in the raft layers, moving the trunk with the same search as for crossing supports; when no trunk position keeps the gap, the support SHALL NOT be placed and the panel SHALL say why. The check SHALL apply only when placing; supports placed before SHALL NOT be checked or marked. The raft gap SHALL be editable with lift 0 for both merged and separate rafts.

#### Scenario: Support next to the model's bottom
- **WHEN** the lift is 0, pads are separate, the raft gap is 1 mm and the user clicks an overhang 1.5 mm from the model's bottom edge
- **THEN** the trunk slants outward so that the pad ends at least 1 mm from the model

#### Scenario: No room for the pad
- **WHEN** no trunk position within the maximum angle keeps the pad the raft gap away from the model
- **THEN** no support is placed and the panel gives the largest pad distance this contact allows next to the raft gap

#### Scenario: Contact on a thin vertical wall
- **WHEN** the user clicks the outside of a thin wall with a cavity behind it and the outside has no room
- **THEN** the trunk is never moved through the wall into the cavity
