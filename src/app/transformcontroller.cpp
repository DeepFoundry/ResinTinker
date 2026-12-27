#include "transformcontroller.h"

#include "resincontroller.h"
#include "scenecontroller.h"

#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QJSEngine>
#include <QQmlEngine>
#include <QStringList>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace resintinker;

namespace {
TransformController* s_instance = nullptr;

std::string key(const char* prefix, int axis)
{
    return std::string(prefix) + static_cast<char>('0' + axis);
}

bool validAxis(int axis)
{
    return axis >= 0 && axis <= 2;
}
} // namespace

TransformController::TransformController(SceneController* scene, QObject* parent) : QObject(parent)
{
    Q_ASSERT(!s_instance);
    s_instance = this;
    connect(scene, &SceneController::objectsChanged, this, &TransformController::refresh);
    connect(scene, &SceneController::selectionChanged, this, &TransformController::refresh);
}

TransformController::~TransformController()
{
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

TransformController* TransformController::instance()
{
    return s_instance;
}

TransformController* TransformController::create(QQmlEngine*, QJSEngine*)
{
    Q_ASSERT(s_instance);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QString TransformController::hint() const
{
    const SceneController* scene = SceneController::instance();
    if (!scene || scene->count() == 0 || hasModel()) {
        return {};
    }
    return scene->selectionCount() == 0 ? tr("Select a model") : tr("Select a single model");
}

void TransformController::refresh()
{
    SceneController* scene = SceneController::instance();
    const core::ObjectId id = scene ? scene->singleSelection() : 0;
    if (m_placeOnFace && id != m_id) {
        // Place on face works on one model: another selection leaves the tool.
        m_placeOnFace = false;
        m_hovered = -1;
        m_worldFaces.clear();
        emit facesChanged();
    }
    const core::SceneObject* object = id ? scene->scene().find(id) : nullptr;
    if (m_dragging && id != m_id) {
        // The edited model went away (undo, delete, selection change): the drag ends where it is.
        m_dragging = false;
        scene->endGesture(m_id, m_dragKey);
    }
    if (!object) {
        m_id = 0;
        m_placement = {};
        m_world = {};
        m_violations = core::kInsideVolume;
    } else {
        m_id = id;
        m_placement = object->placement;
        m_world = scene->worldTransform(*object);
        const auto mc = object->mesh ? object->mesh->bounds().center() : core::Vec3{};
        m_anchorLocal = {mc.x, mc.y, mc.z};
        m_violations = core::volumeViolations(m_world.bounds, scene->scene().volume());
    }
    updateWorldFaces();
    emit placementChanged();
    emit placeOnFaceChanged();
}

double TransformController::worldSize(int axis) const
{
    return m_world.bounds.valid ? m_world.bounds.size()[axis] : 0.0;
}

QString TransformController::volumeWarning() const
{
    if (!outOfVolume()) {
        return {};
    }
    QStringList dirs;
    if (m_violations & core::kBeyondXMin)
        dirs << QStringLiteral("−X");
    if (m_violations & core::kBeyondXMax)
        dirs << QStringLiteral("+X");
    if (m_violations & core::kBeyondYMin)
        dirs << QStringLiteral("−Y");
    if (m_violations & core::kBeyondYMax)
        dirs << QStringLiteral("+Y");
    if (m_violations & core::kBelowPlate)
        dirs << tr("below the plate");
    if (m_violations & core::kAboveTop)
        dirs << tr("height");
    return tr("Outside the build volume: %1").arg(dirs.join(QStringLiteral(", ")));
}

void TransformController::commit(core::Placement next, const std::string& mergeKey)
{
    SceneController* scene = SceneController::instance();
    if (!scene || m_id == 0) {
        return;
    }
    next.clamp();
    if (next == m_placement) {
        emit placementChanged(); // let fields drop rejected/unchanged input
        return;
    }
    scene->setPlacement(m_id, next, mergeKey); // refresh() follows via objectsChanged
}

void TransformController::setProportional(bool v)
{
    if (m_proportional != v) {
        m_proportional = v;
        emit proportionalChanged();
    }
}

void TransformController::setRotationStep(double v)
{
    if (!std::isfinite(v)) {
        return;
    }
    v = std::clamp(std::abs(v), 0.1, 180.0);
    if (m_rotationStep != v) {
        m_rotationStep = v;
    }
    emit rotationStepChanged();
}

void TransformController::setPosition(int axis, double mm)
{
    if (!validAxis(axis) || !std::isfinite(mm)) {
        emit placementChanged();
        return;
    }
    core::Placement p = placement();
    if (axis == 0) {
        p.position.x = mm;
    } else if (axis == 1) {
        p.position.y = mm;
    } else {
        if (p.keepOnPlate) {
            emit placementChanged();
            return;
        }
        p.elevation = std::max(mm, minZ()); // sunk at most to one layer above the bottom
    }
    commit(p, key("pos", axis));
}

void TransformController::center()
{
    core::Placement p = placement();
    p.position = {};
    commit(p);
}

void TransformController::dropToPlate()
{
    core::Placement p = placement();
    p.elevation = 0.0;
    commit(p);
}

void TransformController::setKeepOnPlate(bool keep)
{
    core::Placement p = placement();
    if (!keep && p.keepOnPlate) {
        p.elevation = 0.0; // start editing from where the model is
    }
    p.keepOnPlate = keep;
    commit(p);
}

void TransformController::setRotation(int axis, double degrees)
{
    if (!validAxis(axis) || !std::isfinite(degrees)) {
        emit placementChanged();
        return;
    }
    core::Placement p = placement();
    p.rotationDeg[axis] = degrees;
    commit(p, key("rot", axis));
}

void TransformController::rotateStep(int axis, int sign)
{
    if (!validAxis(axis)) {
        return;
    }
    core::Placement p = placement();
    p.rotateAboutPlateAxis(axis, sign < 0 ? -m_rotationStep : m_rotationStep);
    commit(p);
}

void TransformController::setGizmoMode(int mode)
{
    mode = std::clamp(mode, 0, 3);
    if (mode != 0 && m_placeOnFace) {
        setPlaceOnFace(false); // one tool at a time
    }
    if (mode != m_gizmoMode) {
        if (m_dragging) {
            cancelDrag();
        }
        m_gizmoMode = mode;
        emit gizmoModeChanged();
    }
}

void TransformController::toggleGizmo(int mode)
{
    setGizmoMode(mode == m_gizmoMode ? 0 : mode);
}

bool TransformController::beginDrag()
{
    if (m_id == 0 || m_dragging) {
        return false;
    }
    m_dragging = true;
    m_dragStart = m_placement;
    m_dragStartAnchor = gizmoAnchor();
    m_dragKey = "gizmo" + std::to_string(++m_dragCounter);
    return true;
}

namespace {
void sendDrag(core::ObjectId id, core::Placement p, const std::string& key)
{
    if (SceneController* scene = SceneController::instance()) {
        p.clamp();
        scene->setPlacement(id, p, key, true);
    }
}
} // namespace

void TransformController::dragMove(core::Vec3d delta)
{
    if (!m_dragging) {
        return;
    }
    core::Placement p = m_dragStart;
    p.position.x += delta.x;
    p.position.y += delta.y;
    if (!p.keepOnPlate) {
        p.elevation = std::max(m_dragStart.elevation + delta.z, minZ());
    }
    sendDrag(m_id, p, m_dragKey);
}

void TransformController::dragRotate(core::Vec3d axis, double degrees)
{
    if (!m_dragging || !std::isfinite(degrees)) {
        return;
    }
    core::Placement p = m_dragStart;
    p.rotateAboutWorldAxis(axis, degrees);
    // Turn around the gizmo anchor (a fixed point of the model): the footprint center alone would follow
    // the bounding box, which changes with the angle, and make the model wander.
    SceneController* scene = SceneController::instance();
    const core::SceneObject* object = scene ? scene->scene().find(m_id) : nullptr;
    if (object) {
        const core::Vec3d pivot = m_dragStartAnchor;
        core::SceneObject preview = *object;
        preview.placement = p;
        const core::WorldTransform w = scene->worldTransform(preview);
        const core::Vec3d moved = w.linear * m_anchorLocal + w.translation;
        p.position.x += pivot.x - moved.x;
        p.position.y += pivot.y - moved.y;
    }
    sendDrag(m_id, p, m_dragKey);
}

void TransformController::dragScale(int axis, double ratio)
{
    if (!m_dragging || !std::isfinite(ratio) || ratio <= 0.0) {
        return;
    }
    core::Placement p = m_dragStart;
    if (axis < 0 || axis > 2 || m_proportional) {
        double lo = 0.0;
        double hi = std::numeric_limits<double>::infinity();
        for (int i = 0; i < 3; ++i) {
            lo = std::max(lo, core::Placement::kMinScale / p.scale[i]);
            hi = std::min(hi, core::Placement::kMaxScale / p.scale[i]);
        }
        ratio = std::clamp(ratio, lo, std::max(lo, hi));
        for (int i = 0; i < 3; ++i) {
            p.scale[i] *= ratio;
        }
    } else {
        p.scale[axis] *= ratio;
    }
    sendDrag(m_id, p, m_dragKey);
}

void TransformController::endDrag()
{
    if (!m_dragging) {
        return;
    }
    m_dragging = false;
    if (SceneController* scene = SceneController::instance()) {
        scene->endGesture(m_id, m_dragKey);
    }
}

void TransformController::cancelDrag()
{
    if (!m_dragging) {
        return;
    }
    m_dragging = false;
    if (SceneController* scene = SceneController::instance()) {
        scene->cancelGesture(m_id, m_dragKey);
    }
}

void TransformController::scaleBy(int axis, double factor, const std::string& mergeKey)
{
    if (!validAxis(axis) || !std::isfinite(factor) || factor <= 0.0) {
        emit placementChanged();
        return;
    }
    core::Placement p = placement();
    if (m_proportional) {
        double lo = 0.0;
        double hi = std::numeric_limits<double>::infinity();
        for (int i = 0; i < 3; ++i) {
            lo = std::max(lo, core::Placement::kMinScale / p.scale[i]);
            hi = std::min(hi, core::Placement::kMaxScale / p.scale[i]);
        }
        factor = std::clamp(factor, lo, std::max(lo, hi));
        for (int i = 0; i < 3; ++i) {
            p.scale[i] *= factor;
        }
    } else {
        p.scale[axis] *= factor;
    }
    commit(p, mergeKey);
}

void TransformController::setScalePercent(int axis, double percent)
{
    if (!validAxis(axis)) {
        return;
    }
    scaleBy(axis, (percent / 100.0) / placement().scale[axis], key("scale", axis));
}

void TransformController::setSize(int axis, double mm)
{
    if (!validAxis(axis)) {
        return;
    }
    const double current = worldSize(axis);
    if (current <= 0.0) {
        emit placementChanged();
        return;
    }
    scaleBy(axis, mm / current, key("size", axis));
}

void TransformController::setUnit(int unit)
{
    if (unit < 0 || unit > 2) {
        return;
    }
    core::Placement p = placement();
    p.unit = static_cast<core::ModelUnit>(unit);
    commit(p);
}

void TransformController::apply()
{
    core::Placement p = placement();
    p.apply();
    commit(p);
}

void TransformController::reset()
{
    core::Placement p = placement();
    p.reset();
    commit(p);
}

// --- Place on face, Lay flat, sinking ----------------------------------------------------------------------

double TransformController::minZ() const
{
    if (!hasModel()) {
        return 0.0;
    }
    const ResinController* resins = ResinController::instance();
    const double layer = resins ? resins->effective().layerHeightMm : 0.05;
    return -std::max(0.0, worldSize(2) - layer);
}

double TransformController::sunkDepth() const
{
    return hasModel() && !placement().keepOnPlate && placement().elevation < -1e-9 ? -placement().elevation : 0.0;
}

const TransformController::FacesEntry* TransformController::facesFor(const std::shared_ptr<const core::Mesh>& mesh)
{
    if (!mesh) {
        return nullptr;
    }
    if (const auto it = m_faces.find(mesh.get()); it != m_faces.end() && it->second.mesh.lock() == mesh) {
        return &it->second;
    }
    std::erase_if(m_faces, [](const auto& entry) { return entry.second.mesh.expired(); });
    FacesEntry& entry = m_faces[mesh.get()];
    entry = FacesEntry{};
    entry.mesh = mesh;
    const core::Mesh* key = mesh.get();
    const std::weak_ptr<const core::Mesh> weak = mesh;
    using Result = std::pair<std::shared_ptr<const core::RestingFaces>, double>;
    auto* watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, key, weak] {
        Result result = watcher->result();
        watcher->deleteLater();
        const auto it = m_faces.find(key);
        if (it == m_faces.end() || it->second.mesh.owner_before(weak) || weak.owner_before(it->second.mesh)) {
            return; // the mesh went away meanwhile
        }
        onFacesComputed(key, std::move(result.first), result.second);
    });
    watcher->setFuture(QtConcurrent::run([mesh]() -> Result {
        QElapsedTimer timer;
        timer.start();
        auto faces = std::make_shared<const core::RestingFaces>(core::restingFaces(mesh->positions()));
        return {std::move(faces), double(timer.nsecsElapsed()) / 1e6};
    }));
    return &entry;
}

void TransformController::onFacesComputed(const core::Mesh* key, std::shared_ptr<const core::RestingFaces> faces,
                                          double ms)
{
    FacesEntry& entry = m_faces[key];
    const auto mesh = entry.mesh.lock();
    if (!mesh || !faces) {
        return;
    }
    // Overlay per face: a fan over its outline, lifted a little off the hull so it does not flicker.
    const auto& b = mesh->bounds();
    const double lift = 1e-3 * double(std::hypot(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z));
    entry.overlays.clear();
    for (const core::RestingFace& f : faces->faces) {
        std::vector<float> pos;
        const core::Vec3d off = f.normal * lift;
        for (std::size_t i = 1; i + 1 < f.outline.size(); ++i) {
            for (const core::Vec3d& v : {f.outline[0], f.outline[i], f.outline[i + 1]}) {
                const core::Vec3d q = v + off;
                pos.insert(pos.end(), {float(q.x), float(q.y), float(q.z)});
            }
        }
        entry.overlays.push_back(std::make_shared<const core::Mesh>(std::move(pos)));
    }
    entry.faces = std::move(faces);
    m_lastFacesMs = ms;
    updateWorldFaces();
    if (m_layFlatPending) {
        layFlat();
    }
    emit placeOnFaceChanged();
    emit facesChanged();
}

void TransformController::updateWorldFaces()
{
    m_worldFaces.clear();
    SceneController* scene = SceneController::instance();
    const core::SceneObject* object = scene && m_id ? scene->scene().find(m_id) : nullptr;
    if (!m_placeOnFace || !object) {
        return;
    }
    const FacesEntry* entry = facesFor(object->mesh);
    if (!entry || !entry->faces) {
        return;
    }
    const core::Mat3d normalMatrix = m_world.linear.inverse().transposed();
    for (const core::RestingFace& f : entry->faces->faces) {
        WorldFace w;
        w.normal = core::normalize(normalMatrix * f.normal);
        core::Vec3d sum{};
        for (const core::Vec3d& v : f.outline) {
            w.polygon.push_back(m_world.linear * v + m_world.translation);
            sum = sum + w.polygon.back();
        }
        w.center = sum * (1.0 / double(std::max<std::size_t>(1, w.polygon.size())));
        core::Vec3d area{};
        for (std::size_t i = 0; i < w.polygon.size(); ++i) {
            area = area + core::cross(w.polygon[i], w.polygon[(i + 1) % w.polygon.size()]);
        }
        w.area = 0.5 * std::abs(core::dot(area, w.normal));
        m_worldFaces.push_back(std::move(w));
    }
}

int TransformController::faceAt(core::Vec3d origin, core::Vec3d dir) const
{
    int best = -1;
    double bestT = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < m_worldFaces.size(); ++i) {
        const WorldFace& f = m_worldFaces[i];
        const double denom = core::dot(f.normal, dir);
        if (denom >= 0.0 || f.polygon.size() < 3) {
            continue; // seen from behind
        }
        const double t = core::dot(f.normal, f.polygon[0] - origin) / denom;
        if (!(t > 0.0) || t >= bestT) {
            continue;
        }
        const core::Vec3d hit = origin + dir * t;
        bool inside = true;
        for (std::size_t k = 0; k < f.polygon.size() && inside; ++k) {
            const core::Vec3d a = f.polygon[k];
            const core::Vec3d b = f.polygon[(k + 1) % f.polygon.size()];
            inside = core::dot(core::cross(b - a, hit - a), f.normal) >= 0.0;
        }
        if (inside) {
            best = int(i);
            bestT = t;
        }
    }
    return best;
}

void TransformController::setPlaceOnFace(bool on)
{
    on = on && hasModel();
    if (on == m_placeOnFace) {
        emit placeOnFaceChanged();
        return;
    }
    if (on) {
        setGizmoMode(0);
    }
    m_placeOnFace = on;
    m_hovered = -1;
    updateWorldFaces(); // starts computing the faces when needed
    emit placeOnFaceChanged();
    emit facesChanged();
}

QString TransformController::placeOnFaceStatus() const
{
    if (!m_placeOnFace) {
        return {};
    }
    if (!facesReady()) {
        return tr("Finding flat faces…");
    }
    if (m_worldFaces.empty()) {
        return tr("No flat face to rest on");
    }
    return tr("Click a highlighted face to put it on the plate · Esc leaves");
}

bool TransformController::facesReady() const
{
    SceneController* scene = SceneController::instance();
    const core::SceneObject* object = scene && m_id ? scene->scene().find(m_id) : nullptr;
    if (!object || !object->mesh) {
        return false;
    }
    const auto it = m_faces.find(object->mesh.get());
    return it != m_faces.end() && it->second.faces && it->second.mesh.lock() == object->mesh;
}

std::vector<TransformController::FaceDisplay> TransformController::faceDisplay() const
{
    std::vector<FaceDisplay> out;
    SceneController* scene = SceneController::instance();
    const core::SceneObject* object = scene && m_id ? scene->scene().find(m_id) : nullptr;
    if (!m_placeOnFace || !object || !facesReady()) {
        return out;
    }
    const FacesEntry& entry = m_faces.at(object->mesh.get());
    for (std::size_t i = 0; i < entry.overlays.size(); ++i) {
        out.push_back({entry.overlays[i], int(i) == m_hovered});
    }
    return out;
}

bool TransformController::hoverFace(core::Vec3d origin, core::Vec3d dir)
{
    if (!m_placeOnFace) {
        return false;
    }
    QElapsedTimer timer;
    timer.start();
    const int face = faceAt(origin, dir);
    m_lastHoverMs = double(timer.nsecsElapsed()) / 1e6;
    if (face == m_hovered) {
        return false;
    }
    m_hovered = face;
    emit facesChanged();
    return true;
}

bool TransformController::clickFace(core::Vec3d origin, core::Vec3d dir)
{
    SceneController* scene = SceneController::instance();
    const core::SceneObject* object = scene && m_id ? scene->scene().find(m_id) : nullptr;
    const int face = m_placeOnFace ? faceAt(origin, dir) : -1;
    if (!object || face < 0 || !facesReady()) {
        return false;
    }
    const core::RestingFace& f = m_faces.at(object->mesh.get()).faces->faces[std::size_t(face)];
    core::Placement p = placement();
    p.putDown(f.normal);
    p.keepOnPlate = true;
    setPlaceOnFace(false);
    commit(p);
    return true;
}

bool TransformController::canLayFlat() const
{
    const SceneController* scene = SceneController::instance();
    return scene && scene->selectionCount() > 0;
}

void TransformController::layFlat()
{
    SceneController* scene = SceneController::instance();
    if (!scene) {
        return;
    }
    if (!m_layFlatPending) {
        m_layFlatIds = scene->scene().selection();
    }
    bool pending = false;
    std::vector<std::pair<core::ObjectId, core::Placement>> placements;
    for (const core::ObjectId id : m_layFlatIds) {
        const core::SceneObject* object = scene->scene().find(id);
        if (!object) {
            continue; // deleted meanwhile
        }
        const FacesEntry* entry = facesFor(object->mesh);
        if (!entry || !entry->faces) {
            pending = true;
            continue;
        }
        if (entry->faces->faces.empty()) {
            continue;
        }
        core::Placement p = object->placement;
        p.putDown(entry->faces->faces.front().normal); // the largest stable face
        p.keepOnPlate = true;
        placements.emplace_back(id, p);
    }
    if (pending) {
        if (!m_layFlatPending) {
            m_layFlatPending = true;
            emit placeOnFaceChanged();
        }
        return; // runs again when the faces are there
    }
    m_layFlatPending = false;
    m_layFlatIds.clear();
    emit placeOnFaceChanged();
    if (!placements.empty()) {
        scene->setPlacements(placements);
    }
}
