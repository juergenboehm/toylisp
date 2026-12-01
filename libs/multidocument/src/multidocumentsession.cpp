#include "multidocument/multidocumentsession.h"

#include "multidocument/documentlimits.h"
#include "multidocument/internalpath.h"
#include <utility>
#include <QFile>
#include <QScopedValueRollback>
#include <QSet>
#include <QUuid>

namespace multidocument {

MultiDocumentSession::MultiDocumentSession(QObject *parent)
    : MultiDocumentSession(MultiDocument(), parent)
{}

MultiDocumentSession::MultiDocumentSession(const MultiDocument &document, QObject *parent)
    : QObject(parent)
{
    documentId = document.id();
    current = stateFor(document);
    for (const auto &entry : current.objects)
        entry.content->activate();
}

MultiDocumentSession::~MultiDocumentSession()
{
    busy = true;
    for (const auto &entry : current.objects)
        entry.content->deactivate();
}

int MultiDocumentSession::indexOf(const State &state, const QString &objectId)
{
    for (int index = 0; index < state.objects.size(); ++index) {
        if (state.objects[index].metadata.id == objectId)
            return index;
    }
    return -1;
}

int MultiDocumentSession::indexAtPath(const State &state, const QString &path)
{
    for (int index = 0; index < state.objects.size(); ++index) {
        if (state.objects[index].metadata.path == path)
            return index;
    }
    return -1;
}

bool MultiDocumentSession::sameStructure(const State &left, const State &right)
{
    if (left.mainId != right.mainId || left.styleSheetId != right.styleSheetId
        || left.objects.size() != right.objects.size()) {
        return false;
    }
    for (int i = 0; i < left.objects.size(); ++i) {
        const auto &a = left.objects[i];
        const auto &b = right.objects[i];
        if (a.metadata.id != b.metadata.id || a.metadata.path != b.metadata.path
            || a.metadata.type != b.metadata.type || a.content != b.content) {
            return false;
        }
    }
    return true;
}

void MultiDocumentSession::clearInvalidSelections(State &state)
{
    const auto mainIndex = indexOf(state, state.mainId);
    if (mainIndex < 0
        || (state.objects[mainIndex].metadata.type != ObjectType::Text
            && state.objects[mainIndex].metadata.type != ObjectType::Html)) {
        state.mainId.clear();
    }
    const auto styleIndex = indexOf(state, state.styleSheetId);
    if (styleIndex < 0 || state.objects[styleIndex].metadata.type != ObjectType::Css)
        state.styleSheetId.clear();
}

bool MultiDocumentSession::canStartOperation(QString &error) const
{
    error.clear();
    if (busy) {
        error = QStringLiteral("Another MultiDocument operation is in progress.");
        return false;
    }
    return true;
}

Manifest MultiDocumentSession::manifestFor(const State &state) const
{
    Manifest result;
    result.documentId = documentId;
    result.mainObjectId = state.mainId;
    result.styleSheetObjectId = state.styleSheetId;
    for (const auto &entry : state.objects)
        result.objects.append(entry.metadata);
    return result;
}

Manifest MultiDocumentSession::manifest() const
{
    return manifestFor(current);
}

std::shared_ptr<ObjectSession> MultiDocumentSession::objectSession(const QString &objectId) const
{
    const auto index = indexOf(current, objectId);
    return index < 0 ? nullptr : current.objects[index].content;
}

bool MultiDocumentSession::snapshotFor(
    const State &state, MultiDocument &document, QString &error) const
{
    QHash<QString, QByteArray> data;
    for (const auto &entry : state.objects)
        data.insert(entry.metadata.path, entry.content->data());
    return MultiDocument::fromManifest(manifestFor(state), data, document, error);
}

bool MultiDocumentSession::snapshot(MultiDocument &document, QString &error) const
{
    return snapshotFor(current, document, error);
}

QString MultiDocumentSession::filePath() const
{
    return archivePath;
}

bool MultiDocumentSession::isModified() const
{
    if (!savedDocument || savedDocument->objects().size() != current.objects.size()
        || savedDocument->mainObjectId() != current.mainId
        || savedDocument->styleSheetObjectId() != current.styleSheetId) {
        return true;
    }
    for (int i = 0; i < current.objects.size(); ++i) {
        const auto &entry = current.objects[i];
        const auto &saved = savedDocument->objects()[i];
        if (saved.metadata.id != entry.metadata.id || saved.metadata.path != entry.metadata.path
            || saved.metadata.type != entry.metadata.type || saved.data != entry.content->data()) {
            return true;
        }
    }
    return false;
}

bool MultiDocumentSession::isObjectModified(const QString &objectId) const
{
    const auto index = indexOf(current, objectId);
    if (index < 0)
        return false;
    const auto &entry = current.objects[index];
    const auto *saved = savedDocument ? savedDocument->object(objectId) : nullptr;
    return !saved || saved->metadata.path != entry.metadata.path
           || saved->metadata.type != entry.metadata.type || saved->data != entry.content->data();
}

quint64 MultiDocumentSession::revision() const
{
    return currentRevision;
}

std::shared_ptr<ObjectSession> MultiDocumentSession::makeContent(
    ObjectType type, const QByteArray &data)
{
    auto content = std::make_shared<ObjectSession>(type, data);
    connect(content.get(), &ObjectSession::contentsChanged, this, [this, source = content.get()] {
        if (source->isActive())
            notifyContentsChanged();
    });
    return content;
}

MultiDocumentSession::State MultiDocumentSession::stateFor(const MultiDocument &document)
{
    State result;
    result.mainId = document.mainObjectId();
    result.styleSheetId = document.styleSheetObjectId();
    for (const auto &object : document.objects())
        result.objects.append(
            Entry{object.metadata, makeContent(object.metadata.type, object.data)});
    return result;
}

bool MultiDocumentSession::choosePath(
    const State &state,
    ObjectInput &input,
    int &existing,
    QString &error,
    const ConflictResolver &resolve,
    const QString &selfId) const
{
    QSet<QString> attempted;
    while (true) {
        if (!InternalPath::validate(input.path, error))
            return false;
        existing = indexAtPath(state, input.path);
        if (existing < 0)
            return true;
        const auto &metadata = state.objects[existing].metadata;
        if (metadata.id == selfId) {
            existing = -1;
            return true;
        }
        if (!resolve) {
            error = QStringLiteral("Object path already exists: %1.").arg(input.path);
            return false;
        }
        if (attempted.contains(input.path) || attempted.size() >= DocumentLimits::maxObjects) {
            error = QStringLiteral("Conflict resolution did not choose a new path.");
            return false;
        }
        attempted.insert(input.path);
        const auto decision = resolve(input, metadata);
        switch (decision.action) {
        case ConflictAction::Cancel:
            error = QStringLiteral("File action cancelled.");
            return false;
        case ConflictAction::Replace:
            return true;
        case ConflictAction::Rename:
            input.path = decision.path;
            break;
        default:
            error = QStringLiteral("Unknown conflict resolution.");
            return false;
        }
    }
}

bool MultiDocumentSession::addInputs(
    const QVector<ObjectInput> &objects,
    const QString &label,
    QStringList &objectIds,
    QString &error,
    const ConflictResolver &resolve)
{
    if (objects.size() > DocumentLimits::maxObjects) {
        error = QStringLiteral("Import object count limit exceeded.");
        return false;
    }
    State candidate = current;
    QStringList ids;
    qint64 inputBytes = 0;
    for (auto input : objects) {
        if (input.data.size() > DocumentLimits::maxObjectBytes
            || input.data.size() > DocumentLimits::maxTotalBytes - inputBytes) {
            error = QStringLiteral("Import byte limit exceeded.");
            return false;
        }
        inputBytes += input.data.size();
        int existing;
        if (!choosePath(candidate, input, existing, error, resolve))
            return false;
        if (existing < 0) {
            const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            candidate.objects.append(
                Entry{{id, input.path, input.type}, makeContent(input.type, input.data)});
            ids.append(id);
        } else {
            auto &entry = candidate.objects[existing];
            if (entry.metadata.type != input.type || entry.content->data() != input.data) {
                entry.metadata.type = input.type;
                entry.content = makeContent(input.type, input.data);
            }
            ids.append(entry.metadata.id);
        }
    }
    clearInvalidSelections(candidate);
    if (!commit(candidate, label, error))
        return false;
    objectIds = std::move(ids);
    return true;
}

bool MultiDocumentSession::createObject(
    const QString &path,
    ObjectType type,
    QString &objectId,
    QString &error,
    const ConflictResolver &resolve)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    if (!isTextObject(type)) {
        error = QStringLiteral("New editable files must be text, HTML or CSS.");
        return false;
    }
    QStringList ids;
    if (!addInputs({{path, type, {}}}, tr("Datei anlegen: %1").arg(path), ids, error, resolve))
        return false;
    objectId = ids.first();
    return true;
}

bool MultiDocumentSession::importObjects(
    const QVector<ObjectInput> &objects,
    QStringList &objectIds,
    QString &error,
    const ConflictResolver &resolve)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    return addInputs(objects, tr("Dateien importieren"), objectIds, error, resolve);
}

bool MultiDocumentSession::importFiles(
    const QVector<FileImport> &files,
    QStringList &objectIds,
    QString &error,
    const ConflictResolver &resolve)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    if (files.size() > DocumentLimits::maxObjects) {
        error = QStringLiteral("Import file count limit exceeded.");
        return false;
    }

    QVector<ObjectInput> inputs;
    qint64 total = 0;
    for (const auto &source : files) {
        QFile file(source.sourcePath);
        if (!file.open(QIODevice::ReadOnly)) {
            error = QStringLiteral("Could not import %1: %2.")
                        .arg(source.sourcePath, file.errorString());
            return false;
        }
        const auto data = file.read(DocumentLimits::maxObjectBytes + 1);
        if (file.error() != QFileDevice::NoError) {
            error = QStringLiteral("Could not read %1: %2.")
                        .arg(source.sourcePath, file.errorString());
            return false;
        }
        if (!file.atEnd() || data.size() > DocumentLimits::maxObjectBytes
            || data.size() > DocumentLimits::maxTotalBytes - total) {
            error = QStringLiteral("Import byte limit exceeded: %1.").arg(source.sourcePath);
            return false;
        }
        total += data.size();
        inputs.append(ObjectInput{source.path, source.type, data});
    }
    return addInputs(inputs, tr("Dateien importieren"), objectIds, error, resolve);
}

bool MultiDocumentSession::renameObject(
    const QString &objectId, const QString &path, QString &error, const ConflictResolver &resolve)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    State candidate = current;
    const auto index = indexOf(candidate, objectId);
    if (index < 0) {
        error = QStringLiteral("Unknown object UUID: %1.").arg(objectId);
        return false;
    }
    ObjectInput input{path, candidate.objects[index].metadata.type, {}};
    int existing;
    if (!choosePath(candidate, input, existing, error, resolve, objectId))
        return false;
    candidate.objects[index].metadata.path = input.path;
    if (existing >= 0)
        candidate.objects.removeAt(existing);
    clearInvalidSelections(candidate);
    return commit(candidate, tr("Datei umbenennen: %1").arg(input.path), error);
}

bool MultiDocumentSession::removeObject(const QString &objectId, QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    State candidate = current;
    const auto index = indexOf(candidate, objectId);
    if (index < 0) {
        error = QStringLiteral("Unknown object UUID: %1.").arg(objectId);
        return false;
    }
    const auto path = candidate.objects[index].metadata.path;
    candidate.objects.removeAt(index);
    clearInvalidSelections(candidate);
    return commit(candidate, tr("Datei löschen: %1").arg(path), error);
}

bool MultiDocumentSession::replaceObject(
    const QString &objectId, ObjectType type, const QByteArray &data, QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    State candidate = current;
    const auto index = indexOf(candidate, objectId);
    if (index < 0) {
        error = QStringLiteral("Unknown object UUID: %1.").arg(objectId);
        return false;
    }
    auto &entry = candidate.objects[index];
    if (entry.metadata.type == type && entry.content->data() == data)
        return true;
    entry.metadata.type = type;
    entry.content = makeContent(type, data);
    clearInvalidSelections(candidate);
    return commit(candidate, tr("Datei ersetzen: %1").arg(entry.metadata.path), error);
}

bool MultiDocumentSession::setMainObjectId(const QString &objectId, QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    auto candidate = current;
    candidate.mainId = objectId;
    return commit(candidate, tr("Hauptdokument auswählen"), error);
}

bool MultiDocumentSession::setStyleSheetObjectId(const QString &objectId, QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    auto candidate = current;
    candidate.styleSheetId = objectId;
    return commit(candidate, tr("Stylesheet auswählen"), error);
}

bool MultiDocumentSession::canUndoFileAction() const
{
    return nextAction > 0;
}

bool MultiDocumentSession::canRedoFileAction() const
{
    return nextAction < history.size();
}

QString MultiDocumentSession::undoFileActionText() const
{
    return canUndoFileAction() ? history[nextAction - 1].text : QString();
}

QString MultiDocumentSession::redoFileActionText() const
{
    return canRedoFileAction() ? history[nextAction].text : QString();
}

bool MultiDocumentSession::commit(const State &state, const QString &label, QString &error)
{
    if (sameStructure(current, state))
        return true;
    MultiDocument candidate;
    if (!snapshotFor(state, candidate, error))
        return false;

    history.resize(nextAction);
    history.append(FileAction{current, state, label});
    ++nextAction;
    applyState(state);
    return true;
}

void MultiDocumentSession::applyState(const State &state)
{
    QSet<ObjectSession *> retained;
    for (const auto &entry : state.objects)
        retained.insert(entry.content.get());
    for (const auto &entry : current.objects) {
        if (!retained.contains(entry.content.get()))
            entry.content->deactivate();
    }
    current = state;
    for (const auto &entry : current.objects)
        entry.content->activate();
    notifyContentsChanged();
    emit fileHistoryChanged();
}

void MultiDocumentSession::notifyContentsChanged()
{
    ++currentRevision;
    emit contentsChanged();
    emit storageStateChanged();
}

bool MultiDocumentSession::undoFileAction(QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    if (!canUndoFileAction()) {
        error = QStringLiteral("No file action to undo.");
        return false;
    }
    const auto &state = history[nextAction - 1].before;
    MultiDocument candidate;
    if (!snapshotFor(state, candidate, error))
        return false;
    --nextAction;
    applyState(state);
    return true;
}

bool MultiDocumentSession::redoFileAction(QString &error)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    if (!canRedoFileAction()) {
        error = QStringLiteral("No file action to redo.");
        return false;
    }
    const auto &state = history[nextAction].after;
    MultiDocument candidate;
    if (!snapshotFor(state, candidate, error))
        return false;
    ++nextAction;
    applyState(state);
    return true;
}

bool MultiDocumentSession::load(
    const QString &path,
    const ArchiveStore &store,
    QString &error,
    const CancellationCheck &cancelled)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    MultiDocument candidate;
    if (!store.load(path, candidate, error, cancelled))
        return false;
    const auto state = stateFor(candidate);
    documentId = candidate.id();
    savedDocument = candidate;
    archivePath = path;
    history.clear();
    nextAction = 0;
    applyState(state);
    return true;
}

bool MultiDocumentSession::save(
    const QString &path,
    const ArchiveStore &store,
    QString &error,
    const CancellationCheck &cancelled)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    MultiDocument candidate;
    if (!snapshot(candidate, error) || !store.save(path, candidate, error, cancelled))
        return false;
    savedDocument = candidate;
    archivePath = path;
    for (const auto &entry : current.objects)
        entry.content->markSaved(candidate.object(entry.metadata.id)->data);
    emit storageStateChanged();
    return true;
}

bool MultiDocumentSession::exportObject(
    const QString &path,
    const QString &objectId,
    const ArchiveStore &store,
    QString &error,
    const CancellationCheck &cancelled)
{
    if (!canStartOperation(error))
        return false;
    QScopedValueRollback<bool> operation(busy, true);
    MultiDocument candidate;
    return snapshot(candidate, error)
           && store.exportObject(path, candidate, objectId, error, cancelled);
}

} // namespace multidocument
