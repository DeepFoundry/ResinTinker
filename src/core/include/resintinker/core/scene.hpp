#pragma once

// The set of models on the plate: objects with ids, per-object placement, selection and a snapshot
// undo/redo history. See openspec design "add-multiple-models" (D1-D4). No Qt dependency.

#include "resintinker/core/history.hpp"
#include "resintinker/core/hollow.hpp"
#include "resintinker/core/layout.hpp"
#include "resintinker/core/mesh.hpp"
#include "resintinker/core/placement.hpp"
#include "resintinker/core/resin.hpp"
#include "resintinker/core/support.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace resintinker::core {

using ObjectId = std::uint64_t;
using PlateId = std::uint64_t;

// Where a mesh came from (for project files). Shared by all objects using the same mesh.
struct ModelSource
{
    std::string path;   // absolute path of the file it was loaded from (empty when unknown)
    std::string sha256; // lowercase hex of the file bytes
    std::uint64_t size = 0;
    std::string extension; // lowercase, without the dot ("stl")
    // The original file bytes when the model is embedded in the project; null when linked to `path`.
    std::shared_ptr<const std::vector<char>> bytes;

    [[nodiscard]] bool embedded() const { return bytes != nullptr; }
    bool operator==(const ModelSource&) const = default;
};

struct SceneObject
{
    ObjectId id = 0;
    std::shared_ptr<const Mesh> mesh; // shared by duplicates
    std::string name;
    Placement placement;
    std::shared_ptr<const ModelSource> source; // shared like the mesh; may be null (generated meshes)
    std::shared_ptr<const SupportSet>
        supports; // null or empty: no supports; replaced (never mutated) on change
    std::shared_ptr<const HollowState>
        hollow; // null: solid, no drain holes; replaced (never mutated) on change
    bool hidden = false; // not drawn, not sliced or checked (e.g. reprinting part of a plate)

    [[nodiscard]] bool hollowed() const { return hollow && hollow->enabled; }
    bool operator==(const SceneObject& o) const
    {
        return id == o.id && mesh == o.mesh && name == o.name && placement == o.placement &&
               source == o.source && supports == o.supports && hollow == o.hollow && hidden == o.hidden;
    }
};

// One plate of the project (add-multiple-plates): its models and settings.
struct Plate
{
    PlateId id = 0;
    std::string name;
    std::vector<SceneObject> objects;
    SupportPlate settings;              // raft and lift
    std::optional<PlateMotion> motion; // own lift and speed; none: the resin's
    bool operator==(const Plate&) const = default;
};

struct SceneState
{
    std::vector<Plate> plates; // never empty in a Scene
    PlateId active = 0;
    bool operator==(const SceneState&) const = default;
    // Same plates, whichever is active (switching plates is not a modification).
    [[nodiscard]] bool sameContent(const SceneState& o) const { return plates == o.plates; }
    [[nodiscard]] const Plate& activePlate() const;
    Plate& activePlate();
    [[nodiscard]] int indexOf(PlateId id) const;
};

// Caches the bounds of each object's mesh under its linear part, so moves need no vertex pass.
class BoundsCache
{
public:
    // Bounds of the object's mesh transformed by linearPart(placement) (no translation).
    const Boundsd& linearBounds(const SceneObject& object);
    // World bounds of the placed object.
    Boundsd worldBounds(const SceneObject& object);
    void copyEntry(ObjectId from, ObjectId to);
    // Number of transformedBounds() passes so far (for tests).
    std::size_t computations() const { return m_computations; }

private:
    struct Entry
    {
        const Mesh* mesh = nullptr;
        Mat3d linear;
        Boundsd bounds;
    };
    std::unordered_map<ObjectId, Entry> m_entries;
    std::size_t m_computations = 0;
};

class Scene
{
public:
    explicit Scene(BuildVolume volume);

    // The active plate's objects: every operation below works on the active plate unless it names another.
    [[nodiscard]] const std::vector<SceneObject>& objects() const { return m_history.current().activePlate().objects; }

    // Plates (add-multiple-plates).
    [[nodiscard]] const std::vector<Plate>& plates() const { return state().plates; }
    [[nodiscard]] PlateId activePlateId() const { return state().active; }
    [[nodiscard]] int activePlateIndex() const { return state().indexOf(state().active); }
    [[nodiscard]] const Plate* findPlate(PlateId id) const;
    // The plate holding an object (any plate), 0 when none.
    [[nodiscard]] PlateId plateOf(ObjectId id) const;
    // Makes a plate active without a history step; clears the selection. Returns false for an unknown id.
    bool setActivePlate(PlateId id);
    // Adds a plate with the active plate's settings and makes it active (one step). Empty name: "Plate N".
    PlateId addPlate(std::string name = {});
    // Removes a plate and its models (one step); the last plate stays. Returns false when not removed.
    bool removePlate(PlateId id);
    // Renames (one step); an empty or unchanged name changes nothing. Objects may be on any plate.
    bool renamePlate(PlateId id, std::string name);
    bool renameObject(ObjectId id, std::string name);
    // Hides or shows objects of any plate (one step); hidden ones leave the selection. Returns true if changed.
    bool setHidden(const std::vector<ObjectId>& ids, bool hidden);
    // Moves objects of any plate to another plate (0: a new plate with the active plate's settings),
    // keeping their placement; models with supports take the target's lift. One step. Returns the target id
    // (0 when nothing moved).
    PlateId moveToPlate(const std::vector<ObjectId>& ids, PlateId target);
    // The active plate's own lift and speed (none: the resin's); one step.
    void setPlateMotion(std::optional<PlateMotion> motion);
    [[nodiscard]] const std::optional<PlateMotion>& plateMotion() const { return state().activePlate().motion; }
    [[nodiscard]] const SceneObject* find(ObjectId id) const;
    [[nodiscard]] int indexOf(ObjectId id) const;
    [[nodiscard]] bool empty() const { return objects().empty(); }
    // Any model of the active plate that is printed (not hidden).
    [[nodiscard]] bool anyShown() const
    {
        return std::any_of(objects().begin(), objects().end(), [](const SceneObject& o) { return !o.hidden; });
    }
    [[nodiscard]] const BuildVolume& volume() const { return m_volume; }
    // New printer dimensions; models keep their placements (not an undo step).
    void setVolume(BuildVolume volume) { m_volume = volume; }

    [[nodiscard]] Boundsd worldBounds(ObjectId id);
    [[nodiscard]] unsigned violations(ObjectId id);
    BoundsCache& boundsCache() { return m_bounds; }

    // Adds a model resting on the plate at a free spot (D3) and selects it. Returns its id.
    ObjectId add(std::shared_ptr<const Mesh> mesh, std::string name, ModelUnit unit, double spacing,
                 std::shared_ptr<const ModelSource> source = {});
    // Adds with an exact placement (no free-spot search), e.g. a located missing model of a project.
    ObjectId addPlaced(std::shared_ptr<const Mesh> mesh, std::string name, const Placement& placement,
                       std::shared_ptr<const ModelSource> source = {},
                       std::shared_ptr<const SupportSet> supports = {},
                       std::shared_ptr<const HollowState> hollow = {}, bool hidden = false);
    // Replaces the whole scene (a project was opened): new ids, empty history and selection.
    void replaceAll(std::vector<SceneObject> objects, SupportPlate plate = {});
    // The same with plates (ids of plates and objects are new); `active` is an index into `plates`.
    void replaceAll(std::vector<Plate> plates, std::size_t active);
    // Points every object using `from` to `to` (embed / link); one history step.
    bool replaceSource(const ModelSource* from, std::shared_ptr<const ModelSource> to);
    // Several replacements (e.g. a bundle embedding every model); one history step.
    bool replaceSources(
        const std::vector<std::pair<const ModelSource*, std::shared_ptr<const ModelSource>>>& replacements);
    // The current state (for "modified since saved" comparisons).
    [[nodiscard]] const SceneState& state() const { return m_history.current(); }
    // Duplicates the given objects (same rotation, scale, unit), each at a free spot; selects the copies.
    std::vector<ObjectId> duplicate(const std::vector<ObjectId>& ids, double spacing);
    void remove(const std::vector<ObjectId>& ids);
    void clear();
    // Records a new placement for one object; mergeKey merges consecutive edits (see History).
    // gesture: part of one interactive gesture (gizmo drag): all pushes with the key form one undo step.
    bool setPlacement(ObjectId id, Placement placement, const std::string& mergeKey = {},
                      bool gesture = false);
    // Several placements as one undo step (Lay flat); unknown ids are skipped. Returns whether anything changed.
    bool setPlacements(const std::vector<std::pair<ObjectId, Placement>>& placements);
    // End / cancel a gesture started with setPlacement(id, ..., key, true).
    void endGesture(ObjectId id, const std::string& key);
    bool cancelGesture(ObjectId id, const std::string& key);
    // Row arrangement of all objects (D4).
    void arrange(double spacing);

    // Supports (one history step each). The first support of a model lifts it to plate().modelElevation(placement)
    // (with lift 0 it stays where it is).
    [[nodiscard]] const SupportPlate& plate() const { return state().activePlate().settings; }
    std::optional<SupportId> addSupport(ObjectId id, Support support);
    std::size_t removeSupports(const std::vector<std::pair<ObjectId, SupportId>>& ids);
    void clearSupports(const std::vector<ObjectId>& ids);
    // Replaces supports by (object, support id) keeping their ids; unknown ids are ignored. With `gesture`
    // all calls with the same key form one undo step until endGesture(0, key) / cancelGesture(0, key).
    // Returns true if changed.
    bool setSupports(const std::vector<std::pair<ObjectId, Support>>& supports,
                     const std::string& mergeKey = {}, bool gesture = false);
    // Replaces an object's hollow settings and drain holes (null: solid, no holes). mergeKey/gesture as in
    // setSupports. Returns true if changed.
    bool setHollow(ObjectId id, std::shared_ptr<const HollowState> hollow, const std::string& mergeKey = {},
                   bool gesture = false);
    // Changes the raft/lift settings and re-lifts every supported model.
    void setSupportPlate(SupportPlate plate);

    bool undo();
    bool redo();
    [[nodiscard]] bool canUndo() const { return m_history.canUndo(); }
    [[nodiscard]] bool canRedo() const { return m_history.canRedo(); }

    // Selection (not part of the history).
    [[nodiscard]] const std::vector<ObjectId>& selection() const { return m_selection; }
    [[nodiscard]] bool isSelected(ObjectId id) const;
    void select(ObjectId id); // only this one (0 clears)
    void toggle(ObjectId id);
    void setSelection(std::vector<ObjectId> ids);
    void selectAll();
    void clearSelection() { m_selection.clear(); }

private:
    void commit(SceneState next, const std::string& mergeKey = {}, bool gesture = false);
    void afterHistoryMove();
    std::optional<Vec2d> freeSpotFor(const SceneObject& object, const std::vector<SceneObject>& others,
                                     double spacing);

    BuildVolume m_volume;
    History<SceneState> m_history;
    std::vector<ObjectId> m_selection;
    ObjectId m_nextId = 1;
    PlateId m_nextPlateId = 1;
    BoundsCache m_bounds;
};

} // namespace resintinker::core
