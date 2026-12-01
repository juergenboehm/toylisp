#pragma once

#include "archivestore.h"
#include "objectsession.h"
#include <optional>
#include <QStringList>

namespace multidocument {

struct MULTIDOCUMENT_SESSIONS_EXPORT FileImport
{
    QString sourcePath;
    QString path;
    ObjectType type = ObjectType::Binary;
};

enum class ConflictAction { Cancel, Rename, Replace };

struct MULTIDOCUMENT_SESSIONS_EXPORT ConflictResolution
{
    ConflictAction action = ConflictAction::Cancel;
    QString path;
};

using ConflictResolver
    = std::function<ConflictResolution(const ObjectInput &, const ObjectMetadata &)>;

// Same-thread QtGui session layer; it neither owns widgets nor runs evaluators.
class MULTIDOCUMENT_SESSIONS_EXPORT MultiDocumentSession : public QObject
{
    Q_OBJECT

public:
    explicit MultiDocumentSession(QObject *parent = nullptr);

    // Starts a new unsaved session without creating file/text undo entries.
    explicit MultiDocumentSession(const MultiDocument &initialDocument, QObject *parent = nullptr);

    ~MultiDocumentSession() override;

    Manifest manifest() const;

    std::shared_ptr<ObjectSession> objectSession(const QString &objectId) const;

    bool snapshot(MultiDocument &document, QString &error) const;

    QString filePath() const;

    bool isModified() const;

    bool isObjectModified(const QString &objectId) const;

    quint64 revision() const;

    bool createObject(
        const QString &path,
        ObjectType type,
        QString &objectId,
        QString &error,
        const ConflictResolver &resolve = {});

    // Each batch is one atomic file action, including all conflict decisions.
    // Outputs, current state and both histories survive a failure or cancellation.
    bool importObjects(
        const QVector<ObjectInput> &objects,
        QStringList &objectIds,
        QString &error,
        const ConflictResolver &resolve = {});

    bool importFiles(
        const QVector<FileImport> &files,
        QStringList &objectIds,
        QString &error,
        const ConflictResolver &resolve = {});

    bool renameObject(
        const QString &objectId,
        const QString &path,
        QString &error,
        const ConflictResolver &resolve = {});

    bool removeObject(const QString &objectId, QString &error);

    bool replaceObject(
        const QString &objectId, ObjectType type, const QByteArray &data, QString &error);

    bool setMainObjectId(const QString &objectId, QString &error);

    bool setStyleSheetObjectId(const QString &objectId, QString &error);

    bool canUndoFileAction() const;

    bool canRedoFileAction() const;

    QString undoFileActionText() const;

    QString redoFileActionText() const;

    bool undoFileAction(QString &error);

    bool redoFileAction(QString &error);

    bool load(
        const QString &path,
        const ArchiveStore &store,
        QString &error,
        const CancellationCheck &cancelled = {});

    bool save(
        const QString &path,
        const ArchiveStore &store,
        QString &error,
        const CancellationCheck &cancelled = {});

    bool exportObject(
        const QString &path,
        const QString &objectId,
        const ArchiveStore &store,
        QString &error,
        const CancellationCheck &cancelled = {});

signals:
    void contentsChanged();

    void storageStateChanged();

    void fileHistoryChanged();

private:
    struct Entry
    {
        ObjectMetadata metadata;
        std::shared_ptr<ObjectSession> content;
    };

    struct State
    {
        QString mainId;
        QString styleSheetId;
        QVector<Entry> objects;
    };

    struct FileAction
    {
        State before;
        State after;
        QString text;
    };

    static int indexOf(const State &state, const QString &objectId);

    static int indexAtPath(const State &state, const QString &path);

    static bool sameStructure(const State &left, const State &right);

    static void clearInvalidSelections(State &state);

    bool canStartOperation(QString &error) const;

    Manifest manifestFor(const State &state) const;

    bool snapshotFor(const State &state, MultiDocument &document, QString &error) const;

    std::shared_ptr<ObjectSession> makeContent(ObjectType type, const QByteArray &data);

    State stateFor(const MultiDocument &document);

    bool addInputs(
        const QVector<ObjectInput> &objects,
        const QString &label,
        QStringList &objectIds,
        QString &error,
        const ConflictResolver &resolve);

    bool choosePath(
        const State &state,
        ObjectInput &input,
        int &existing,
        QString &error,
        const ConflictResolver &resolve,
        const QString &selfId = {}) const;

    bool commit(const State &state, const QString &label, QString &error);

    void applyState(const State &state);

    void notifyContentsChanged();

    QString documentId;
    State current;
    QVector<FileAction> history;
    int nextAction = 0;
    QString archivePath;
    std::optional<MultiDocument> savedDocument;
    quint64 currentRevision = 0;
    bool busy = false;
};

} // namespace multidocument
