#include <multidocument/internalpath.h>
#include <multidocument/multidocument.h>
#include <multidocument/version.h>
#include <optional>
#include <QCoreApplication>
#include <QDebug>
#if defined(CHECK_Render) || defined(CHECK_Widgets)
#include "testrenderer.h"
#include "testsourceextension.h"
#endif

#if defined(CHECK_Widgets)
#include "testeditorfactory.h"
#include <QApplication>
#endif

#if defined(CHECK_Render) || defined(CHECK_Widgets)
#include <multidocument/htmlrenderer.h>
#endif
#if defined(CHECK_Widgets)
#include <multidocument/multidocumenteditor.h>
#include <multidocument/overallview.h>
#include <QAction>
#include <QTextBrowser>
#endif

#if __has_include("ui/editor.h") || __has_include("atomicoutput_p.h")
#error The consumer can see application or private headers.
#endif
#if __has_include("widgets/multidocumenteditor_p.h") || __has_include("render/composer_p.h")
#error The consumer can see private widget or renderer headers.
#endif

#if defined(CHECK_Archive) || defined(CHECK_Sessions) || defined(CHECK_Widgets)
#include <multidocument/archivestore.h>
#include <QTemporaryDir>
#endif

#if defined(CHECK_Sessions) || defined(CHECK_Render)
#include <QGuiApplication>
#endif
#if defined(CHECK_Sessions) || defined(CHECK_Widgets)
#include <multidocument/multidocumentsession.h>
#include <QTextCursor>
#endif

#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_CORE_STATIC_DEFINE)
#error Incorrect Core static export definition.
#endif
#if defined(CHECK_Archive) || defined(CHECK_Sessions) || defined(CHECK_Widgets)
#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_ARCHIVE_STATIC_DEFINE)
#error Incorrect Archive static export definition.
#endif
#endif
#if defined(CHECK_Sessions) || defined(CHECK_Widgets)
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
#if defined(CHECK_Widgets)
    QApplication application(argc, argv);
#elif defined(CHECK_Sessions) || defined(CHECK_Render)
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

    auto seed = multidocument::MultiDocument::plainTextTemplate();
    seed.objects[0].data = "template consumer";
    multidocument::MultiDocument created;
    if (!multidocument::MultiDocument::create(seed, created, error)
        || created.object(created.mainObjectId())->data != "template consumer"
        || created.object(created.styleSheetObjectId())->data.contains("devanagari")) {
        qCritical() << "Document template contract failed:" << error;
        return 10;
    }

#if defined(CHECK_Archive) || defined(CHECK_Sessions) || defined(CHECK_Widgets)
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

#if defined(CHECK_Sessions) || defined(CHECK_Widgets)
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
#if defined(CHECK_Render) || defined(CHECK_Widgets)
    FixtureRenderer renderer;
    std::unique_ptr<multidocument::render::RenderResult> result;
    multidocument::render::Diagnostic diagnostic;
    if (!renderer.render({*initial, {}}, result, diagnostic) || !result->isPackageValidated()
        || !result->document()->toPlainText().startsWith("Alternative:")) {
        qCritical() << "Renderer contract failed:" << diagnostic.toString();
        return 8;
    }
#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_RENDER_STATIC_DEFINE)
#error Incorrect Render static export definition.
#endif
    multidocument::render::ParsedSource parsed;
    const auto extension = std::make_shared<FixtureSourceExtension>();
    multidocument::render::RenderProfile profile;
    profile.sourceExtensions = {extension};
    profile.paragraphClassifier = std::make_shared<FixtureParagraphClassifier>();
    if (profile.paragraphClassifier->classes("consumer") != QStringList{"fixture"})
        return 11;
    QString fragment;
    if (!multidocument::render::SourceParser::parse(
            {"main.txt", multidocument::ObjectType::Text, "@@demo"},
            parsed,
            diagnostic,
            profile.sourceExtensions)
        || parsed.nodes.size() != 1 || !parsed.nodes.first().extension
        || !parsed.nodes.first().extension->render(fragment, diagnostic)
        || fragment != extension->html || extension->probe->preparedPaths.size() != 1) {
        qCritical() << "Source extension contract failed:" << diagnostic.toString();
        return 9;
    }
#endif
#if defined(CHECK_Widgets)
#if defined(CHECK_SHARED_LIBRARY) == defined(MULTIDOCUMENT_WIDGETS_STATIC_DEFINE)
#error Incorrect Widgets static export definition.
#endif
    const FixtureEditorFactory factory;
    QWidget parent;
    const auto metadata = session.manifest().objects.first();
    auto editor = factory.create(session.objectSession(metadata.id), metadata, &parent, error);
    if (!editor || editor->editor()->document() != document
        || editor->editor()->objectName() != "externalSourceEditor") {
        qCritical() << "Editor factory contract failed:" << error;
        return 12;
    }
    editor->editor()->insertPlainText("factory edit");
    editor->editor()->undo();
    if (session.isModified())
        return 13;
    editor->setTextPointSize(19.5);
    if (editor->editor()->font().pointSizeF() != 19.5)
        return 14;
#endif
#if defined(CHECK_Render) || defined(CHECK_Widgets)
    multidocument::render::HtmlRenderer htmlRenderer;
    std::unique_ptr<multidocument::render::RenderResult> htmlResult;
    multidocument::render::Diagnostic htmlError;
    if (!htmlRenderer.render({created, {}}, htmlResult, htmlError)
        || !htmlResult->document()->toPlainText().contains("template consumer")) {
        qCritical() << "Concrete renderer failed:" << htmlError.toString();
        return 15;
    }
#endif
#if defined(CHECK_Widgets)
    multidocument::MultiDocumentEditorOptions options;
    options.initialDocument = created;
    options.localStateStorage = std::make_shared<multidocument::SettingsStateStorage>(
        directory.filePath("consumer.ini"), QSettings::IniFormat);
    const auto workbook = directory.filePath("widget.zip");
    {
        multidocument::MultiDocumentEditor widget(nullptr, options);
        if (!widget.openObject(created.mainObjectId(), error) || !widget.activeEditor()
            || widget.activeEditor()->toPlainText() != "template consumer")
            return 16;
        widget.activeEditor()->moveCursor(QTextCursor::End);
        widget.activeEditor()->insertPlainText(" edited");
        widget.activeEditorAdapter()->setTextPointSize(19.25);
        if (!widget.save(workbook, error))
            return 17;
        widget.showOverallView();
        auto *view = widget.findChild<multidocument::OverallView *>("multiDocumentOverallView");
        auto *undo = widget.findChild<QAction *>("multiDocumentUndoFileAction");
        if (!view || !view->prepare() || !view->browser()->toPlainText().contains("edited") || !undo
            || undo->icon().pixmap(16, 16).isNull())
            return 18;
    }
    multidocument::MultiDocumentEditor reopened(nullptr, options);
    if (!reopened.load(workbook, error) || reopened.documentSession().isModified()
        || !reopened.openObject(reopened.documentSession().manifest().mainObjectId, error)
        || reopened.activeEditor()->toPlainText() != "template consumer edited")
        return 19;

    // Use externally compiled policies together through the installed meta-widget.
    auto alternate = std::make_shared<FixtureRenderer>();
    options.renderer = alternate;
    options.editorFactory = std::make_shared<FixtureEditorFactory>();
    multidocument::MultiDocumentEditor customized(nullptr, options);
    if (!customized.load(workbook, error) || !customized.openObject(created.mainObjectId(), error)
        || customized.activeEditor()->objectName() != "externalSourceEditor")
        return 20;
    customized.activeEditor()->moveCursor(QTextCursor::End);
    customized.activeEditor()->insertPlainText(" custom");
    customized.showOverallView();
    auto *customView = customized.findChild<multidocument::OverallView *>(
        "multiDocumentOverallView");
    if (!customView || !customView->prepare()
        || !customView->browser()->toPlainText().startsWith("Alternative:")
        || alternate->inputs.last() != "template consumer edited custom")
        return 21;
    const auto *lastGood = customView->browser()->document();
    alternate->mode = RenderFixtureMode::Error;
    customized.refreshOverallView();
    if (!customView->isStale() || customView->browser()->document() != lastGood)
        return 22;
    alternate->mode = RenderFixtureMode::Valid;
    customized.refreshOverallView();
    if (customView->isStale())
        return 23;

    // Exercise a foreign source extension/classifier in the real HTML pipeline too.
    multidocument::render::HtmlRenderer extended(profile);
    auto extendedSeed = multidocument::MultiDocument::plainTextTemplate();
    extendedSeed.objects[0].data = "consumer\n\n@@demo";
    multidocument::MultiDocument extendedDocument;
    if (!multidocument::MultiDocument::create(extendedSeed, extendedDocument, error)
        || !extended.render({extendedDocument, {}}, htmlResult, htmlError)
        || !htmlResult->html().contains("class=\"fixture\"")
        || !htmlResult->document()->toPlainText().contains("Custom fragment"))
        return 24;
#endif
    return 0;
}
