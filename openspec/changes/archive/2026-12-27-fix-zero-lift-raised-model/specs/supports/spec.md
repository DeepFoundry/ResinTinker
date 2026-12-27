## MODIFIED Requirements

### Requirement: Raft and lift
A model with supports SHALL be lifted above the raft by the lift height (default 5 mm), and the supports of each model SHALL stand on a raft with a height and a chamfered edge. A lift of 0 SHALL keep the model standing on the plate (zero elevation) while its supports stand on the raft; in the slice, a merged raft SHALL then keep the raft gap (default 1 mm, 0–10 mm) away from the model in every raft layer, so that it does not grow into the model, while support stems and bases are not cut and the raft under each support base always stays. Separate raft pads SHALL never be cut. The raft SHALL be either merged (default: the outline, convex hull, of the support bases expanded by a margin) or separate (a pad under each support base, its radius expanded by the margin). The chamfer SHALL be signed: a positive chamfer makes the raft bottom wider than its top by that amount (default 1 mm), a negative one narrower (an undercut for a scraper), limited so the bottom still extends at least 0.5 mm beyond the support bases; 0 gives a vertical edge. Raft enabled, merged/separate, height (default 1 mm), margin (default 2 mm), chamfer (−10 to 10 mm), lift and raft gap SHALL be plate-wide settings in a collapsible Raft and lift section of the Supports panel; the raft gap SHALL be editable only with a merged raft and lift 0. Adding the first support to a model SHALL lift it to the lift height above the raft top; with a lift of 0 a model already raised in Transform SHALL keep its height (so one model can be printed from the plate and another one on supports on the same plate), and supports SHALL be checked against the model at that height. Other raft settings changed while the lift stays 0 SHALL keep such a model where it is; setting the lift from above 0 to 0, or moving a model from a plate with a lift onto a plate with lift 0, SHALL put it on the plate. Removing its last support SHALL leave the model where it is.

#### Scenario: First support lifts the model
- **WHEN** the user adds the first support to a model resting on the plate
- **THEN** the model is lifted so its lowest point is the lift height above the raft top, and the support stands on the raft

#### Scenario: Model on the plate with supports
- **WHEN** the lift is 0, the raft is merged and 1 mm high, and the user adds supports on both sides of a model on the plate
- **THEN** the model stays on the plate, and in the sliced raft layers the raft ends 1 mm from the model while the support stems stay whole

#### Scenario: Base inside the gap
- **WHEN** the lift is 0, the raft is merged, the raft gap is 7 mm and a support base stands 2 mm from the model
- **THEN** the raft under the base is printed from the first layer, and the rest of the raft keeps 7 mm away from the model

#### Scenario: Separate pads on the plate
- **WHEN** the lift is 0, the raft is separate and a pad comes 1 mm from the model
- **THEN** the pad is sliced whole

#### Scenario: Separate raft pads
- **WHEN** the raft is set to separate and a model has two columns 12 mm apart
- **THEN** each column stands on its own pad and the plate between them stays empty

#### Scenario: Delete with X
- **WHEN** two supports are selected and the user presses X
- **THEN** both are removed in one undoable step

#### Scenario: No raft
- **WHEN** the raft is disabled
- **THEN** support bases stand directly on the plate

#### Scenario: Negative chamfer
- **WHEN** the chamfer is −0.5 mm and the raft is sliced
- **THEN** the first raft layer is 0.5 mm narrower on each side than the top raft layer

#### Scenario: Lift 0 with a model raised by hand
- **WHEN** the lift is 0, one model stands on the plate without supports, another model is raised 8 mm in Transform and the user clicks its lowest point in the Supports mode
- **THEN** the support is placed (no "below the raft" or pad message caused by the plate position) and the raised model stays 8 mm above the plate

#### Scenario: Raft setting changed at lift 0
- **WHEN** such a raised model has supports and the user changes the raft height
- **THEN** the model stays at its height
