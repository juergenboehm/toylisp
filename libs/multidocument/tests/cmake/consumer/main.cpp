#include <multidocument/internalpath.h>
#include <multidocument/multidocument.h>
#include <multidocument/version.h>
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

#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_CORE_STATIC_DEFINE)
#error Incorrect Core static export definition.
#endif
#if defined(CHECK_Archive) || defined(CHECK_Sessions)
#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_ARCHIVE_STATIC_DEFINE)
#error Incorrect Archive static export definition.
#endif
#endif
#if defined(CHECK_Sessions)
#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_SESSIONS_STATIC_DEFINE)
#error Incorrect Sessions static export definition.
#endif
#endif

static_assert(
    MULTIDOCUMENT_VERSION
    == ((MULTIDOCUMENT_VERSION_MAJOR << 16) | (MULTIDOCUMENT_VERSION_MINOR << 8)
        | MULTIDOCUMENT_VERSION_PATCH));

int main(int argc, char **argv)
{
#if defined(CHECK_Sessions)
    QGuiApplication application(argc, argv);
#else
    QCoreApplication application(argc, argv);
#endif
    const std::optional<multidocument::MultiDocument> initial(std::in_place);
    QString error;
#ifdef EXPECTED_MULTIDOCUMENT_VERSION
    if (QStringLiteral(MULTIDOCUMENT_VERSION_STRING)
        != QStringLiteral(EXPECTED_MULTIDOCUMENT_VERSION)) {
        qCritical() << "Package/header version mismatch.";
        return 1;
    }
#endif
    if (!initial->validate(error) || initial->objects().size() != 2) {
        qCritical() << "Invalid initial document:" << error;
        return 1;
    }
    multidocument::ObjectType type;
    QString resolved;
    QByteArray json;
    multidocument::Manifest manifest;
    if (!multidocument::objectTypeFromName(
            multidocument::objectTypeName(multidocument::ObjectType::Text), type)
        || type != multidocument::ObjectType::Text
        || !multidocument::InternalPath::resolve("main.txt", "style.css", resolved, error)
        || resolved != "style.css" || !initial->manifest().toJson(json, error)
        || !multidocument::Manifest::fromJson(json, manifest, error)
        || manifest.documentId != initial->id()) {
        qCritical() << "Core API failed:" << error;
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
    auto output = multidocument::createAtomicOutput(directory.filePath("export.txt"));
    if (!output->open(error) || output->device().write("export") != 6 || !output->commit(error)) {
        qCritical() << "Atomic output failed:" << error;
        return 3;
    }
#endif

#if defined(CHECK_Sessions)
    multidocument::MultiDocumentSession session;
    int changes = 0;
    QObject::connect(&session, &multidocument::MultiDocumentSession::contentsChanged, [&changes] {
        ++changes;
    });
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
    if (!multidocument::isTextObject(multidocument::ObjectType::Text) || changes == 0
        || !session.isModified() || !session.snapshot(snapshot, error)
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
