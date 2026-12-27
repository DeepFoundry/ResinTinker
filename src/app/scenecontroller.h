#pragma once

#include "resintinker/core/mesh.hpp"
#include "resintinker/core/result.hpp"
#include "resintinker/core/scene.hpp"
#include "resintinker/project/project.hpp"

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QMatrix4x4>
#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include <set>

class QQmlEngine;
class QJSEngine;
class SceneController;

QMatrix4x4 toQMatrix(const resintinker::core::WorldTransform& w);

// Rows of the model list (left panel).
class ModelListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        TrianglesRole,
        OutOfVolumeRole,
        SelectedRole,
        ObjectIdRole,
        MissingRole,  // a project model whose linked file was not found (row after the scene objects)
        ChangedRole,  // the linked file changed since the project was saved
        EmbeddedRole, // stored inside the project file
        LinkedRole,   // has a source file it can be linked to
        SupportCountRole,
        SupportsChangedRole, // tilted or scaled after the supports were placed
        HollowedRole,        // Hollow on
        HiddenRole           // hidden: not drawn, not sliced
    };

    explicit ModelListModel(SceneController* scene);
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Called by the controller after the scene changed.
    void refresh(bool structureChanged);

private:
    SceneController* m_scene;
    int m_rows = 0;
};

// Rows of the plate tree (Plates block): one per plate, with its models as a list for inactive plates
// (the active plate's rows come from ModelListModel).
class PlateListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        ModelCountRole,
        ActiveRole,
        ModelsRole, // [{name, objectId, missing, outOfVolume, supportCount}] of the plate
        PlateIdRole
    };

    explicit PlateListModel(SceneController* scene);
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void refresh();

private:
    SceneController* m_scene;
    int m_rows = 0;
};

// A model of an opened project whose linked file was not found: kept (with its placement) until located,
// removed or the project is closed; saved back unchanged.
struct MissingModel
{
    QString name;
    resintinker::core::Placement placement;
    resintinker::project::SourceRecord source;
    std::shared_ptr<const resintinker::core::SupportSet> supports;
    std::shared_ptr<const resintinker::core::HollowState> hollow;
    resintinker::core::PlateId plate = 0; // the plate it belongs to
    bool hidden = false;
};

// A loaded model file: the mesh (vertices centered once) and where it came from.
struct LoadedModel
{
    resintinker::core::Result<resintinker::core::Mesh> mesh = resintinker::core::Error{"not loaded"};
    std::shared_ptr<const resintinker::core::ModelSource> source;
};
// Reads, hashes and parses a model file (any thread). `embeddedBytes` keeps the bytes in the source.
LoadedModel loadModelFile(const QString& path, bool embed);
LoadedModel loadModelBytes(std::vector<char> bytes, const QString& path, const QString& extension,
                           bool embed);

// The models on the plate (QML singleton `Scene`): loading, list, selection, delete, duplicate,
// arrange, scene-wide undo/redo and the inch hint. GUI thread only. See openspec design
// "add-multiple-models" (D5).
class SceneController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Scene)
    QML_SINGLETON

    Q_PROPERTY(int count READ count NOTIFY objectsChanged)
    Q_PROPERTY(int loadingCount READ loadingCount NOTIFY loadingCountChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY objectsChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY objectsChanged)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(QString title READ title NOTIFY objectsChanged)
    Q_PROPERTY(ModelListModel* models READ models CONSTANT)
    Q_PROPERTY(PlateListModel* plates READ plates CONSTANT)
    Q_PROPERTY(int plateCount READ plateCount NOTIFY platesChanged)
    Q_PROPERTY(int activePlate READ activePlate NOTIFY platesChanged)
    Q_PROPERTY(QString activePlateName READ activePlateName NOTIFY platesChanged)
    Q_PROPERTY(bool inchHintVisible READ inchHintVisible NOTIFY inchHintChanged)
    Q_PROPERTY(QString inchHintText READ inchHintText NOTIFY inchHintChanged)

public:
    explicit SceneController(resintinker::core::BuildVolume volume, QObject* parent = nullptr);
    // The current printer changed: re-evaluates the volume check (models stay where they are).
    void setBuildVolume(resintinker::core::BuildVolume volume);
    ~SceneController() override;

    static SceneController* instance();
    static SceneController* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);

    resintinker::core::Scene& scene() { return m_scene; }
    const resintinker::core::Scene& scene() const { return m_scene; }

    // Models on the active plate, missing ones included.
    int count() const { return static_cast<int>(m_scene.objects().size() + activeMissing().size()); }
    PlateListModel* plates() { return &m_plates; }
    int plateCount() const { return static_cast<int>(m_scene.plates().size()); }
    int activePlate() const { return m_scene.activePlateIndex(); }
    QString activePlateName() const;
    // Indices into missing() of the active plate's missing models, in order.
    std::vector<std::size_t> activeMissing() const;
    std::vector<std::size_t> missingOf(resintinker::core::PlateId plate) const;
    int loadingCount() const { return m_loadingCount; }
    bool canUndo() const { return m_scene.canUndo(); }
    bool canRedo() const { return m_scene.canRedo(); }
    int selectionCount() const { return static_cast<int>(m_scene.selection().size()); }
    QString title() const;
    ModelListModel* models() { return &m_list; }
    bool inchHintVisible() const { return m_inchHintId != 0; }
    QString inchHintText() const;

    // The single selected object, or 0.
    resintinker::core::ObjectId singleSelection() const;
    // World transform of an object (bounds cached).
    resintinker::core::WorldTransform worldTransform(const resintinker::core::SceneObject& object);
    unsigned violations(const resintinker::core::SceneObject& object);
    // Union of the world bounds of the given objects (all objects when `ids` is empty).
    resintinker::core::Boundsd boundsOf(const std::vector<resintinker::core::ObjectId>& ids);
    // Placement change from the Transform panel (one history step, merged by key).
    // Several placements as one undo step (Lay flat).
    void setPlacements(const std::vector<std::pair<resintinker::core::ObjectId, resintinker::core::Placement>>& placements);
    void setPlacement(resintinker::core::ObjectId id, const resintinker::core::Placement& placement,
                      const std::string& mergeKey, bool gesture = false);
    void endGesture(resintinker::core::ObjectId id, const std::string& key);
    void cancelGesture(resintinker::core::ObjectId id, const std::string& key);

    // Files are loaded in parallel in the background and added as they finish.
    Q_INVOKABLE void addFiles(const QList<QUrl>& urls);
    Q_INVOKABLE void addFile(const QUrl& url) { addFiles({url}); }
    Q_INVOKABLE void removeAt(int row);
    Q_INVOKABLE void removeSelected();
    Q_INVOKABLE void clear();
    Q_INVOKABLE void duplicateSelected();
    Q_INVOKABLE void arrange();
    // modifiers: Qt::KeyboardModifiers (Ctrl toggles, Shift selects a range in the list).
    Q_INVOKABLE void selectRow(int row, int modifiers);
    // From the viewport: 0 means empty space.
    void selectObject(resintinker::core::ObjectId id, Qt::KeyboardModifiers modifiers);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void acceptInchHint();
    // Plates (add-multiple-plates); indices are rows of `plates`.
    Q_INVOKABLE void setActivePlate(int index);
    Q_INVOKABLE void addPlate();
    Q_INVOKABLE void removePlate(int index);
    Q_INVOKABLE void renamePlate(int index, const QString& name);
    // A model row of the active plate (missing rows included) or, with objectId, a model on any plate.
    Q_INVOKABLE void renameModel(int row, const QString& name);
    Q_INVOKABLE void renameObject(qulonglong objectId, const QString& name);
    // Hides or shows a model of any plate (one undo step); hidden models are not drawn, sliced or checked.
    Q_INVOKABLE void setObjectHidden(qulonglong objectId, bool hidden);
    // Moves the selected models (the row's model when it is not selected; row −1: the selection) to the plate
    // at `index` (−1: a new plate). The active plate stays active.
    Q_INVOKABLE void moveToPlate(int row, int index);
    // Moves one model of any plate (a drag in the Plates list) to the plate at index (−1: a new plate).
    Q_INVOKABLE void moveObjectToPlate(qulonglong objectId, int index);
    // Makes the object's plate active and selects it (a click on a model of an inactive plate).
    Q_INVOKABLE void showObject(qulonglong objectId);
    // Rows of the model list.
    bool isMissingRow(int row) const;
    Q_INVOKABLE bool isRowSelected(int row) const
    {
        const auto* o = objectAtRow(row);
        return o && m_scene.isSelected(o->id);
    }
    const resintinker::core::SceneObject* objectAtRow(int row) const;

    // Project support.
    const std::vector<MissingModel>& missing() const { return m_missing; }
    // Replaces everything (project opened / new project). `missing[i].plate` is an index into `plates` here.
    void replaceAll(std::vector<resintinker::core::SceneObject> objects, std::vector<MissingModel> missing,
                    std::set<const resintinker::core::ModelSource*> changed,
                    resintinker::core::SupportPlate plate = {});
    void replaceAll(std::vector<resintinker::core::Plate> plates, std::size_t active,
                    std::vector<MissingModel> missing, std::set<const resintinker::core::ModelSource*> changed);
    // The active plate's settings changed through scene() (raft/lift, motion).
    void plateSettingsEdited() { sceneChanged(false); }
    bool isChanged(const resintinker::core::ModelSource* source) const { return m_changed.contains(source); }
    // Turns a missing row into a model loaded from `model` (keeps its placement).
    void resolveMissing(int row, LoadedModel model);
    void replaceSource(const resintinker::core::ModelSource* from,
                       std::shared_ptr<const resintinker::core::ModelSource> to);
    void replaceSources(const std::vector<std::pair<const resintinker::core::ModelSource*,
                                                    std::shared_ptr<const resintinker::core::ModelSource>>>&
                            replacements);
    // Supports changed the scene through scene() (SupportController): refresh the list and notify.
    void supportsEdited() { sceneChanged(false); }
signals:
    void missingChanged();

public:
    Q_INVOKABLE void dismissInchHint();

signals:
    // Objects were added/removed or placements changed.
    void objectsChanged();
    void selectionChanged();
    void loadingCountChanged();
    void inchHintChanged();
    // Plates were added, removed, renamed or switched (also emitted with objectsChanged).
    void platesChanged();
    // The active plate changed (after platesChanged/objectsChanged).
    void activePlateChanged();
    void loadFailed(const QString& message);
    // A model was added on an empty plate (the camera should frame it).
    void firstModelAdded();
    // A file finished loading and was added; `ms` is the time since the load was requested.
    void modelLoaded(double ms);
    // A model file from disk was added to the plate (Open, drop, Home, command line; not through a project).
    void fileAdded(const QString& path);

private:
    void onLoaded(const QString& path, LoadedModel result, qint64 startNs);
    void sceneChanged(bool structure);
    void setInchHint(resintinker::core::ObjectId id);
    double spacing() const;

    resintinker::core::Scene m_scene;
    std::vector<MissingModel> m_missing;
    std::set<const resintinker::core::ModelSource*> m_changed;
    ModelListModel m_list;
    PlateListModel m_plates;
    resintinker::core::PlateId m_lastActive = 0;
    int m_loadingCount = 0;
    QElapsedTimer m_clock;
    int m_anchorRow = -1;
    resintinker::core::ObjectId m_inchHintId = 0;
    resintinker::core::Placement m_inchHintPlacement;
};
