#pragma once

#include "resintinker/core/hull.hpp"
#include "resintinker/core/placement.hpp"
#include "resintinker/core/scene.hpp"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <unordered_map>
#include <vector>

class QQmlEngine;
class SceneController;
class QJSEngine;

// Transform panel backend (QML singleton `Transform`): field values and actions for the single
// selected model. Placements live in the scene (SceneController), which also owns undo/redo and
// the bounds cache. GUI thread only. See openspec designs "add-transforms" and "add-multiple-models".
class TransformController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Transform)
    QML_SINGLETON

    // True when exactly one model is selected (the panel is editable).
    Q_PROPERTY(bool hasModel READ hasModel NOTIFY placementChanged)
    // Empty, "Select a model" or "Select a single model" (only when models are on the plate).
    Q_PROPERTY(QString hint READ hint NOTIFY placementChanged)
    Q_PROPERTY(double posX READ posX NOTIFY placementChanged)
    Q_PROPERTY(double posY READ posY NOTIFY placementChanged)
    Q_PROPERTY(double posZ READ posZ NOTIFY placementChanged)
    Q_PROPERTY(bool keepOnPlate READ keepOnPlate NOTIFY placementChanged)
    Q_PROPERTY(double rotX READ rotX NOTIFY placementChanged)
    Q_PROPERTY(double rotY READ rotY NOTIFY placementChanged)
    Q_PROPERTY(double rotZ READ rotZ NOTIFY placementChanged)
    Q_PROPERTY(double scaleX READ scaleX NOTIFY placementChanged)
    Q_PROPERTY(double scaleY READ scaleY NOTIFY placementChanged)
    Q_PROPERTY(double scaleZ READ scaleZ NOTIFY placementChanged)
    Q_PROPERTY(double sizeX READ sizeX NOTIFY placementChanged)
    Q_PROPERTY(double sizeY READ sizeY NOTIFY placementChanged)
    Q_PROPERTY(double sizeZ READ sizeZ NOTIFY placementChanged)
    // 0 = mm, 1 = cm, 2 = inch
    Q_PROPERTY(int unit READ unit NOTIFY placementChanged)
    Q_PROPERTY(bool canApply READ canApply NOTIFY placementChanged)
    Q_PROPERTY(bool outOfVolume READ outOfVolume NOTIFY placementChanged)
    // Empty when the model fits; otherwise names the exceeded directions.
    Q_PROPERTY(QString volumeWarning READ volumeWarning NOTIFY placementChanged)
    // UI state (not part of the undo history).
    Q_PROPERTY(bool proportional READ proportional WRITE setProportional NOTIFY proportionalChanged)
    Q_PROPERTY(double rotationStep READ rotationStep WRITE setRotationStep NOTIFY rotationStepChanged)
    // 0 = none, 1 = move, 2 = rotate, 3 = scale (core::GizmoMode).
    Q_PROPERTY(int gizmoMode READ gizmoMode WRITE setGizmoMode NOTIFY gizmoModeChanged)
    // Place on face (L): the single selected model's resting faces are highlighted; a click puts one down.
    Q_PROPERTY(bool placeOnFace READ placeOnFace NOTIFY placeOnFaceChanged)
    Q_PROPERTY(QString placeOnFaceStatus READ placeOnFaceStatus NOTIFY placeOnFaceChanged)
    // Lay flat: every selected model on its largest face; busy while faces are still being computed.
    Q_PROPERTY(bool canLayFlat READ canLayFlat NOTIFY placeOnFaceChanged)
    Q_PROPERTY(bool layFlatBusy READ layFlatBusy NOTIFY placeOnFaceChanged)
    // Lowest Z the Move field takes (negative: sunk, down to the height minus one layer) and the sunk depth.
    Q_PROPERTY(double minZ READ minZ NOTIFY placementChanged)
    Q_PROPERTY(double sunkDepth READ sunkDepth NOTIFY placementChanged)

public:
    // Not default-constructible on purpose: QML must use create() (the instance made in main()).
    explicit TransformController(SceneController* scene, QObject* parent = nullptr);
    ~TransformController() override;

    static TransformController* instance();
    static TransformController* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);

    bool hasModel() const { return m_id != 0; }
    QString hint() const;
    // Placement of the edited (single selected) model; defaults when none.
    const resintinker::core::Placement& placement() const { return m_placement; }
    // World-space bounds of the edited model.
    const resintinker::core::Boundsd& worldBounds() const { return m_world.bounds; }
    // Gizmo anchor: a fixed point of the model (its mesh's own bounding-box center) in world space. It moves
    // with the model but not when the model turns, so the gizmo does not wander with the bounding box.
    resintinker::core::Vec3d gizmoAnchor() const { return m_world.linear * m_anchorLocal + m_world.translation; }

    double posX() const { return placement().position.x; }
    double posY() const { return placement().position.y; }
    double posZ() const { return placement().effectiveElevation(); }
    bool keepOnPlate() const { return placement().keepOnPlate; }
    double rotX() const { return placement().rotationDeg.x; }
    double rotY() const { return placement().rotationDeg.y; }
    double rotZ() const { return placement().rotationDeg.z; }
    double scaleX() const { return placement().scale.x * 100.0; }
    double scaleY() const { return placement().scale.y * 100.0; }
    double scaleZ() const { return placement().scale.z * 100.0; }
    double sizeX() const { return worldSize(0); }
    double sizeY() const { return worldSize(1); }
    double sizeZ() const { return worldSize(2); }
    int unit() const { return static_cast<int>(placement().unit); }
    bool canApply() const { return hasModel() && placement().hasDelta(); }
    bool outOfVolume() const { return m_violations != resintinker::core::kInsideVolume; }
    QString volumeWarning() const;
    bool proportional() const { return m_proportional; }
    void setProportional(bool v);
    double rotationStep() const { return m_rotationStep; }
    void setRotationStep(double v);

    // Axis: 0 = X, 1 = Y, 2 = Z.
    Q_INVOKABLE void setPosition(int axis, double mm);
    Q_INVOKABLE void center();
    Q_INVOKABLE void dropToPlate();
    Q_INVOKABLE void setKeepOnPlate(bool keep);
    Q_INVOKABLE void setRotation(int axis, double degrees);
    // sign: +1 or -1; rotates by rotationStep around the plate axis.
    Q_INVOKABLE void rotateStep(int axis, int sign);
    Q_INVOKABLE void setScalePercent(int axis, double percent);
    Q_INVOKABLE void setSize(int axis, double mm);
    Q_INVOKABLE void setUnit(int unit);
    int gizmoMode() const { return m_gizmoMode; }
    void setGizmoMode(int mode);
    // Turns `mode` on, or off when it is already active.
    Q_INVOKABLE void toggleGizmo(int mode);

    // Gizmo drags: values are relative to the placement at beginDrag(); one drag is one undo step.
    bool beginDrag();
    bool dragging() const { return m_dragging; }
    void dragMove(resintinker::core::Vec3d deltaMm);
    void dragRotate(resintinker::core::Vec3d worldAxis, double degrees);
    // axis 0..2, or -1 for uniform; with the proportional lock every axis scales.
    void dragScale(int axis, double ratio);
    void endDrag();
    void cancelDrag();

    Q_INVOKABLE void apply();
    Q_INVOKABLE void reset();

    bool placeOnFace() const { return m_placeOnFace; }
    Q_INVOKABLE void setPlaceOnFace(bool on);
    Q_INVOKABLE void togglePlaceOnFace() { setPlaceOnFace(!m_placeOnFace); }
    QString placeOnFaceStatus() const;
    bool canLayFlat() const;
    bool layFlatBusy() const { return m_layFlatPending; }
    Q_INVOKABLE void layFlat();
    double minZ() const;
    double sunkDepth() const;

    // Viewport: the highlighted faces of the edited model (mesh coordinates; drawn with worldTransform()).
    struct FaceDisplay
    {
        std::shared_ptr<const resintinker::core::Mesh> mesh;
        bool hovered = false;
    };
    std::vector<FaceDisplay> faceDisplay() const;
    const resintinker::core::WorldTransform& worldTransform() const { return m_world; }
    // World-space ray under the cursor; returns whether the hovered face changed.
    bool hoverFace(resintinker::core::Vec3d origin, resintinker::core::Vec3d dir);
    // Puts the face under the ray down and leaves the tool; false when the ray hits no face.
    bool clickFace(resintinker::core::Vec3d origin, resintinker::core::Vec3d dir);
    int hoveredFace() const { return m_hovered; }
    // World-space faces of the edited model (self-tests pick targets from them).
    struct WorldFace
    {
        std::vector<resintinker::core::Vec3d> polygon;
        resintinker::core::Vec3d normal;
        resintinker::core::Vec3d center;
        double area = 0;
    };
    const std::vector<WorldFace>& worldFaces() const { return m_worldFaces; }
    // Self-tests: whether the edited model's faces are ready, and how long the last computation took.
    bool facesReady() const;
    double lastFacesMs() const { return m_lastFacesMs; }
    double lastHoverMs() const { return m_lastHoverMs; }

signals:
    void placementChanged();
    void proportionalChanged();
    void rotationStepChanged();
    void gizmoModeChanged();
    void placeOnFaceChanged();
    // The highlighted faces changed (shown, hidden, hovered, computed).
    void facesChanged();

private:
    // Sends `next` to the scene as one (mergeable) history step.
    void commit(resintinker::core::Placement next, const std::string& mergeKey = {});
    // Re-reads the selected object's placement and bounds from the scene.
    void refresh();
    double worldSize(int axis) const;
    // Multiplies the scale so that axis `axis` gets factor `factor` relative to now; with the
    // proportional lock all axes get it, limited so that no axis leaves the valid range.
    void scaleBy(int axis, double factor, const std::string& mergeKey);

    struct FacesEntry
    {
        std::weak_ptr<const resintinker::core::Mesh> mesh;
        std::shared_ptr<const resintinker::core::RestingFaces> faces; // null while computing
        std::vector<std::shared_ptr<const resintinker::core::Mesh>> overlays;
    };
    // The faces of `mesh`; starts computing them in a worker when not there yet (null until ready).
    const FacesEntry* facesFor(const std::shared_ptr<const resintinker::core::Mesh>& mesh);
    void onFacesComputed(const resintinker::core::Mesh* key, std::shared_ptr<const resintinker::core::RestingFaces> faces,
                         double ms);
    void updateWorldFaces();
    int faceAt(resintinker::core::Vec3d origin, resintinker::core::Vec3d dir) const;

    std::unordered_map<const resintinker::core::Mesh*, FacesEntry> m_faces;
    std::vector<WorldFace> m_worldFaces;
    bool m_placeOnFace = false;
    bool m_layFlatPending = false;
    std::vector<resintinker::core::ObjectId> m_layFlatIds;
    int m_hovered = -1;
    double m_lastFacesMs = 0;
    double m_lastHoverMs = 0;
    resintinker::core::ObjectId m_id = 0;
    resintinker::core::Placement m_placement;
    resintinker::core::WorldTransform m_world;
    resintinker::core::Vec3d m_anchorLocal{};
    unsigned m_violations = resintinker::core::kInsideVolume;
    bool m_proportional = true;
    double m_rotationStep = 45.0;
    int m_gizmoMode = 0;
    bool m_dragging = false;
    resintinker::core::Placement m_dragStart;
    resintinker::core::Vec3d m_dragStartAnchor{};
    std::string m_dragKey;
    unsigned m_dragCounter = 0;
};
