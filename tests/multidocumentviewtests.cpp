#include "multidocumentviewtests.h"

#include "testrenderer.h"
#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/multidocumenttab.h"
#include "multidocument/overallview.h"
#include <QAction>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include <QLabel>
#include <QPlainTextDocumentLayout>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextImageFormat>
#include <QTextTable>
#include <QToolBar>
#include <QToolButton>

using namespace multidocument;

EvaluationJob *ViewDelayedEvaluator::startEvaluation(const QString &, QObject *parent)
{
    auto *job = new EvaluationJob(parent);
    jobs.append(job);
    return job;
}

MultiDocumentEditor *MultiDocumentViewTests::newDocument(MainWindow &window)
{
    window.findChild<QAction *>("newMultiDocumentAction")->trigger();
    auto *editor = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!editor)
        qFatal("Missing MultiDocument");
    return editor;
}

OverallView *MultiDocumentViewTests::view(MultiDocumentEditor &editor)
{
    auto *result = editor.findChild<OverallView *>();
    if (!result)
        qFatal("Missing overall view");
    return result;
}

void MultiDocumentViewTests::setText(QTextDocument &document, const QString &text)
{
    QTextCursor cursor(&document);
    cursor.select(QTextCursor::Document);
    cursor.insertText(text);
}

QTextDocument *MultiDocumentViewTests::source(MultiDocumentEditor &editor, const QString &id)
{
    QString error;
    auto *document = editor.documentSession().objectSession(id)->textDocument(error);
    if (!document)
        qFatal("Cannot open source: %s", qPrintable(error));
    return document;
}

QString MultiDocumentViewTests::addObject(
    MultiDocumentEditor &editor, const QString &path, ObjectType type, const QByteArray &data)
{
    QString error;
    QStringList ids;
    if (!editor.documentSession().importObjects({{path, type, data}}, ids, error))
        qFatal("Cannot add object: %s", qPrintable(error));
    return ids.first();
}

QByteArray MultiDocumentViewTests::snapshot(MultiDocumentEditor &editor)
{
    MultiDocument model;
    QString error;
    QByteArray json;
    if (!editor.documentSession().snapshot(model, error) || !model.manifest().toJson(json, error))
        qFatal("Cannot snapshot source");
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : model.objects())
        stream << object.data;
    return bytes;
}

QByteArray MultiDocumentViewTests::png(const QColor &color)
{
    QImage image(48, 32, QImage::Format_ARGB32);
    image.fill(color);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("Cannot create image fixture");
    return bytes;
}

QImage MultiDocumentViewTests::image(QTextBrowser &browser)
{
    for (auto block = browser.document()->begin(); block.isValid(); block = block.next()) {
        for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment) {
            const auto format = fragment.fragment().charFormat();
            if (format.isImageFormat())
                return browser.document()
                    ->resource(QTextDocument::ImageResource, QUrl(format.toImageFormat().name()))
                    .value<QImage>();
        }
    }
    return {};
}

void MultiDocumentViewTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
}

void MultiDocumentViewTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentViewTests::injectedRenderer()
{
    EvaluatorRegistry registry;
    auto renderer = std::make_shared<FixtureRenderer>();
    std::weak_ptr<FixtureRenderer> lifetime = renderer;
    QPointer<QTextDocument> finalDocument;
    {
        MultiDocumentEditor md(nullptr, toylisp::multiDocumentEditorOptions(registry, ArchiveStore(), renderer));
        md.show();
        const auto main = md.documentSession().manifest().mainObjectId;
        auto *document = source(md, main);
        setText(*document, "<h1>Literal source</h1>");
        const auto before = snapshot(md);
        const auto undo = document->availableUndoSteps();
        md.showOverallView();
        auto *overall = view(md);
        QTRY_VERIFY(!overall->isStale());
        QVERIFY(overall->browser()->toPlainText().contains("Alternative: <h1>Literal source</h1>"));
        QVERIFY(renderer->requestedObjects.last().isEmpty());
        QCOMPARE(snapshot(md), before);
        QCOMPARE(document->availableUndoSteps(), undo);
        QPointer<QTextDocument> lastGood = overall->browser()->document();
        renderer->mode = RenderFixtureMode::Unvalidated;
        md.refreshOverallView();
        QVERIFY(overall->isStale());
        QVERIFY(!overall->errorMessage().isEmpty());
        QCOMPARE(overall->browser()->document(), lastGood.data());
        renderer->mode = RenderFixtureMode::Valid;
        md.refreshOverallView();
        QVERIFY(!overall->isStale());
        QVERIFY(lastGood.isNull());
        const auto child = addObject(md, "child.txt", ObjectType::Text, "child source");
        md.refreshOverallView();
        auto link = overall->browser()->document()->baseUrl();
        link.setPath("/child.txt");
        QString error;
        QVERIFY2(md.followLink(link, error), qPrintable(error));
        auto *content = md.findChild<OverallView *>("multiDocumentContentView");
        QVERIFY(content);
        QVERIFY(content != overall);
        QVERIFY(content->browser()->toPlainText().contains("Alternative: child source"));
        QCOMPARE(renderer->requestedObjects.last(), child);
        finalDocument = content->browser()->document();
        renderer.reset();
        QVERIFY(!lifetime.expired());
    }
    QVERIFY(lifetime.expired());
    QVERIFY(finalDocument.isNull());
}

void MultiDocumentViewTests::lazyReuseAndSourcePreservation()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto main = md->documentSession().manifest().mainObjectId;
    QString error;
    QVERIFY(md->openObject(main, error));
    auto *editor = md->activeEditor();
    QVERIFY(editor);
    editor->insertPlainText("<h1>Unsaved heading</h1>\n\nUnsaved text");
    auto cursor = editor->textCursor();
    cursor.setPosition(7);
    cursor.setPosition(16, QTextCursor::KeepAnchor);
    editor->setTextCursor(cursor);
    QVERIFY(!md->findChild<OverallView *>());
    const auto before = snapshot(*md);
    const auto revision = md->documentSession().revision();
    const auto dirty = md->documentSession().isModified();
    const auto steps = editor->document()->availableUndoSteps();
    const auto selected = editor->textCursor().selectedText();
    const auto fileUndo = md->documentSession().undoFileActionText();
    md->showOverallView();
    auto *overall = view(*md);
    QTRY_VERIFY(!overall->isStale());
    auto *browser = overall->browser();
    QPointer<QTextDocument> first = browser->document();
    QVERIFY(browser->toPlainText().contains("Unsaved text"));
    QCOMPARE(browser->document()->find("Unsaved heading").block().blockFormat().headingLevel(), 1);
    QVERIFY(browser->isReadOnly());
    QVERIFY(!browser->openLinks());
    QVERIFY(!browser->openExternalLinks());
    QVERIFY(browser->document() != editor->document());
    QVERIFY(qobject_cast<QPlainTextDocumentLayout *>(editor->document()->documentLayout()));
    QVERIFY(!window.currentDocumentTab()->activeEditor());
    for (const auto *name : {"undoAction", "cutAction", "runMacroAction", "lineWrapAction"})
        QVERIFY(!window.findChild<QAction *>(name)->isEnabled());
    QVERIFY(window.findChild<QAction *>("saveAction")->isEnabled());
    QSignalSpy builds(overall, &OverallView::buildStarted);
    md->showFiles();
    QVERIFY(md->openObject(main, error));
    QCOMPARE(md->activeEditor(), editor);
    QCOMPARE(editor->textCursor().selectedText(), selected);
    md->showOverallView();
    QCOMPARE(overall->browser(), browser);
    QCOMPARE(browser->document(), first.data());
    QCOMPARE(builds.count(), 0);
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(md->documentSession().revision(), revision);
    QCOMPARE(md->documentSession().isModified(), dirty);
    QCOMPARE(editor->document()->availableUndoSteps(), steps);
    QCOMPARE(md->documentSession().undoFileActionText(), fileUndo);
    md->refreshOverallView();
    QCOMPARE(builds.count(), 1);
    QVERIFY(first.isNull());
    QCOMPARE(overall->publishedRevision(), revision);
    QCOMPARE(snapshot(*md), before);
}

void MultiDocumentViewTests::visibleChangesAreCoalesced()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    md->showOverallView();
    auto *overall = view(*md);
    QSignalSpy builds(overall, &OverallView::buildStarted);
    auto *document = source(*md, md->documentSession().manifest().mainObjectId);
    setText(*document, "First");
    setText(*document, "Second");
    setText(*document, "Third");
    QVERIFY(overall->isStale());
    QCOMPARE(builds.count(), 0);
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(builds.count(), 1);
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Third"));
    QCOMPARE(overall->publishedRevision(), md->documentSession().revision());
}

void MultiDocumentViewTests::hiddenChangesWait_data()
{
    QTest::addColumn<QString>("page");
    QTest::newRow("files") << "files";
    QTest::newRow("subeditor") << "source";
    QTest::newRow("outer-tab") << "tab";
}

void MultiDocumentViewTests::hiddenChangesWait()
{
    QFETCH(QString, page);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    md->showOverallView();
    auto *overall = view(*md);
    QSignalSpy builds(overall, &OverallView::buildStarted);
    auto *tabs = window.findChild<QTabWidget *>("documentTabs");
    QString error;
    if (page == "files")
        md->showFiles();
    else if (page == "source")
        QVERIFY(md->openObject(md->documentSession().manifest().styleSheetObjectId, error));
    else
        tabs->setCurrentIndex(0);
    QVERIFY(!overall->isVisible());
    setText(*source(*md, md->documentSession().manifest().mainObjectId), "Hidden update");
    setText(*source(*md, md->documentSession().manifest().mainObjectId), "Newest hidden update");
    QVERIFY(!builds.wait(250));
    QCOMPARE(builds.count(), 0);
    if (page == "tab")
        tabs->setCurrentWidget(md);
    else
        md->showOverallView();
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(builds.count(), 1);
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Newest hidden update"));
}

void MultiDocumentViewTests::errorAndRepair_data()
{
    QTest::addColumn<bool>("initialSuccess");
    QTest::newRow("first-build-fails") << false;
    QTest::newRow("last-good-survives") << true;
}

void MultiDocumentViewTests::errorAndRepair()
{
    QFETCH(bool, initialSuccess);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    auto *document = source(*md, session.manifest().mainObjectId);
    setText(*document, "Last good text");
    QTemporaryDir directory;
    QString error;
    const auto path = directory.filePath("named-archive.zip");
    QVERIFY(md->save(path, error));
    if (initialSuccess)
        md->showOverallView();
    QPointer<QTextDocument> good = initialSuccess ? view(*md)->browser()->document() : nullptr;
    setText(*document, "Changed text\n<include href=\"missing.txt\">");
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    md->showOverallView();
    auto *overall = view(*md);
    QTRY_VERIFY(!overall->errorMessage().isEmpty());
    QCOMPARE(diagnostics.count(), 1);
    QVERIFY(overall->isStale());
    QCOMPARE(overall->hasSuccessfulBuild(), initialSuccess);
    QVERIFY(overall->errorMessage().contains("main.txt:2:"));
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains(path));
    QVERIFY(window.findChild<QPlainTextEdit *>("outputPane")->toPlainText().contains("missing.txt"));
    QVERIFY(
        overall->findChild<QLabel *>("multiDocumentViewStatus")->text().contains("failed")
        || !initialSuccess);
    if (initialSuccess) {
        QCOMPARE(overall->browser()->document(), good.data());
        QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Last good text"));
    } else
        QVERIFY(overall->browser()->toPlainText().isEmpty());
    setText(*document, "Repaired text");
    QTRY_VERIFY(!overall->isStale());
    QVERIFY(overall->errorMessage().isEmpty());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Repaired text"));
    QVERIFY(overall->findChild<QLabel *>("multiDocumentViewStatus")->text() == "Overall view");
    QVERIFY(session.isModified());
    QCOMPARE(diagnostics.count(), 1);
}

void MultiDocumentViewTests::cssAndFileUndo()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    const auto manifest = session.manifest();
    setText(
        *source(*md, manifest.mainObjectId),
        "<style>p {color: red;}</style><p>Styled text</p>"
        "<p style=\"color: #008000\">Inline text</p>");
    setText(*source(*md, manifest.styleSheetObjectId), "p {color: #0000ff; imaginary-property: xyz;}");
    md->showOverallView();
    auto *overall = view(*md);
    auto color = [overall](const QString &text) {
        return overall->browser()->document()->find(text).charFormat().foreground().color();
    };
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(color("Styled text"), QColor(Qt::blue));
    QCOMPARE(color("Inline text"), QColor("#008000"));
    QString error;
    QVERIFY(md->openObject(manifest.styleSheetObjectId, error));
    auto *css = md->activeEditor();
    QVERIFY(css);
    css->setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), css);
    auto *focus = QApplication::focusWidget();
    setText(*css->document(), "p {color: #ff00ff;}");
    const auto undo = css->document()->availableUndoSteps();
    md->findChild<QAction *>("multiDocumentRefreshViewAction")->trigger();
    QCOMPARE(md->activeEditor(), css);
    QCOMPARE(QApplication::focusWidget(), focus);
    QCOMPARE(css->document()->availableUndoSteps(), undo);
    QCOMPARE(color("Styled text"), QColor(Qt::magenta));
    QVERIFY(overall->errorMessage().isEmpty());
    css->undo();
    md->showOverallView();
    QCOMPARE(color("Styled text"), QColor(Qt::blue));
    QVERIFY(session.replaceObject(
        manifest.styleSheetObjectId, ObjectType::Css, "p {color: #00ffff;}", error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(color("Styled text"), QColor(Qt::cyan));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(color("Styled text"), QColor(Qt::blue));
    QVERIFY(session.redoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(color("Styled text"), QColor(Qt::cyan));
}

void MultiDocumentViewTests::resourcesAndCandidateIsolation()
{
    MainWindow window;
    window.show();
    auto *first = newDocument(window);
    auto &session = first->documentSession();
    const auto main = session.manifest().mainObjectId;
    const auto picture = addObject(*first, "assets/picture.png", ObjectType::Image, png(Qt::red));
    addObject(
        *first,
        "chapters/part.html",
        ObjectType::Html,
        "<p>Included content</p><img src=\"../assets/picture.png\">");
    setText(*source(*first, main), "<include href=\"chapters/part.html\">");
    first->showOverallView();
    auto *overall = view(*first);
    QVERIFY(!overall->isStale());
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::red));
    QVERIFY(overall->browser()->toPlainText().contains("Included content"));
    QString error;
    QVERIFY(session.replaceObject(picture, ObjectType::Image, png(Qt::green), error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::green));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::red));
    auto *second = newDocument(window);
    addObject(*second, "assets/picture.png", ObjectType::Image, png(Qt::blue));
    setText(
        *source(*second, second->documentSession().manifest().mainObjectId),
        "<img src=\"assets/picture.png\">");
    second->showOverallView();
    QCOMPARE(image(*view(*second)->browser()).pixelColor(0, 0), QColor(Qt::blue));
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::red));
    auto *tabs = window.findChild<QTabWidget *>("documentTabs");
    tabs->setCurrentWidget(first);
    QVERIFY(session.removeObject(picture, error));
    QTRY_VERIFY(!overall->errorMessage().isEmpty());
    QVERIFY(overall->errorMessage().contains("chapters/part.html:1:"));
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::red));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QVERIFY(overall->errorMessage().isEmpty());
    QCOMPARE(image(*overall->browser()).pixelColor(0, 0), QColor(Qt::red));
}

void MultiDocumentViewTests::obsoleteCandidates_data()
{
    QTest::addColumn<QString>("obsolete");
    QTest::newRow("obsolete-success") << "Outdated candidate";
    QTest::newRow("obsolete-error") << "<include href=\"missing.txt\">";
}

void MultiDocumentViewTests::obsoleteCandidates()
{
    QFETCH(QString, obsolete);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto *document = source(*md, md->documentSession().manifest().mainObjectId);
    setText(*document, "Published text");
    md->showOverallView();
    auto *overall = view(*md);
    auto *published = overall->browser()->document();
    setText(*document, obsolete);
    bool changed = false;
    connect(overall, &OverallView::buildStarted, overall, [document, &changed] {
        if (!changed) {
            changed = true;
            setText(*document, "Latest revision");
        }
    });
    QSignalSpy finished(overall, &OverallView::buildFinished);
    QSignalSpy diagnostics(overall, &OverallView::diagnostic);
    overall->refresh();
    QCOMPARE(finished.count(), 1);
    QVERIFY(!finished.first().at(1).toBool());
    QCOMPARE(overall->browser()->document(), published);
    QVERIFY(overall->isStale());
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(finished.count(), 2);
    QVERIFY(finished.last().at(1).toBool());
    QCOMPARE(overall->publishedRevision(), md->documentSession().revision());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Latest revision"));
    QVERIFY(diagnostics.isEmpty());
}

void MultiDocumentViewTests::lateEditorResult_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("provider-evaluator") << "delayed";
    QTest::newRow("macro-evaluator") << "macro";
}

void MultiDocumentViewTests::lateEditorResult()
{
    QFETCH(QString, name);
    EvaluatorRegistry registry;
    auto evaluator = std::make_unique<ViewDelayedEvaluator>();
    auto *provider = evaluator.get();
    registry.addEvaluator(name, std::move(evaluator));
    MainWindow window;
    auto *md = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry));
    window.addDocumentTab(new MultiDocumentTab(*md, "Delayed result"));
    window.show();
    QString error;
    QVERIFY(md->openObject(md->documentSession().manifest().mainObjectId, error));
    auto *editor = md->activeEditor();
    editor->insertPlainText(">>\ninput\n==" + name + "\nold output\n##");
    auto cursor = editor->document()->find("==" + name);
    cursor.movePosition(QTextCursor::EndOfBlock);
    editor->setTextCursor(cursor);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(provider->jobs.size(), 1);
    cursor.setPosition(1);
    editor->setTextCursor(cursor);
    md->showOverallView();
    auto *overall = view(*md);
    QTRY_COMPARE(QApplication::focusWidget(), overall->browser());
    auto *focus = QApplication::focusWidget();
    QSignalSpy builds(overall, &OverallView::buildStarted);
    QVERIFY(!overall->isStale());
    provider->jobs.first()->finish({true, "Late stored result"});
    QTRY_VERIFY(editor->toPlainText().contains("Late stored result"));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(builds.count(), 1);
    QVERIFY(overall->browser()->toPlainText().contains("Late stored result"));
    QVERIFY(!overall->browser()->toPlainText().contains("==" + name));
    QCOMPARE(provider->jobs.size(), 1);
    QCOMPARE(editor->textCursor().position(), 1);
    QVERIFY(!md->activeEditor());
    QCOMPARE(QApplication::focusWidget(), focus);
    md->refreshOverallView();
    md->showFiles();
    md->showOverallView();
    QCOMPARE(provider->jobs.size(), 1);
    editor->undo();
    QTRY_VERIFY(!overall->isStale());
    QVERIFY(overall->browser()->toPlainText().contains("old output"));
    QCOMPARE(provider->jobs.size(), 1);
}

void MultiDocumentViewTests::readingPositionAndFocus()
{
    MainWindow window;
    window.resize(1100, 700);
    window.show();
    auto *md = newDocument(window);
    auto *document = source(*md, md->documentSession().manifest().mainObjectId);
    QString text;
    for (int i = 0; i < 200; ++i)
        text += QString("Paragraph %1: several words for a stable reading position.\n\n").arg(i);
    setText(*document, text);
    md->showOverallView();
    auto *overall = view(*md);
    auto *browser = overall->browser();
    QTRY_COMPARE(QApplication::focusWidget(), browser);
    QSignalSpy builds(overall, &OverallView::buildStarted);
    browser->zoomIn(3);
    const auto font = browser->font();
    browser->setTextCursor(browser->document()->find("Paragraph 50"));
    browser->verticalScrollBar()->setValue(browser->verticalScrollBar()->maximum() / 2);
    QVERIFY(browser->verticalScrollBar()->value() > 0);
    const auto position = browser->cursorForPosition(QPoint(4, 4)).position();
    const auto selected = browser->textCursor().selectedText();
    const auto *focus = QApplication::focusWidget();
    QCOMPARE(builds.count(), 0);
    md->refreshOverallView();
    QCOMPARE(builds.count(), 1);
    QCOMPARE(browser->font(), font);
    QCOMPARE(browser->textCursor().selectedText(), selected);
    QCOMPARE(browser->cursorForPosition(QPoint(4, 4)).position(), position);
    QCOMPARE(QApplication::focusWidget(), focus);
    QTextCursor append(document);
    append.movePosition(QTextCursor::End);
    append.insertText("New final paragraph");
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(browser->cursorForPosition(QPoint(4, 4)).position(), position);
    QCOMPARE(browser->font(), font);
    QCOMPARE(QApplication::focusWidget(), focus);
    QString error;
    QVERIFY(md->openObject(md->documentSession().manifest().styleSheetObjectId, error));
    auto *editor = md->activeEditor();
    editor->setFocus();
    const auto before = builds.count();
    md->refreshOverallView();
    QCOMPARE(builds.count(), before + 1);
    QCOMPARE(md->activeEditor(), editor);
    QCOMPARE(QApplication::focusWidget(), editor);
}

void MultiDocumentViewTests::mainSelectionAndReload()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    auto &session = md->documentSession();
    setText(*source(*md, session.manifest().mainObjectId), "First main");
    const auto other = addObject(*md, "other.html", ObjectType::Html, "<h2>Other main</h2>");
    md->showOverallView();
    auto *overall = view(*md);
    QString error;
    QVERIFY(session.setMainObjectId(other, error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Other main"));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("First main"));
    QVERIFY(session.setMainObjectId({}, error));
    QTRY_VERIFY(!overall->errorMessage().isEmpty());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("First main"));
    QVERIFY(session.undoFileAction(error));
    QTRY_VERIFY(!overall->isStale());
    QTemporaryDir directory;
    QVERIFY(md->save(directory.filePath("first.zip"), error));
    const auto before = snapshot(*md);
    QVERIFY(!session.isModified());
    md->refreshOverallView();
    QVERIFY(!session.isModified());
    QCOMPARE(snapshot(*md), before);
    QVERIFY(!md->load(directory.filePath("missing.zip"), error));
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("First main"));
    MultiDocument replacement;
    QString id;
    QVERIFY(replacement
                .addObject("replacement.html", ObjectType::Html, "<h1>Loaded main</h1>", id, error));
    QVERIFY(replacement.setMainObjectId(id, error));
    QVERIFY(ArchiveStore().save(directory.filePath("replacement.zip"), replacement, error));
    QVERIFY(md->load(directory.filePath("replacement.zip"), error));
    QVERIFY(!overall->hasSuccessfulBuild());
    QVERIFY(overall->browser()->toPlainText().isEmpty());
    md->showOverallView();
    QTRY_VERIFY(!overall->isStale());
    QCOMPARE(overall->browser()->toPlainText(), QStringLiteral("Loaded main"));
    QVERIFY(!session.isModified());
}

void MultiDocumentViewTests::screenshots()
{
    MainWindow window;
    window.resize(1150, 820);
    window.show();
    auto *md = newDocument(window);
    QFile fixture(QFINDTESTDATA("fixtures/multidocument/verse-python-mw.txt"));
    QVERIFY(fixture.open(QIODevice::ReadOnly));
    setText(
        *source(*md, md->documentSession().manifest().mainObjectId),
        QString::fromUtf8(
            "<h1>MultiDocument — Gesamtansicht</h1>\n\n"
            "Text, Sanskrit und gespeicherte Versanalyse in einer Ansicht.\n\n"
            "वसुधैव कुटुम्बकम्\n\n<markdown>\n## Markdown\n"
            "- **Formatiert** und automatisch umbrochen\n</markdown>\n\n")
            + QString::fromUtf8(fixture.readAll()));
    md->showOverallView();
    auto *overall = view(*md);
    QVERIFY(!overall->isStale());
    QVERIFY(overall->browser()->document()->find("Bedeutungen").currentTable());
    QVERIFY(window.grab().save("toylisp-multidocument-view-screenshot.png"));
    window.resize(760, 680);
    QCoreApplication::processEvents();
    auto *toolbar = md->findChild<QToolBar *>("multiDocumentToolbar");
    QVERIFY(toolbar->findChild<QToolButton *>("qt_toolbar_ext_button")->isVisible());
    QVERIFY(window.grab().save("toylisp-multidocument-view-narrow-screenshot.png"));
}

QTEST_MAIN(MultiDocumentViewTests)
