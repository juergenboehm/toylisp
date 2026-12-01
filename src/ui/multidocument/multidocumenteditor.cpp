#include "multidocumenteditor.h"

#include "imageview.h"
#include "multidocument/render/htmlrenderer.h"
#include "multidocument/render/imagedecoder.h"
#include "objectview.h"
#include "overallview.h"
#include <QAction>
#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyle>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace multidocument;

MultiDocumentEditor::MultiDocumentEditor(
    QWidget *parent,
    const ArchiveStore &store,
    std::shared_ptr<const render::Renderer> renderer,
    std::shared_ptr<const SourceEditorFactory> editorFactory,
    const MultiDocument &initialDocument)
    : QWidget(parent)
    , store(store)
    , session(initialDocument)
    , editorFactory(
          editorFactory ? std::move(editorFactory) : std::make_shared<PlainTextEditorFactory>())
    , renderer(renderer ? std::move(renderer) : std::make_shared<render::HtmlRenderer>())
{
    setExternalUrlOpener({});
    setObjectName("multiDocumentEditor");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *toolbar = new QToolBar(tr("MultiDocument"), this);
    toolbar->setObjectName("multiDocumentToolbar");
    toolbar->setMovable(false);
    toolbar->setFloatable(false);
    toolbar->setIconSize(QSize(16, 16));
    toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    filesAction = toolbar->addAction(style()->standardIcon(QStyle::SP_DirIcon), tr("Files"));
    filesAction->setObjectName("multiDocumentFilesAction");
    filesAction->setCheckable(true);
    toolbar->addSeparator();
    objects = new QComboBox(toolbar);
    objects->setObjectName("multiDocumentObjectSelector");
    objects->setAccessibleName(tr("Document objects"));
    objects->setMinimumContentsLength(16);
    objects->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    toolbar->addWidget(objects);
    toolbar->addSeparator();
    createActions(*toolbar);
    layout->addWidget(toolbar);

    pages = new QStackedWidget(this);
    pages->setObjectName("multiDocumentPages");
    filePage = new QWidget(pages);
    auto *fileLayout = new QVBoxLayout(filePage);
    summary = new QLabel(filePage);
    summary->setObjectName("multiDocumentSummary");
    summary->setTextFormat(Qt::PlainText);
    summary->setWordWrap(true);
    fileLayout->addWidget(summary);
    resourceError = new QLabel(filePage);
    resourceError->setObjectName("multiDocumentResourceError");
    resourceError->setTextFormat(Qt::PlainText);
    resourceError->setWordWrap(true);
    resourceError->hide();
    fileLayout->addWidget(resourceError);
    files = new QTreeWidget(filePage);
    files->setObjectName("multiDocumentFiles");
    files->setHeaderLabels({tr("File"), tr("Type"), tr("Role"), tr("Bytes"), tr("Modified")});
    files->setRootIsDecorated(false);
    files->setSelectionMode(QAbstractItemView::SingleSelection);
    files->setSelectionBehavior(QAbstractItemView::SelectRows);
    files->setEditTriggers(QAbstractItemView::NoEditTriggers);
    files->setContextMenuPolicy(Qt::CustomContextMenu);
    files->header()->setStretchLastSection(false);
    files->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int column = 1; column < 5; ++column)
        files->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    fileLayout->addWidget(files);
    filePage->setFocusProxy(files);
    auto *hint = new QLabel(
        tr("Double-click a file to edit it. Overall view displays the main document."), filePage);
    hint->setObjectName("multiDocumentAvailability");
    hint->setWordWrap(true);
    fileLayout->addWidget(hint);
    pages->addWidget(filePage);
    layout->addWidget(pages);
    setFocusProxy(filePage);
    connect(pages, &QStackedWidget::currentChanged, this, [this] {
        setFocusProxy(pages->currentWidget());
    });

    connect(filesAction, &QAction::triggered, this, &MultiDocumentEditor::showFiles);
    connect(
        objects,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        &MultiDocumentEditor::openSelected);
    connect(
        objects,
        QOverload<int>::of(&QComboBox::activated),
        this,
        &MultiDocumentEditor::openSelected);
    connect(files, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *item) {
        if (item) {
            const QSignalBlocker blocker(objects);
            objects->setCurrentIndex(objects->findData(item->data(0, Qt::UserRole)));
        }
        updateActions();
    });
    connect(files, &QTreeWidget::itemDoubleClicked, this, &MultiDocumentEditor::openSelected);
    connect(files, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        if (auto *item = files->itemAt(position))
            files->setCurrentItem(item);
        QMenu menu(this);
        menu.addAction(openAction);
        menu.addSeparator();
        for (const auto *name : {"multiDocumentNewFileAction", "multiDocumentImportAction"})
            menu.addAction(findChild<QAction *>(name));
        menu.addAction(exportAction);
        menu.addAction(renameAction);
        menu.addAction(replaceAction);
        menu.addAction(deleteAction);
        menu.addSeparator();
        menu.addAction(mainAction);
        menu.addAction(styleAction);
        menu.addSeparator();
        menu.addAction(undoAction);
        menu.addAction(redoAction);
        menu.exec(files->viewport()->mapToGlobal(position));
    });
    connect(
        &session,
        &MultiDocumentSession::fileHistoryChanged,
        this,
        &MultiDocumentEditor::refreshContents);
    connect(&session, &MultiDocumentSession::storageStateChanged, this, [this] {
        updateFileRows();
        emit documentStateChanged();
    });
    refreshContents();
}

MultiDocumentEditor::~MultiDocumentEditor()
{
    destroying = true;
    pages->setCurrentWidget(filePage);
    qDeleteAll(contentViews);
    contentViews.clear();
    delete overallView;
    overallView = nullptr;
    disconnect(&session, nullptr, this, nullptr);
    const auto attachments = views.values();
    views.clear();
    for (auto view : attachments) {
        if (!view)
            continue;
        disconnect(view, nullptr, this, nullptr);
        if (auto *editor = view->editorAdapter())
            editor->cancelPendingWork();
        delete view.data();
    }
}

MultiDocumentSession &MultiDocumentEditor::documentSession()
{
    return session;
}

const MultiDocumentSession &MultiDocumentEditor::documentSession() const
{
    return session;
}

bool MultiDocumentEditor::load(const QString &path, QString &error)
{
    QScopedValueRollback<bool> guard(loading, true);
    if (!session.load(path, store, error))
        return false;
    clearNavigation();
    pendingDisplayPages.clear();
    pendingActiveDisplay.reset();
    ++displayRestoreGeneration;
    if (overallView)
        overallView->reset();
    resourceError->hide();
    showFiles();
    if (const auto saved
        = DisplayStateStore::load(session.filePath(), session.manifest().documentId)) {
        pendingDisplayPages = saved->pages;
        if (saved->active >= 0)
            pendingActiveDisplay = saved->pages.at(saved->active);
    }
    if (isVisible())
        restoreSavedDisplayState();
    return true;
}

bool MultiDocumentEditor::save(const QString &path, QString &error)
{
    if (!session.save(path, store, error))
        return false;
    saveDisplayState();
    return true;
}

QString MultiDocumentEditor::selectedObjectId() const
{
    return objects->currentData().toString();
}

QPlainTextEdit *MultiDocumentEditor::activeEditor() const
{
    if (destroying || pages->currentWidget() == filePage)
        return nullptr;
    for (auto view : views) {
        const auto source = view ? view->content() : nullptr;
        if (source && source->isActive() && view->widget() == pages->currentWidget())
            return view->textEditor();
    }
    return nullptr;
}

QList<QPlainTextEdit *> MultiDocumentEditor::textEditors() const
{
    QList<QPlainTextEdit *> result;
    if (!destroying) {
        for (auto view : views) {
            if (view && view->textEditor())
                result.append(view->textEditor());
        }
    }
    return result;
}

SourceEditorAdapter *MultiDocumentEditor::editorAdapter(QWidget *page) const
{
    for (auto view : views) {
        if (view && view->widget() == page)
            return view->editorAdapter();
    }
    return nullptr;
}

SourceEditorAdapter *MultiDocumentEditor::activeEditorAdapter() const
{
    return activeEditor() ? editorAdapter(pages->currentWidget()) : nullptr;
}

QList<SourceEditorAdapter *> MultiDocumentEditor::editorAdapters() const
{
    QList<SourceEditorAdapter *> result;
    if (!destroying) {
        for (auto view : views) {
            if (view && view->editorAdapter())
                result.append(view->editorAdapter());
        }
    }
    return result;
}

void MultiDocumentEditor::showFiles()
{
    advanceDisplayTarget();
    rememberPosition();
    viewingObject = false;
    pages->setCurrentWidget(filePage);
    filesAction->setChecked(true);
    updateActions();
    emit activeEditorChanged();
}

OverallView *MultiDocumentEditor::ensureOverallView()
{
    if (!overallView) {
        overallView = new OverallView(session, renderer, pages);
        pages->addWidget(overallView);
        connectView(*overallView);
    }
    return overallView;
}

void MultiDocumentEditor::showOverallView()
{
    advanceDisplayTarget();
    rememberPosition();
    auto *view = ensureOverallView();
    viewingObject = false;
    const bool alreadyVisible = view->isVisible();
    pages->setCurrentWidget(view);
    filesAction->setChecked(false);
    if (alreadyVisible)
        view->ensureCurrent();
    restorePendingPage(*view, DisplayKind::Overall, session.manifest().mainObjectId);
    if (view->hasSuccessfulBuild()) {
        const QSignalBlocker blocker(objects);
        objects->setCurrentIndex(objects->findData(view->displayedObjectId()));
        selectObject(view->displayedObjectId());
    }
    updateActions();
    emit activeEditorChanged();
    view->setFocus();
    if (view->hasSuccessfulBuild()) {
        if (navigationIndex >= 0 && displays(navigationHistory[navigationIndex].target))
            rememberPosition();
        else
            recordVisit(targetFor(*view));
    }
}

void MultiDocumentEditor::refreshOverallView()
{
    if (auto *view = qobject_cast<OverallView *>(pages->currentWidget()))
        view->refresh();
    else
        ensureOverallView()->refresh();
}

void MultiDocumentEditor::openSelected()
{
    if (selectedObjectId().isEmpty())
        return;
    QString error;
    if (!openObject(selectedObjectId(), error))
        reportError(error);
}

bool MultiDocumentEditor::openObject(const QString &id, QString &error)
{
    advanceDisplayTarget();
    rememberPosition();
    return activateObject(id, error, false);
}

bool MultiDocumentEditor::activateObject(const QString &id, QString &error, bool preserveOnError)
{
    error.clear();
    const auto content = session.objectSession(id);
    if (!content) {
        error = tr("The selected object no longer exists.");
        return false;
    }
    const auto manifest = session.manifest();
    ObjectMetadata metadata;
    for (const auto &entry : manifest.objects) {
        if (entry.id == id)
            metadata = entry;
    }
    resourceError->hide();
    if (metadata.type == ObjectType::Audio || metadata.type == ObjectType::Binary) {
        viewingObject = false;
        {
            const QSignalBlocker blocker(objects);
            objects->setCurrentIndex(objects->findData(id));
        }
        selectObject(id);
        pages->setCurrentWidget(filePage);
        filesAction->setChecked(true);
        updateActions();
        emit activeEditorChanged();
        files->setFocus();
        return true;
    }
    const auto failed = [this, &metadata, &error, &id, preserveOnError] {
        error = metadata.path + QStringLiteral(": ") + error;
        if (preserveOnError)
            return false;
        openedObjectId = id;
        viewingObject = true;
        {
            const QSignalBlocker blocker(objects);
            objects->setCurrentIndex(objects->findData(id));
        }
        selectObject(id);
        pages->setCurrentWidget(filePage);
        filesAction->setChecked(true);
        updateActions();
        emit activeEditorChanged();
        resourceError->setText(error);
        resourceError->show();
        return false;
    };
    auto view = views.value(content.get());
    if (!view) {
        QWidget *page;
        std::unique_ptr<SourceEditorAdapter> editor;
        if (isTextObject(metadata.type)) {
            editor = editorFactory->create(content, metadata, pages, error);
            if (!editor)
                return failed();
            page = editor->editor();
            page->setProperty("multiDocumentObjectId", id);
        } else {
            page = imagePage(metadata, content, error);
            if (!page)
                return failed();
        }
        pages->addWidget(page);
        auto *createdEditor = editor.get();
        view = new ObjectView(content, *page, std::move(editor));
        views.insert(content.get(), view);
        connect(view, &QObject::destroyed, this, [this, key = content.get()] { views.remove(key); });
        connect(view, &ObjectView::invalidated, this, [this, view] {
            if (view && pages->currentWidget() == view->widget()) {
                pages->setCurrentWidget(filePage);
                filesAction->setChecked(true);
                emit activeEditorChanged();
            }
        });
        if (createdEditor)
            emit editorCreated(createdEditor);
    }
    view->activate();
    if (auto *image = qobject_cast<ImageView *>(view->widget()))
        image->setPath(metadata.path);
    openedObjectId = id;
    viewingObject = true;
    {
        const QSignalBlocker blocker(objects);
        objects->setCurrentIndex(objects->findData(id));
    }
    selectObject(id);
    pages->setCurrentWidget(view->widget());
    filesAction->setChecked(false);
    updateActions();
    emit activeEditorChanged();
    view->widget()->setFocus();
    restorePendingPage(
        *view->widget(), view->textEditor() ? DisplayKind::Editor : DisplayKind::Image, id);
    return true;
}

ImageView *MultiDocumentEditor::imagePage(
    const ObjectMetadata &metadata, const std::shared_ptr<ObjectSession> &content, QString &error)
{
    render::DecodedImage decoded;
    render::Diagnostic diagnostic;
    if (!render::ImageDecoder::decode(content->data(), {}, decoded, diagnostic)) {
        error = diagnostic.message;
        return nullptr;
    }
    return new ImageView(decoded, metadata.path, pages);
}

QIcon MultiDocumentEditor::objectIcon(ObjectType type) const
{
    QString name;
    switch (type) {
    case ObjectType::Text:
        name = QStringLiteral("text-x-generic");
        break;
    case ObjectType::Html:
        name = QStringLiteral("text-html");
        break;
    case ObjectType::Css:
        name = QStringLiteral("text-css");
        break;
    case ObjectType::Image:
        name = QStringLiteral("image-x-generic");
        break;
    case ObjectType::Audio:
        name = QStringLiteral("audio-x-generic");
        break;
    case ObjectType::Binary:
        name = QStringLiteral("application-octet-stream");
        break;
    }
    return QIcon::fromTheme(name, style()->standardIcon(QStyle::SP_FileIcon));
}

void MultiDocumentEditor::refreshContents()
{
    resourceError->hide();
    const auto selected = selectedObjectId();
    const auto manifest = session.manifest();
    {
        const QSignalBlocker objectBlocker(objects);
        const QSignalBlocker fileBlocker(files);
        objects->clear();
        files->clear();
        rows.clear();
        QString mainPath;
        for (const auto &metadata : manifest.objects) {
            const auto icon = objectIcon(metadata.type);
            objects->addItem(icon, metadata.path, metadata.id);
            QString role;
            if (metadata.id == manifest.mainObjectId) {
                role = tr("Main document");
                mainPath = metadata.path;
            } else if (metadata.id == manifest.styleSheetObjectId)
                role = tr("Stylesheet");
            auto *item = new QTreeWidgetItem(
                files, {metadata.path, objectTypeName(metadata.type), role, {}, {}});
            item->setData(0, Qt::UserRole, metadata.id);
            item->setIcon(0, icon);
            item->setToolTip(0, metadata.path);
            item->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
            rows.insert(metadata.id, item);
        }
        objects->setEnabled(!manifest.objects.isEmpty());
        int index = objects->findData(selected);
        if (index < 0)
            index = objects->findData(manifest.mainObjectId);
        if (index < 0 && objects->count() > 0)
            index = 0;
        objects->setCurrentIndex(index);
        selectObject(selectedObjectId());
        summary->setText(
            mainPath.isEmpty()
                ? tr("%1 objects — no main document selected").arg(manifest.objects.size())
                : tr("%1 objects — main document: %2").arg(manifest.objects.size()).arg(mainPath));
    }
    updateFileRows();
    if (viewingObject && !loading && session.objectSession(openedObjectId)) {
        QString error;
        if (!openObject(openedObjectId, error))
            emit diagnostic(error);
    }
    emit activeEditorChanged();
}

void MultiDocumentEditor::updateFileRows()
{
    for (auto it = rows.constBegin(); it != rows.constEnd(); ++it) {
        const auto content = session.objectSession(it.key());
        if (!content)
            continue;
        it.value()->setText(3, QString::number(content->data().size()));
        it.value()->setText(4, session.isObjectModified(it.key()) ? QStringLiteral("*") : QString());
    }
    updateActions();
}

void MultiDocumentEditor::selectObject(const QString &id)
{
    const QSignalBlocker blocker(files);
    if (auto *item = rows.value(id)) {
        files->setCurrentItem(item);
        files->scrollToItem(item);
    }
}
