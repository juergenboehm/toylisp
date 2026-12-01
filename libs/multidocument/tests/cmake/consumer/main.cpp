#include <multidocument/multidocument.h>
#include <optional>
#include <QCoreApplication>
#include <QDebug>

#if __has_include("ui/editor.h") || __has_include("atomicoutput_p.h")
#error The consumer can see application or private headers.
#endif

#if defined(CHECK_Archive) || defined(CHECK_Sessions)
#include <multidocument/archivestore.h>
#include <QTemporaryDir>
#endif

#if defined(CHECK_Sessions)
#include <multidocument/multidocumentsession.h>
#include <QGuiApplication>
#include <QTextCursor>
#endif

int main(int argc, char **argv)
{
#if defined(CHECK_Sessions)
    QGuiApplication application(argc, argv);
#else
    QCoreApplication application(argc, argv);
#endif
    const std::optional<multidocument::MultiDocument> initial(std::in_place);
    QString error;
    if (!initial->validate(error) || initial->objects().size() != 2) {
        qCritical() << "Invalid initial document:" << error;
        return 1;
    }

#if defined(CHECK_Archive) || defined(CHECK_Sessions)
    QTemporaryDir directory;
    const auto path = directory.filePath("consumer.zip");
    const multidocument::ArchiveStore store;
    multidocument::MultiDocument loaded;
    if (!directory.isValid() || !store.save(path, *initial, error)
        || !store.load(path, loaded, error) || loaded.id() != initial->id()
        || loaded.objects().size() != initial->objects().size()) {
        qCritical() << "Archive roundtrip failed:" << error;
        return 2;
    }
    for (const auto &entry : initial->objects()) {
        const auto *actual = loaded.object(entry.metadata.id);
        if (!actual || actual->data != entry.data) {
            qCritical() << "Changed object bytes:" << entry.metadata.path;
            return 3;
        }
    }
#endif

#if defined(CHECK_Sessions)
    multidocument::MultiDocumentSession session;
    if (!session.load(path, store, error)) {
        qCritical() << "Cannot load session:" << error;
        return 4;
    }
    const auto source = session.objectSession(session.manifest().mainObjectId);
    auto *document = source->textDocument(error);
    if (!document) {
        qCritical() << "Cannot open source:" << error;
        return 5;
    }
    QTextCursor cursor(document);
    cursor.insertText("consumer edit");
    multidocument::MultiDocument snapshot;
    if (!session.isModified() || !session.snapshot(snapshot, error)
        || snapshot.object(snapshot.mainObjectId())->data != "consumer edit") {
        qCritical() << "Cannot snapshot current source:" << error;
        return 6;
    }
    document->undo();
    if (session.isModified()) {
        qCritical() << "Text undo did not recover the saved state.";
        return 7;
    }
#endif
    return 0;
}
