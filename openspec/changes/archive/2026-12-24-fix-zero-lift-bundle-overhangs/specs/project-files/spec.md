## MODIFIED Requirements

### Requirement: Linked and embedded models
Each model in a project SHALL be either linked or embedded. A linked model SHALL be stored as a path relative to the project file, its absolute path, the SHA-256 of the file and its size. An embedded model SHALL be stored inside the container byte for byte as the original file; models sharing a mesh (duplicates) SHALL be stored once. Models opened from files SHALL be linked by default. The user SHALL be able to switch a model between "Embed in project" and "Link to file", and "Save As Bundle…" SHALL save the project with every model embedded so the file is self-contained; like Save As, the bundle SHALL then be the project's file, its models SHALL be embedded in the open project (one undoable step) and the project SHALL not be marked as modified.

#### Scenario: Several projects from one model
- **WHEN** the user saves two projects that use the same STL file
- **THEN** both project files only reference the STL, and each is a few kilobytes

#### Scenario: Bundle
- **WHEN** the user saves with "Save As Bundle…" and opens the result on a computer without the original STL files
- **THEN** all models load from the project file

#### Scenario: Keep working in the bundle
- **WHEN** the user saves a new project with linked models with "Save As Bundle…", moves a model and presses Ctrl+S
- **THEN** the bundle is saved again without asking for a file, its models stay embedded, and closing the window does not ask to save

#### Scenario: Duplicates stored once
- **WHEN** a project with five copies of one embedded model is saved
- **THEN** the container holds the model file once

### Requirement: Supports in projects
Project files SHALL store the supports of every model (kind, tip points and normals in model coordinates, trunk top
positions in model coordinates, branches with their tips and node heights, the profile values they were created
with, including bracing), the plate-wide raft and lift settings (including a negative chamfer and the raft gap), and the "changed
after supports were placed" mark. Reopening a project SHALL restore them exactly. Supports saved before bracing
existed SHALL open without braces.

#### Scenario: Supports round trip
- **WHEN** a project with 300 supports, including bridges, dragged tips and supports with branches, is saved and reopened
- **THEN** the same supports, raft and lift are shown and slicing gives the same layers

#### Scenario: Project from before bracing
- **WHEN** a project saved before bracing existed is opened
- **THEN** its supports have no braces and slicing gives the same layers as before
