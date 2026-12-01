#include "multidocumentnavigationtests.h"

#include "ui/documenttab.h"
#include "ui/editor.h"
#include "ui/mainwindow.h"
#include "multidocument/imageview.h"
#include "ui/multidocument/multidocumenteditor.h"
#include "ui/multidocument/multidocumenttab.h"
#include "multidocument/overallview.h"
#include <QAction>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include <QImage>
#include <QMenu>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextBrowser>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>

using namespace multidocument;

Evaluation NavigationCountingEvaluator::evaluate(const QString &)
{
    ++calls;
    return {true, "must not run"};
}

MultiDocumentEditor *MultiDocumentNavigationTests::newDocument(MainWindow &window)
{
    window.findChild<QAction *>("newMultiDocumentAction")->trigger();
    auto *md = qobject_cast<MultiDocumentEditor *>(window.currentDocumentTab()->widget());
    if (!md)
        qFatal("Missing MultiDocument");
    return md;
}

QString MultiDocumentNavigationTests::addObject(
    MultiDocumentEditor &editor, const QString &path, ObjectType type, const QByteArray &data)
{
    QString error;
    QStringList ids;
    if (!editor.documentSession().importObjects({{path, type, data}}, ids, error))
        qFatal("Cannot add fixture object: %s", qPrintable(error));
    return ids.first();
}

NavigationFixture MultiDocumentNavigationTests::populate(MultiDocumentEditor &editor)
{
    NavigationFixture ids;
    ids.main = editor.documentSession().manifest().mainObjectId;
    ids.css = editor.documentSession().manifest().styleSheetObjectId;
    ids.chapter = addObject(
        editor,
        "chapter.html",
        ObjectType::Html,
        "<h1>Chapter content</h1><p><a href='next.txt'>Next</a> — <a href='main.txt'>Main</a></p>");
    ids.next = addObject(editor, "next.txt", ObjectType::Text, "Next content");
    ids.image = addObject(editor, "image.png", ObjectType::Image, png());
    ids.audio = addObject(editor, "audio.wav", ObjectType::Audio, "opaque audio");
    ids.binary = addObject(editor, "binary.bin", ObjectType::Binary, QByteArray("\0\xff", 2));
    setText(
        editor,
        ids.main,
        "<h1>Main content</h1><p><a href='chapter.html'>Chapter</a> — "
        "<a href='next.txt'>Next</a> — <a href='image.png'>Image</a> — "
        "<a href='audio.wav'>Audio</a> — <a href='binary.bin'>Binary</a> — "
        "<a href='style.css'>CSS</a></p>");
    return ids;
}

void MultiDocumentNavigationTests::setText(
    MultiDocumentEditor &editor, const QString &id, const QString &text)
{
    QString error;
    auto *document = editor.documentSession().objectSession(id)->textDocument(error);
    if (!document)
        qFatal("Cannot open fixture source");
    QTextCursor cursor(document);
    cursor.select(QTextCursor::Document);
    cursor.insertText(text);
}

OverallView *MultiDocumentNavigationTests::rich(MultiDocumentEditor &editor)
{
    auto *view = qobject_cast<OverallView *>(
        editor.findChild<QStackedWidget *>("multiDocumentPages")->currentWidget());
    if (!view)
        qFatal("Missing current content view");
    return view;
}

QUrl MultiDocumentNavigationTests::link(OverallView &view, const QString &text)
{
    const auto cursor = view.browser()->document()->find(text);
    const auto href = cursor.charFormat().anchorHref();
    if (href.isEmpty())
        qFatal("Missing fixture link: %s", qPrintable(text));
    return QUrl(href);
}

void MultiDocumentNavigationTests::click(MultiDocumentEditor &editor, const QString &text)
{
    auto *view = rich(editor);
    const auto url = link(*view, text);
    if (!QMetaObject::invokeMethod(view->browser(), "anchorClicked", Q_ARG(QUrl, url)))
        qFatal("Cannot activate fixture link");
}

QByteArray MultiDocumentNavigationTests::png()
{
    QImage image(900, 700, QImage::Format_ARGB32);
    image.fill(QColor("#315d7a"));
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "PNG"))
        qFatal("Cannot create image fixture");
    return data;
}

QString MultiDocumentNavigationTests::paragraphs(int count)
{
    QString text;
    for (int i = 0; i < count; ++i)
        text += QString("<p>Paragraph %1: several words for navigation and reading position.</p>")
                    .arg(i);
    return text;
}

QByteArray MultiDocumentNavigationTests::snapshot(MultiDocumentEditor &editor)
{
    MultiDocument model;
    QString error;
    QByteArray json;
    if (!editor.documentSession().snapshot(model, error) || !model.manifest().toJson(json, error))
        qFatal("Cannot capture fixture snapshot");
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream << json;
    for (const auto &object : model.objects())
        stream << object.data;
    return data;
}

void MultiDocumentNavigationTests::initTestCase()
{
    QVERIFY(settingsDirectory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDirectory.path());
    QApplication::setStyle("Fusion");
    QApplication::setFont(QFont("Segoe UI", 9));
}

void MultiDocumentNavigationTests::init()
{
    QSettings("ToyLisp", "ToyLisp").clear();
}

void MultiDocumentNavigationTests::mouseNavigationAndEditing()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    auto *mainView = rich(*md);
    auto *browser = rich(*md)->browser();
    QTRY_COMPARE(QApplication::focusWidget(), browser);
    auto cursor = browser->document()->find("Chapter");
    cursor.setPosition(cursor.selectionStart());
    const auto start = browser->cursorRect(cursor).center();
    cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::MoveAnchor, 5);
    const auto end = browser->cursorRect(cursor).center();
    QTest::mouseClick(browser->viewport(), Qt::LeftButton, Qt::NoModifier, (start + end) / 2);
    QTRY_COMPARE(rich(*md)->displayedObjectId(), ids.chapter);
    QVERIFY(rich(*md)->browser()->toPlainText().contains("Chapter content"));
    QVERIFY(!md->activeEditor());
    QCOMPARE(md->documentSession().manifest().mainObjectId, ids.main);
    QVERIFY(window.findChild<QAction *>("navigateBackAction")->isEnabled());
    QVERIFY(!window.findChild<QAction *>("navigateForwardAction")->isEnabled());
    click(*md, "Main");
    QCOMPARE(rich(*md), mainView);
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.chapter);
    md->findChild<QAction *>("multiDocumentEditViewObjectAction")->trigger();
    QVERIFY(md->activeEditor());
    QCOMPARE(md->activeEditor()->property("multiDocumentObjectId").toString(), ids.chapter);
    QVERIFY(md->activeEditor()->toPlainText().startsWith("<h1>"));
    window.findChild<QAction *>("navigateBackAction")->trigger();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.main);
    QVERIFY(!md->canNavigateBack());
    window.findChild<QAction *>("navigateForwardAction")->trigger();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.chapter);
    QVERIFY(!md->activeEditor());
    QCOMPARE(md->documentSession().manifest().mainObjectId, ids.main);
}

void MultiDocumentNavigationTests::anchorsAndReadingPositions()
{
    MainWindow window;
    window.resize(1050, 700);
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    setText(
        *md,
        ids.main,
        "<p><a href='#bottom'>Bottom</a></p>" + paragraphs(160)
            + "<h2 id='bottom'>Bottom anchor</h2>" + paragraphs(30));
    md->showOverallView();
    auto *view = rich(*md);
    auto *browser = view->browser();
    QTRY_COMPARE(QApplication::focusWidget(), browser);
    QVERIFY(view->hasAnchor("bottom"));
    browser->zoomIn(2);
    browser->setTextCursor(browser->document()->find("Paragraph 5"));
    browser->verticalScrollBar()->setValue(80);
    const auto before = browser->cursorForPosition(QPoint(4, 4)).position();
    const auto selection = browser->textCursor().selectedText();
    const auto font = browser->font();
    QSignalSpy builds(view, &OverallView::buildStarted);
    click(*md, "Bottom");
    QCOMPARE(rich(*md), view);
    QVERIFY(browser->verticalScrollBar()->value() > 80);
    const auto after = browser->cursorForPosition(QPoint(4, 4)).position();
    md->navigateBack();
    QCOMPARE(browser->cursorForPosition(QPoint(4, 4)).position(), before);
    QCOMPARE(browser->textCursor().selectedText(), selection);
    QCOMPARE(browser->font(), font);
    QVERIFY(!md->canNavigateBack());
    md->navigateForward();
    QCOMPARE(browser->cursorForPosition(QPoint(4, 4)).position(), after);
    QCOMPARE(builds.count(), 0);
}

void MultiDocumentNavigationTests::independentHistoriesAndBranch()
{
    MainWindow window;
    window.show();
    auto *plain = window.currentDocumentTab()->activeEditor();
    plain->insertPlainText("Keep the simple tab");
    plain->selectAll();
    auto *first = newDocument(window);
    const auto ids = populate(*first);
    first->showOverallView();
    click(*first, "Chapter");
    click(*first, "Next");
    first->navigateBack();
    QVERIFY(first->canNavigateForward());
    first->showMainDocument();
    QVERIFY(!first->canNavigateForward());
    first->navigateBack();
    QCOMPARE(rich(*first)->displayedObjectId(), ids.chapter);
    auto *second = newDocument(window);
    const auto secondIds = populate(*second);
    second->showOverallView();
    QVERIFY(!second->canNavigateBack());
    QVERIFY(!window.findChild<QAction *>("navigateBackAction")->isEnabled());
    click(*second, "Next");
    second->navigateBack();
    QVERIFY(second->canNavigateForward());
    auto *tabs = window.findChild<QTabWidget *>("documentTabs");
    tabs->setCurrentWidget(first);
    QVERIFY(window.findChild<QAction *>("navigateBackAction")->isEnabled());
    tabs->setCurrentIndex(0);
    QVERIFY(!window.findChild<QAction *>("navigateBackAction")->isEnabled());
    QVERIFY(!window.findChild<QAction *>("navigateForwardAction")->isEnabled());
    QCOMPARE(plain->textCursor().selectedText(), QStringLiteral("Keep the simple tab"));
    tabs->setCurrentWidget(second);
    window.findChild<QAction *>("navigateForwardAction")->trigger();
    QCOMPARE(rich(*second)->displayedObjectId(), secondIds.next);
    QCOMPARE(rich(*first)->displayedObjectId(), ids.chapter);
}

void MultiDocumentNavigationTests::includedOrigins_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<QString>("encoded");
    QTest::newRow("unicode") << "targets/चित्र x.html"
                             << "../targets/%E0%A4%9A%E0%A4%BF%E0%A4%A4%E0%A5%8D%E0%A4%B0%20x.html";
    QTest::newRow("percent") << "targets/100%.html" << "../targets/100%25.html";
    QTest::newRow("hash-query") << "targets/#?.html" << "../targets/%23%3F.html";
    QTest::newRow("decode-once") << "targets/%2F.html" << "../targets/%252F.html";
}

void MultiDocumentNavigationTests::includedOrigins()
{
    QFETCH(QString, path);
    QFETCH(QString, encoded);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto main = md->documentSession().manifest().mainObjectId;
    const auto target = addObject(
        *md,
        path,
        ObjectType::Html,
        (paragraphs(80) + "<h2 id='ziel%2F'>Target anchor</h2>" + paragraphs(20)).toUtf8());
    addObject(
        *md,
        "parts/start.html",
        ObjectType::Html,
        ("<p><a href='#local'>Local</a> — <a href='" + encoded + "#ziel%252F'>Target</a></p>"
         + paragraphs(30) + "<h2 id='local'>Included anchor</h2>" + paragraphs(10))
            .toUtf8());
    setText(*md, main, "<include href='parts/start.html'>");
    md->showOverallView();
    auto *overall = rich(*md);
    click(*md, "Local");
    QCOMPARE(rich(*md), overall);
    QVERIFY(overall->browser()->verticalScrollBar()->value() > 0);
    md->navigateBack();
    const auto url = link(*overall, "Target");
    QCOMPARE(url.path(QUrl::FullyDecoded).mid(1), path);
    QCOMPARE(url.fragment(QUrl::FullyDecoded), QStringLiteral("ziel%2F"));
    click(*md, "Target");
    QCOMPARE(rich(*md)->displayedObjectId(), target);
    QVERIFY(rich(*md)->hasAnchor("ziel%2F"));
    QVERIFY(rich(*md)->browser()->verticalScrollBar()->value() > 0);
    QCOMPARE(md->documentSession().manifest().mainObjectId, main);
    md->navigateBack();
    QCOMPARE(rich(*md), overall);
}

void MultiDocumentNavigationTests::resourceLinks_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("image") << "Image";
    QTest::newRow("audio") << "Audio";
    QTest::newRow("binary") << "Binary";
    QTest::newRow("css") << "CSS";
}

void MultiDocumentNavigationTests::resourceLinks()
{
    QFETCH(QString, name);
    MainWindow window;
    window.resize(1000, 700);
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    click(*md, name);
    QVERIFY(!md->activeEditor());
    auto *pages = md->findChild<QStackedWidget *>("multiDocumentPages");
    if (name == "Image") {
        auto *image = qobject_cast<ImageView *>(pages->currentWidget());
        QVERIFY(image);
        auto *area = image->findChild<QScrollArea *>();
        QTRY_VERIFY(area->verticalScrollBar()->maximum() > 70);
        QTRY_VERIFY(area->horizontalScrollBar()->maximum() > 45);
        area->verticalScrollBar()->setValue(70);
        area->horizontalScrollBar()->setValue(45);
        md->navigateBack();
        md->navigateForward();
        QCOMPARE(pages->currentWidget(), image);
        QCOMPARE(area->verticalScrollBar()->value(), 70);
        QCOMPARE(area->horizontalScrollBar()->value(), 45);
    } else {
        auto *files = md->findChild<QTreeWidget *>("multiDocumentFiles");
        QVERIFY(files->isVisible());
        const auto expected = name == "Audio" ? ids.audio : name == "Binary" ? ids.binary : ids.css;
        QCOMPARE(files->currentItem()->data(0, Qt::UserRole).toString(), expected);
        QVERIFY(md->findChild<QAction *>("multiDocumentExportAction")->isEnabled());
    }
    QVERIFY(window.findChild<QAction *>("navigateBackAction")->isEnabled());
    QVERIFY(!window.findChild<QAction *>("undoAction")->isEnabled());
    QVERIFY(md->findChild<QAction *>("multiDocumentUndoFileAction")->shortcuts().isEmpty());
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.main);
    QVERIFY(!md->canNavigateBack());
}

void MultiDocumentNavigationTests::externalLinks_data()
{
    QTest::addColumn<QString>("href");
    QTest::newRow("https") << "https://example.invalid/path?q=hello%20world#section";
    QTest::newRow("http") << "http://example.invalid/path";
    QTest::newRow("mailto") << "mailto:reader@example.invalid?subject=ToyLisp";
}

void MultiDocumentNavigationTests::externalLinks()
{
    QFETCH(QString, href);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto main = md->documentSession().manifest().mainObjectId;
    setText(*md, main, "<a href='" + href.toHtmlEscaped() + "'>External</a>");
    QList<QUrl> opened;
    md->setExternalUrlOpener([&opened](const QUrl &url) {
        opened.append(url);
        return true;
    });
    const auto before = snapshot(*md);
    const auto revision = md->documentSession().revision();
    md->showOverallView();
    QVERIFY(opened.isEmpty());
    auto *view = rich(*md);
    QVERIFY(!view->browser()->openExternalLinks());
    click(*md, "External");
    QCOMPARE(opened, QList<QUrl>{QUrl(href)});
    QCOMPARE(rich(*md), view);
    QVERIFY(!md->canNavigateBack());
    QVERIFY(!md->canNavigateForward());
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(md->documentSession().revision(), revision);
}

void MultiDocumentNavigationTests::externalFailureAndUnknownLinks()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    setText(
        *md,
        md->documentSession().manifest().mainObjectId,
        "<a href='https://example.invalid/failure'>External</a>");
    int calls = 0;
    md->setExternalUrlOpener([&calls](const QUrl &) {
        ++calls;
        return false;
    });
    md->showOverallView();
    auto *view = rich(*md);
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    click(*md, "External");
    QCOMPARE(calls, 1);
    QCOMPARE(diagnostics.count(), 1);
    QVERIFY(diagnostics.first().first().toString().contains("Cannot open external link"));
    for (const auto &url :
         {QUrl("file:///tmp/private.html"),
          QUrl("javascript:alert(1)"),
          QUrl("multidocument://foreign/main.txt"),
          QUrl("../outside")}) {
        QString error;
        QVERIFY(!md->followLink(url, error));
        QVERIFY(!error.isEmpty());
    }
    QCOMPARE(calls, 1);
    QCOMPARE(rich(*md), view);
    QVERIFY(!md->canNavigateBack());
}

void MultiDocumentNavigationTests::unavailableHistory_data()
{
    QTest::addColumn<QString>("operation");
    QTest::newRow("deleted") << "delete";
    QTest::newRow("renamed") << "rename";
    QTest::newRow("changed-type") << "type";
}

void MultiDocumentNavigationTests::unavailableHistory()
{
    QFETCH(QString, operation);
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    click(*md, "Chapter");
    click(*md, "Next");
    auto *current = rich(*md);
    QString error;
    if (operation == "delete")
        QVERIFY(md->documentSession().removeObject(ids.chapter, error));
    else if (operation == "rename")
        QVERIFY(md->documentSession().renameObject(ids.chapter, "renamed.html", error));
    else
        QVERIFY(md->documentSession().replaceObject(ids.chapter, ObjectType::Css, "p{}", error));
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    md->navigateBack();
    QCOMPARE(rich(*md), current);
    QCOMPARE(diagnostics.count(), 1);
    QVERIFY(diagnostics.first().first().toString().contains("chapter.html"));
    QVERIFY(md->canNavigateBack());
    QVERIFY(!md->canNavigateForward());
    QVERIFY(md->documentSession().undoFileAction(error));
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.chapter);
    QVERIFY(md->canNavigateForward());
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.main);
    QVERIFY(!md->canNavigateBack());
}

void MultiDocumentNavigationTests::staleLinkCannotRetarget()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    auto *view = rich(*md);
    const auto oldLink = link(*view, "Chapter");
    QString error;
    QVERIFY(md->documentSession().removeObject(ids.chapter, error));
    const auto replacement
        = addObject(*md, "chapter.html", ObjectType::Html, "Unrelated replacement");
    QVERIFY(replacement != ids.chapter);
    QVERIFY(!md->followLink(oldLink, error));
    QVERIFY(error.contains("chapter.html"));
    QCOMPARE(rich(*md), view);
    QVERIFY(!md->canNavigateBack());
    md->refreshOverallView();
    click(*md, "Chapter");
    QCOMPARE(rich(*md)->displayedObjectId(), replacement);
}

void MultiDocumentNavigationTests::failedTargetPreservesCurrent()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto main = md->documentSession().manifest().mainObjectId;
    addObject(*md, "bad.txt", ObjectType::Text, "<include href='missing.txt'>");
    addObject(*md, "bad.png", ObjectType::Image, "not an image");
    addObject(*md, "valid.html", ObjectType::Html, "<h1 id='good'>Valid</h1>");
    setText(
        *md,
        main,
        "<a href='bad.txt'>Bad text</a> — <a href='bad.png'>Bad image</a> — "
        "<a href='valid.html#absent'>Bad anchor</a>");
    md->showOverallView();
    auto *view = rich(*md);
    const auto before = snapshot(*md);
    for (const auto &label : {"Bad text", "Bad image", "Bad anchor"}) {
        QString error;
        QVERIFY(!md->followLink(link(*view, label), error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(rich(*md), view);
        QVERIFY(!md->canNavigateBack());
        QCOMPARE(snapshot(*md), before);
    }
}

void MultiDocumentNavigationTests::refreshAndSubeditors()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    QString error;
    QVERIFY(md->openObject(ids.chapter, error));
    auto *editor = md->activeEditor();
    auto cursor = editor->textCursor();
    cursor.setPosition(4);
    cursor.setPosition(11, QTextCursor::KeepAnchor);
    editor->setTextCursor(cursor);
    const auto selected = cursor.selectedText();
    const auto undo = editor->document()->availableUndoSteps();
    md->showOverallView();
    click(*md, "Chapter");
    auto *chapter = rich(*md);
    click(*md, "Next");
    auto *next = rich(*md);
    md->navigateBack();
    QCOMPARE(rich(*md), chapter);
    QSignalSpy chapterBuilds(chapter, &OverallView::buildStarted);
    QSignalSpy nextBuilds(next, &OverallView::buildStarted);
    md->refreshOverallView();
    QCOMPARE(rich(*md), chapter);
    QVERIFY(md->canNavigateForward());
    md->showFiles();
    QVERIFY(md->openObject(ids.chapter, error));
    QCOMPARE(md->activeEditor(), editor);
    QCOMPARE(editor->textCursor().selectedText(), selected);
    QCOMPARE(editor->document()->availableUndoSteps(), undo);
    md->navigateForward();
    QCOMPARE(rich(*md), next);
    md->navigateBack();
    QCOMPARE(rich(*md), chapter);
    QCOMPARE(chapterBuilds.count(), 1);
    QCOMPARE(nextBuilds.count(), 0);
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.main);
    QVERIFY(!md->canNavigateBack());
    QVERIFY(md->openObject(ids.main, error));
    md->showOverallView();
    QVERIFY(md->canNavigateForward());
}

void MultiDocumentNavigationTests::mainMarkerAndHome()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    click(*md, "Chapter");
    QString error;
    QVERIFY(md->documentSession().setMainObjectId(ids.next, error));
    md->findChild<QAction *>("multiDocumentHomeAction")->trigger();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.next);
    QCOMPARE(md->documentSession().manifest().mainObjectId, ids.next);
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.chapter);
    md->navigateBack();
    QCOMPARE(rich(*md)->displayedObjectId(), ids.main);
    QCOMPARE(md->documentSession().manifest().mainObjectId, ids.next);
    QVERIFY(!md->canNavigateBack());
}

void MultiDocumentNavigationTests::navigationDoesNotRunJobs()
{
    EvaluatorRegistry registry;
    QList<NavigationCountingEvaluator *> counters;
    for (const auto &name : {"arith", "macro", "sanskrit"}) {
        auto evaluator = std::make_unique<NavigationCountingEvaluator>();
        counters.append(evaluator.get());
        registry.addEvaluator(name, std::move(evaluator));
    }
    MainWindow window;
    auto *md = new MultiDocumentEditor(nullptr, toylisp::multiDocumentEditorOptions(registry));
    window.addDocumentTab(new MultiDocumentTab(*md, "Navigation fixture"));
    window.show();
    const auto ids = populate(*md);
    setText(
        *md,
        ids.next,
        ">>\n2+2\n==arith\n4\n##\n\n>>\ninput\n==macro\nStored macro\n##\n\n"
        ">>\ninput\n==sanskrit\nStored lookup\n##");
    QTemporaryDir directory;
    QString error;
    const auto archive = directory.filePath("navigation.zip");
    QVERIFY2(md->save(archive, error), qPrintable(error));
    QFile zip(archive);
    QVERIFY(zip.open(QIODevice::ReadOnly));
    const auto zipBefore = zip.readAll();
    const auto before = snapshot(*md);
    const auto revision = md->documentSession().revision();
    const auto fileHistory = md->documentSession().undoFileActionText();
    md->showOverallView();
    click(*md, "Chapter");
    click(*md, "Next");
    QVERIFY(rich(*md)->browser()->toPlainText().contains("Stored macro"));
    md->navigateBack();
    md->navigateForward();
    md->refreshOverallView();
    md->showMainDocument();
    for (auto *counter : counters)
        QCOMPARE(counter->calls, 0);
    QCOMPARE(snapshot(*md), before);
    QCOMPARE(md->documentSession().revision(), revision);
    QCOMPARE(md->documentSession().undoFileActionText(), fileHistory);
    QVERIFY(!md->documentSession().isModified());
    zip.seek(0);
    QCOMPARE(zip.readAll(), zipBefore);
}

void MultiDocumentNavigationTests::loadResetsHistory()
{
    MainWindow window;
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    md->showOverallView();
    auto *overall = rich(*md);
    click(*md, "Chapter");
    click(*md, "Next");
    QVERIFY(md->canNavigateBack());
    QTemporaryDir directory;
    QString error;
    QVERIFY(md->save(directory.filePath("saved.zip"), error));
    QVERIFY(!md->load(directory.filePath("missing.zip"), error));
    QVERIFY(md->canNavigateBack());
    QSignalSpy builds(overall, &OverallView::buildStarted);
    QSignalSpy diagnostics(md, &MultiDocumentEditor::diagnostic);
    QVERIFY(md->load(directory.filePath("saved.zip"), error));
    QCOMPARE(builds.count(), 0);
    QCOMPARE(diagnostics.count(), 0);
    QVERIFY(!md->canNavigateBack());
    QVERIFY(!md->canNavigateForward());
    QCOMPARE(rich(*md)->displayedObjectId(), ids.next);
    QCOMPARE(md->findChildren<OverallView *>("multiDocumentContentView").size(), 1);
    md->showOverallView();
    click(*md, "Chapter");
    QVERIFY(md->canNavigateBack());
}

void MultiDocumentNavigationTests::screenshotsAndOverflow()
{
    MainWindow window;
    window.resize(1150, 780);
    window.show();
    auto *md = newDocument(window);
    const auto ids = populate(*md);
    setText(
        *md,
        ids.chapter,
        "<h1>Aufbereitete Inhaltsansicht</h1><p>Ein besuchtes Dokument; die Hauptmarkierung "
        "bleibt unverändert.</p><p><a href='next.txt'>Weiter zum nächsten Text</a></p>"
        "<p>Zurück und Vorwärts stehen in der Haupttoolbar. Über Navigation → Objekt "
        "bearbeiten wird der Quelltext geöffnet.</p>");
    md->showOverallView();
    click(*md, "Chapter");
    auto *toolbar = window.findChild<QToolBar *>("fileToolbar");
    QVERIFY(toolbar->actions().contains(window.findChild<QAction *>("navigateBackAction")));
    QVERIFY(toolbar->actions().contains(window.findChild<QAction *>("navigateForwardAction")));
    QCoreApplication::processEvents();
    QVERIFY(window.grab().save("toylisp-multidocument-navigation-screenshot.png"));
    window.resize(760, 650);
    QCoreApplication::processEvents();
    auto *local = md->findChild<QToolBar *>("multiDocumentToolbar");
    auto *extension = local->findChild<QToolButton *>("qt_toolbar_ext_button");
    QVERIFY(extension->isVisible());
    bool reachable = false;
    QTimer::singleShot(0, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        auto *navigation = md->findChild<QAction *>("multiDocumentNavigationMenuAction");
        if (menu) {
            reachable = menu->actions().contains(navigation) && navigation->menu()
                        && navigation->menu()->actions().contains(
                            md->findChild<QAction *>("multiDocumentHomeAction"));
            menu->close();
        }
    });
    QTest::mouseClick(extension, Qt::LeftButton);
    QVERIFY(reachable);
    QVERIFY(window.grab().save("toylisp-multidocument-navigation-narrow-screenshot.png"));
}

QTEST_MAIN(MultiDocumentNavigationTests)
