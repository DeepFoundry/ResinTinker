#include "resintinker/core/scene.hpp"

#include <algorithm>

namespace resintinker::core {

const Boundsd& BoundsCache::linearBounds(const SceneObject& object)
{
    const Mat3d linear = linearPart(object.placement);
    Entry& e = m_entries[object.id];
    if (e.mesh != object.mesh.get() || !(e.linear == linear) || !e.bounds.valid) {
        e.mesh = object.mesh.get();
        e.linear = linear;
        e.bounds = object.mesh ? transformedBounds(object.mesh->positions(), linear) : Boundsd{};
        ++m_computations;
    }
    return e.bounds;
}

Boundsd BoundsCache::worldBounds(const SceneObject& object)
{
    return solvePlacement(object.placement, linearBounds(object)).bounds;
}

void BoundsCache::copyEntry(ObjectId from, ObjectId to)
{
    const auto it = m_entries.find(from);
    if (it != m_entries.end()) {
        m_entries[to] = it->second;
    }
}

const Plate& SceneState::activePlate() const
{
    const int i = indexOf(active);
    return plates[static_cast<std::size_t>(i < 0 ? 0 : i)];
}

Plate& SceneState::activePlate()
{
    const int i = indexOf(active);
    return plates[static_cast<std::size_t>(i < 0 ? 0 : i)];
}

int SceneState::indexOf(PlateId id) const
{
    for (std::size_t i = 0; i < plates.size(); ++i) {
        if (plates[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Scene::Scene(BuildVolume volume) : m_volume(volume)
{
    replaceAll(std::vector<SceneObject>{});
}

const Plate* Scene::findPlate(PlateId id) const
{
    const int i = state().indexOf(id);
    return i < 0 ? nullptr : &plates()[static_cast<std::size_t>(i)];
}

PlateId Scene::plateOf(ObjectId id) const
{
    for (const Plate& p : plates()) {
        for (const SceneObject& o : p.objects) {
            if (o.id == id) {
                return p.id;
            }
        }
    }
    return 0;
}

bool Scene::setActivePlate(PlateId id)
{
    if (!findPlate(id)) {
        return false;
    }
    if (id != activePlateId()) {
        SceneState next = m_history.current();
        next.active = id;
        m_history.replaceCurrent(std::move(next));
        m_selection.clear();
    }
    return true;
}

namespace {
std::string freePlateName(const std::vector<Plate>& plates)
{
    // "Plate N" with N one more than the highest number in the existing "Plate N" names.
    long highest = 0;
    for (const Plate& p : plates) {
        if (p.name.rfind("Plate ", 0) == 0 && p.name.size() > 6) {
            const std::string digits = p.name.substr(6);
            if (std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; }) &&
                digits.size() < 9) {
                highest = std::max(highest, std::stol(digits));
            }
        }
    }
    return "Plate " + std::to_string(highest + 1);
}

// Puts supported models at the plate's lift. With lift 0 they keep their height, unless `dropToPlate` (the lift
// was just set to 0 from a lift above the raft): then they stand on the plate.
void applyLift(Plate& plate, bool dropToPlate = false)
{
    for (SceneObject& o : plate.objects) {
        if (o.supports && !o.supports->supports.empty()) {
            const double z = dropToPlate ? 0.0 : plate.settings.modelElevation(o.placement);
            o.placement.keepOnPlate = false;
            o.placement.elevation = z;
        }
    }
}
} // namespace

PlateId Scene::addPlate(std::string name)
{
    SceneState next = m_history.current();
    Plate p;
    p.id = m_nextPlateId++;
    p.name = name.empty() ? freePlateName(next.plates) : std::move(name);
    p.settings = next.activePlate().settings;
    p.motion = next.activePlate().motion;
    next.plates.push_back(p);
    next.active = p.id;
    commit(std::move(next));
    m_selection.clear();
    return p.id;
}

bool Scene::removePlate(PlateId id)
{
    SceneState next = m_history.current();
    const int i = next.indexOf(id);
    if (i < 0 || next.plates.size() < 2) {
        return false;
    }
    next.plates.erase(next.plates.begin() + i);
    if (next.active == id) {
        next.active = next.plates[static_cast<std::size_t>(std::max(0, i - 1))].id;
    }
    commit(std::move(next));
    return true;
}

bool Scene::renamePlate(PlateId id, std::string name)
{
    SceneState next = m_history.current();
    const int i = next.indexOf(id);
    if (i < 0 || name.empty() || next.plates[static_cast<std::size_t>(i)].name == name) {
        return false;
    }
    next.plates[static_cast<std::size_t>(i)].name = std::move(name);
    commit(std::move(next));
    return true;
}

bool Scene::renameObject(ObjectId id, std::string name)
{
    if (name.empty()) {
        return false;
    }
    SceneState next = m_history.current();
    for (Plate& p : next.plates) {
        for (SceneObject& o : p.objects) {
            if (o.id == id) {
                if (o.name == name) {
                    return false;
                }
                o.name = std::move(name);
                commit(std::move(next));
                return true;
            }
        }
    }
    return false;
}

bool Scene::setHidden(const std::vector<ObjectId>& ids, bool hidden)
{
    SceneState next = m_history.current();
    bool changed = false;
    for (Plate& p : next.plates) {
        for (SceneObject& o : p.objects) {
            if (o.hidden != hidden && std::find(ids.begin(), ids.end(), o.id) != ids.end()) {
                o.hidden = hidden;
                changed = true;
            }
        }
    }
    if (!changed) {
        return false;
    }
    commit(std::move(next));
    if (hidden) {
        std::vector<ObjectId> sel = selection();
        std::erase_if(sel, [&](ObjectId id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); });
        setSelection(std::move(sel));
    }
    return true;
}

PlateId Scene::moveToPlate(const std::vector<ObjectId>& ids, PlateId target)
{
    SceneState next = m_history.current();
    if (target == 0) {
        Plate p;
        p.id = m_nextPlateId++;
        p.name = freePlateName(next.plates);
        p.settings = next.activePlate().settings;
        p.motion = next.activePlate().motion;
        next.plates.push_back(p);
        target = p.id;
    }
    const int ti = next.indexOf(target);
    if (ti < 0) {
        return 0;
    }
    // From any plate but the target (models of inactive plates are dragged in the Plates list too).
    std::vector<SceneObject> moved;
    std::vector<bool> fromLifted; // came from a plate with a lift above the raft
    for (Plate& plate : next.plates) {
        if (plate.id == target) {
            continue;
        }
        auto& from = plate.objects;
        for (auto it = from.begin(); it != from.end();) {
            if (std::find(ids.begin(), ids.end(), it->id) != ids.end()) {
                moved.push_back(std::move(*it));
                fromLifted.push_back(!plate.settings.modelOnPlate());
                it = from.erase(it);
            } else {
                ++it;
            }
        }
    }
    if (moved.empty()) {
        return 0;
    }
    Plate& to = next.plates[static_cast<std::size_t>(ti)];
    for (std::size_t i = 0; i < moved.size(); ++i) {
        SceneObject& o = moved[i];
        if (o.supports && !o.supports->supports.empty()) {
            // The target's lift; onto a lift-0 plate a model lifted by its old plate's lift stands on the plate,
            // one raised by hand stays where it is.
            const bool drop = to.settings.modelOnPlate() && fromLifted[i];
            const double z = drop ? 0.0 : to.settings.modelElevation(o.placement);
            o.placement.keepOnPlate = false;
            o.placement.elevation = z;
        }
        to.objects.push_back(std::move(o));
    }
    commit(std::move(next));
    return target;
}

void Scene::setPlateMotion(std::optional<PlateMotion> motion)
{
    SceneState next = m_history.current();
    next.activePlate().motion = motion;
    if (!(next == m_history.current())) {
        commit(std::move(next));
    }
}

const SceneObject* Scene::find(ObjectId id) const
{
    const auto& objs = objects();
    const auto it = std::find_if(objs.begin(), objs.end(), [id](const SceneObject& o) { return o.id == id; });
    return it == objs.end() ? nullptr : &*it;
}

int Scene::indexOf(ObjectId id) const
{
    const auto& objs = objects();
    for (std::size_t i = 0; i < objs.size(); ++i) {
        if (objs[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Boundsd Scene::worldBounds(ObjectId id)
{
    const SceneObject* o = find(id);
    return o ? m_bounds.worldBounds(*o) : Boundsd{};
}

unsigned Scene::violations(ObjectId id)
{
    return volumeViolations(worldBounds(id), m_volume);
}

std::optional<Vec2d> Scene::freeSpotFor(const SceneObject& object, const std::vector<SceneObject>& others,
                                        double spacing)
{
    const Boundsd lb = m_bounds.linearBounds(object);
    if (!lb.valid) {
        return std::nullopt;
    }
    std::vector<Rect> occupied;
    occupied.reserve(others.size());
    for (const SceneObject& o : others) {
        const Boundsd wb = m_bounds.worldBounds(o);
        if (wb.valid) {
            occupied.push_back({{wb.min.x, wb.min.y}, {wb.max.x, wb.max.y}});
        }
    }
    return findFreeSpot({lb.size().x, lb.size().y}, occupied, m_volume, spacing);
}

ObjectId Scene::addPlaced(std::shared_ptr<const Mesh> mesh, std::string name, const Placement& placement,
                          std::shared_ptr<const ModelSource> source,
                          std::shared_ptr<const SupportSet> supports,
                          std::shared_ptr<const HollowState> hollow, bool hidden)
{
    SceneObject obj;
    obj.id = m_nextId++;
    obj.mesh = std::move(mesh);
    obj.name = std::move(name);
    obj.placement = placement;
    obj.source = std::move(source);
    obj.supports = std::move(supports);
    obj.hollow = std::move(hollow);
    obj.hidden = hidden;
    const ObjectId id = obj.id;
    SceneState next = m_history.current();
    next.activePlate().objects.push_back(std::move(obj));
    commit(std::move(next));
    m_selection.clear();
    if (!hidden) {
        m_selection = {id};
    }
    return id;
}

void Scene::replaceAll(std::vector<SceneObject> objects, SupportPlate plate)
{
    Plate p;
    p.objects = std::move(objects);
    p.settings = plate;
    std::vector<Plate> plates;
    plates.push_back(std::move(p));
    replaceAll(std::move(plates), 0);
}

void Scene::replaceAll(std::vector<Plate> plates, std::size_t active)
{
    if (plates.empty()) {
        plates.emplace_back();
    }
    SceneState next;
    for (Plate& p : plates) {
        p.id = m_nextPlateId++;
        if (p.name.empty()) {
            p.name = "Plate " + std::to_string(next.plates.size() + 1);
        }
        for (SceneObject& o : p.objects) {
            o.id = m_nextId++;
        }
        next.plates.push_back(std::move(p));
    }
    next.active = next.plates[std::min(active, next.plates.size() - 1)].id;
    m_history.reset(std::move(next));
    m_selection.clear();
    afterHistoryMove();
}

bool Scene::replaceSource(const ModelSource* from, std::shared_ptr<const ModelSource> to)
{
    return replaceSources({{from, std::move(to)}});
}

bool Scene::replaceSources(
    const std::vector<std::pair<const ModelSource*, std::shared_ptr<const ModelSource>>>& replacements)
{
    SceneState next = m_history.current();
    bool changed = false;
    for (Plate& plate : next.plates) {
    for (SceneObject& o : plate.objects) {
        for (const auto& [from, to] : replacements) {
            if (o.source.get() == from && from != nullptr) {
                o.source = to;
                changed = true;
                break;
            }
        }
    }
    }
    if (changed) {
        commit(std::move(next));
    }
    return changed;
}

ObjectId Scene::add(std::shared_ptr<const Mesh> mesh, std::string name, ModelUnit unit, double spacing,
                    std::shared_ptr<const ModelSource> source)
{
    SceneObject obj;
    obj.id = m_nextId++;
    obj.mesh = std::move(mesh);
    obj.name = std::move(name);
    obj.source = std::move(source);
    obj.placement.unit = unit;
    SceneState next = m_history.current();
    if (const auto spot = freeSpotFor(obj, next.activePlate().objects, spacing)) {
        obj.placement.position = *spot;
    }
    const ObjectId id = obj.id;
    next.activePlate().objects.push_back(std::move(obj));
    commit(std::move(next));
    m_selection = {id};
    return id;
}

std::vector<ObjectId> Scene::duplicate(const std::vector<ObjectId>& ids, double spacing)
{
    SceneState next = m_history.current();
    std::vector<ObjectId> created;
    for (ObjectId src : ids) {
        const SceneObject* original = find(src);
        if (!original) {
            continue;
        }
        SceneObject copy = *original;
        copy.id = m_nextId++;
        (void)m_bounds.linearBounds(*original); // make sure the inherited entry is current
        m_bounds.copyEntry(original->id, copy.id);
        if (const auto spot = freeSpotFor(copy, next.activePlate().objects, spacing)) {
            copy.placement.position = *spot;
        } else {
            copy.placement.position = {};
        }
        created.push_back(copy.id);
        next.activePlate().objects.push_back(std::move(copy));
    }
    if (!created.empty()) {
        commit(std::move(next));
        m_selection = created;
    }
    return created;
}

void Scene::remove(const std::vector<ObjectId>& ids)
{
    SceneState next = m_history.current();
    std::erase_if(next.activePlate().objects,
                  [&](const SceneObject& o) { return std::find(ids.begin(), ids.end(), o.id) != ids.end(); });
    commit(std::move(next));
}

void Scene::clear()
{
    SceneState next = m_history.current();
    next.activePlate().objects.clear();
    commit(std::move(next));
}

namespace {
std::string objectKey(const std::string& key, ObjectId id)
{
    return key.empty() ? key : key + "#" + std::to_string(id);
}
} // namespace

namespace {
// Supports made before a tilt are marked as such (a turn about Z keeps them valid).
void placeObject(SceneObject& o, const Placement& placement)
{
    if (o.supports && !o.supports->supports.empty() && !o.supports->changedAfterSupports &&
        !isZRotationOrIdentity(linearPart(o.placement), linearPart(placement))) {
        auto set = std::make_shared<SupportSet>(*o.supports);
        set->changedAfterSupports = true;
        o.supports = std::move(set);
    }
    o.placement = placement;
}
} // namespace

bool Scene::setPlacement(ObjectId id, Placement placement, const std::string& mergeKey, bool gesture)
{
    const int index = indexOf(id);
    if (index < 0) {
        return false;
    }
    placement.clamp();
    SceneState next = m_history.current();
    placeObject(next.activePlate().objects[static_cast<std::size_t>(index)], placement);
    const bool changed = !(next == m_history.current());
    commit(std::move(next), objectKey(mergeKey, id), gesture);
    return changed;
}

bool Scene::setPlacements(const std::vector<std::pair<ObjectId, Placement>>& placements)
{
    SceneState next = m_history.current();
    for (auto [id, placement] : placements) {
        const int index = indexOf(id);
        if (index >= 0) {
            placement.clamp();
            placeObject(next.activePlate().objects[static_cast<std::size_t>(index)], placement);
        }
    }
    if (next == m_history.current()) {
        return false;
    }
    commit(std::move(next));
    return true;
}

void Scene::endGesture(ObjectId id, const std::string& key)
{
    m_history.endGesture(objectKey(key, id));
    afterHistoryMove();
}

bool Scene::cancelGesture(ObjectId id, const std::string& key)
{
    const bool changed = m_history.cancelGesture(objectKey(key, id));
    afterHistoryMove();
    return changed;
}

void Scene::arrange(double spacing)
{
    SceneState next = m_history.current();
    std::vector<Vec2d> sizes;
    sizes.reserve(next.activePlate().objects.size());
    for (const SceneObject& o : next.activePlate().objects) {
        const Boundsd lb = m_bounds.linearBounds(o);
        sizes.push_back(lb.valid ? Vec2d{lb.size().x, lb.size().y} : Vec2d{});
    }
    const auto centers = arrangeRows(sizes, m_volume, spacing);
    for (std::size_t i = 0; i < next.activePlate().objects.size(); ++i) {
        next.activePlate().objects[i].placement.position = centers[i];
    }
    commit(std::move(next));
}

std::optional<SupportId> Scene::addSupport(ObjectId id, Support support)
{
    const int index = indexOf(id);
    if (index < 0) {
        return std::nullopt;
    }
    SceneState next = m_history.current();
    SceneObject& o = next.activePlate().objects[static_cast<std::size_t>(index)];
    auto set = o.supports ? std::make_shared<SupportSet>(*o.supports) : std::make_shared<SupportSet>();
    if (set->supports.empty()) {
        set->changedAfterSupports = false;
        const double z = next.activePlate().settings.modelElevation(o.placement);
        o.placement.keepOnPlate = false;
        o.placement.elevation = z;
    }
    support.id = set->nextId++;
    set->supports.push_back(support);
    o.supports = std::move(set);
    commit(std::move(next));
    return support.id;
}

std::size_t Scene::removeSupports(const std::vector<std::pair<ObjectId, SupportId>>& ids)
{
    SceneState next = m_history.current();
    std::size_t removed = 0;
    for (SceneObject& o : next.activePlate().objects) {
        if (!o.supports) {
            continue;
        }
        auto set = std::make_shared<SupportSet>(*o.supports);
        const std::size_t before = set->supports.size();
        std::erase_if(set->supports, [&](const Support& s) {
            return std::find(ids.begin(), ids.end(), std::pair{o.id, s.id}) != ids.end();
        });
        if (set->supports.size() != before) {
            removed += before - set->supports.size();
            if (set->supports.empty()) {
                set->changedAfterSupports = false;
            }
            o.supports = std::move(set);
        }
    }
    if (removed > 0) {
        commit(std::move(next));
    }
    return removed;
}

void Scene::clearSupports(const std::vector<ObjectId>& ids)
{
    SceneState next = m_history.current();
    bool changed = false;
    for (SceneObject& o : next.activePlate().objects) {
        if (o.supports && !o.supports->supports.empty() &&
            std::find(ids.begin(), ids.end(), o.id) != ids.end()) {
            auto set = std::make_shared<SupportSet>();
            set->nextId = o.supports->nextId;
            o.supports = std::move(set);
            changed = true;
        }
    }
    if (changed) {
        commit(std::move(next));
    }
}

bool Scene::setSupports(const std::vector<std::pair<ObjectId, Support>>& supports,
                        const std::string& mergeKey, bool gesture)
{
    SceneState next = m_history.current();
    bool changed = false;
    for (SceneObject& o : next.activePlate().objects) {
        if (!o.supports) {
            continue;
        }
        std::shared_ptr<SupportSet> set;
        for (const auto& [objectId, support] : supports) {
            if (objectId != o.id) {
                continue;
            }
            const SupportSet& source = set ? *set : *o.supports;
            const auto it = std::find_if(source.supports.begin(), source.supports.end(),
                                         [&](const Support& s) { return s.id == support.id; });
            if (it == source.supports.end() || *it == support) {
                continue;
            }
            if (!set) {
                set = std::make_shared<SupportSet>(*o.supports);
            }
            *std::find_if(set->supports.begin(), set->supports.end(),
                          [&](const Support& s) { return s.id == support.id; }) = support;
        }
        if (set) {
            o.supports = std::move(set);
            changed = true;
        }
    }
    if (changed || gesture) {
        commit(std::move(next), objectKey(mergeKey, 0), gesture);
    }
    return changed;
}

bool Scene::setHollow(ObjectId id, std::shared_ptr<const HollowState> hollow, const std::string& mergeKey,
                      bool gesture)
{
    SceneState next = m_history.current();
    bool changed = false;
    for (SceneObject& o : next.activePlate().objects) {
        if (o.id != id) {
            continue;
        }
        const bool same = (!o.hollow && !hollow) || (o.hollow && hollow && *o.hollow == *hollow);
        if (!same) {
            o.hollow = std::move(hollow);
            changed = true;
        }
        break;
    }
    if (changed || gesture) {
        commit(std::move(next), objectKey(mergeKey, 0), gesture);
    }
    return changed;
}

void Scene::setSupportPlate(SupportPlate plate)
{
    plate.clamp();
    SceneState next = m_history.current();
    const bool dropped = plate.modelOnPlate() && !next.activePlate().settings.modelOnPlate();
    next.activePlate().settings = plate;
    applyLift(next.activePlate(), dropped);
    if (!(next == m_history.current())) {
        commit(std::move(next));
    }
}

void Scene::commit(SceneState next, const std::string& mergeKey, bool gesture)
{
    m_history.push(std::move(next), mergeKey, History<SceneState>::Clock::now(), gesture);
    afterHistoryMove();
}

bool Scene::undo()
{
    const bool moved = m_history.undo();
    afterHistoryMove();
    return moved;
}

bool Scene::redo()
{
    const bool moved = m_history.redo();
    afterHistoryMove();
    return moved;
}

void Scene::afterHistoryMove()
{
    std::erase_if(m_selection, [this](ObjectId id) { return find(id) == nullptr; });
}

bool Scene::isSelected(ObjectId id) const
{
    return std::find(m_selection.begin(), m_selection.end(), id) != m_selection.end();
}

void Scene::select(ObjectId id)
{
    m_selection.clear();
    if (id != 0 && find(id)) {
        m_selection.push_back(id);
    }
}

void Scene::toggle(ObjectId id)
{
    if (!find(id)) {
        return;
    }
    const auto it = std::find(m_selection.begin(), m_selection.end(), id);
    if (it != m_selection.end()) {
        m_selection.erase(it);
    } else {
        m_selection.push_back(id);
    }
}

void Scene::setSelection(std::vector<ObjectId> ids)
{
    m_selection.clear();
    for (ObjectId id : ids) {
        if (find(id) && !isSelected(id)) {
            m_selection.push_back(id);
        }
    }
}

void Scene::selectAll()
{
    m_selection.clear();
    for (const SceneObject& o : objects()) {
        if (!o.hidden) {
            m_selection.push_back(o.id);
        }
    }
}

} // namespace resintinker::core
