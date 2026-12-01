#include "multidocumenteditor_p.h"

#include "multidocument/htmlrenderer.h"
#include "multidocument/imagedecoder.h"
#include "multidocument/imageview.h"
#include "multidocument/overallview.h"
#include "objectview_p.h"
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

static void initializeMultiDocumentResources()
{
#ifdef MULTIDOCUMENT_WIDGETS_STATIC_DEFINE
    static const bool initialized = [] {
        Q_INIT_RESOURCE(multidocument_widgets);
        return true;
    }();
    Q_UNUSED(initialized)
#endif
}

namespace multidocument {
using namespace detail;

detail::MultiDocumentEditorPrivate::MultiDocumentEditorPrivate(
    const MultiDocumentEditorOptions &options)
    : store(options.archiveStore)
    , session(options.initialDocument)
    , editorFactory(
          options.editorFactory ? options.editorFactory : std::make_shared<PlainTextEditorFactory>())
    , renderer(options.renderer ? options.renderer : std::make_shared<render::HtmlRenderer>())
    , localStateStorage(options.localStateStorage)
    , viewFont(options.viewFont)
{}

MultiDocumentEditor::MultiDocumentEditor(QWidget *parent, const MultiDocumentEditorOptions &options)
    : QWidget(parent)
    , d(std::make_unique<detail::MultiDocumentEditorPrivate>(options))
{
    initializeMultiDocumentResources();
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
    d->filesAction = toolbar->addAction(style()->standardIcon(QStyle::SP_DirIcon), tr("Files"));
    d->filesAction->setObjectName("multiDocumentFilesAction");
    d->filesAction->setCheckable(true);
    toolbar->addSeparator();
    d->objects = new QComboBox(toolbar);
    d->objects->setObjectName("multiDocumentObjectSelector");
    d->objects->setAccessibleName(tr("Document objects"));
    d->objects->setMinimumContentsLength(16);
    d->objects->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    toolbar->addWidget(d->objects);
    toolbar->addSeparator();
    createActions(*toolbar);
    layout->addWidget(toolbar);

    d->pages = new QStackedWidget(this);
    d->pages->setObjectName("multiDocumentPages");
    d->filePage = new QWidget(d->pages);
    auto *fileLayout = new QVBoxLayout(d->filePage);
    d->summary = new QLabel(d->filePage);
    d->summary->setObjectName("multiDocumentSummary");
    d->summary->setTextFormat(Qt::PlainText);
    d->summary->setWordWrap(true);
    fileLayout->addWidget(d->summary);
    d->resourceError = new QLabel(d->filePage);
    d->resourceError->setObjectName("multiDocumentResourceError");
    d->resourceError->setTextFormat(Qt::PlainText);
    d->resourceError->setWordWrap(true);
    d->resourceError->hide();
    fileLayout->addWidget(d->resourceError);
    d->files = new QTreeWidget(d->filePage);
    d->files->setObjectName("multiDocumentFiles");
    d->files->setHeaderLabels({tr("File"), tr("Type"), tr("Role"), tr("Bytes"), tr("Modified")});
    d->files->setRootIsDecorated(false);
    d->files->setSelectionMode(QAbstractItemView::SingleSelection);
    d->files->setSelectionBehavior(QAbstractItemView::SelectRows);
    d->files->setEditTriggers(QAbstractItemView::NoEditTriggers);
    d->files->setContextMenuPolicy(Qt::CustomContextMenu);
    d->files->header()->setStretchLastSection(false);
    d->files->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int column = 1; column < 5; ++column)
        d->files->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    fileLayout->addWidget(d->files);
    d->filePage->setFocusProxy(d->files);
    auto *hint = new QLabel(
        tr("Double-click a file to edit it. Overall view displays the main document."), d->filePage);
    hint->setObjectName("multiDocumentAvailability");
    hint->setWordWrap(true);
    fileLayout->addWidget(hint);
    d->pages->addWidget(d->filePage);
    layout->addWidget(d->pages);
    setFocusProxy(d->filePage);
    connect(d->pages, &QStackedWidget::currentChanged, this, [this] {
        setFocusProxy(d->pages->currentWidget());
    });

    connect(d->filesAction, &QAction::triggered, this, &MultiDocumentEditor::showFiles);
    connect(
        d->objects,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        &MultiDocumentEditor::openSelected);
    connect(
        d->objects,
        QOverload<int>::of(&QComboBox::activated),
        this,
        &MultiDocumentEditor::openSelected);
    connect(d->files, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *item) {
        if (item) {
            const QSignalBlocker blocker(d->objects);
            d->objects->setCurrentIndex(d->objects->findData(item->data(0, Qt::UserRole)));
        }
        updateActions();
    });
    connect(d->files, &QTreeWidget::itemDoubleClicked, this, &MultiDocumentEditor::openSelected);
    connect(d->files, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        if (auto *item = d->files->itemAt(position))
            d->files->setCurrentItem(item);
        QMenu menu(this);
        menu.addAction(d->openAction);
        menu.addSeparator();
        for (const auto *name : {"multiDocumentNewFileAction", "multiDocumentImportAction"})
            menu.addAction(findChild<QAction *>(name));
        menu.addAction(d->exportAction);
        menu.addAction(d->renameAction);
        menu.addAction(d->replaceAction);
        menu.addAction(d->deleteAction);
        menu.addSeparator();
        menu.addAction(d->mainAction);
        menu.addAction(d->styleAction);
        menu.addSeparator();
        menu.addAction(d->undoAction);
        menu.addAction(d->redoAction);
        menu.exec(d->files->viewport()->mapToGlobal(position));
    });
    connect(
        &d->session,
        &MultiDocumentSession::fileHistoryChanged,
        this,
        &MultiDocumentEditor::refreshContents);
    connect(&d->session, &MultiDocumentSession::storageStateChanged, this, [this] {
        updateFileRows();
        emit documentStateChanged();
    });
    refreshContents();
}

MultiDocumentEditor::~MultiDocumentEditor()
{
    d->destroying = true;
    d->pages->setCurrentWidget(d->filePage);
    qDeleteAll(d->contentViews);
    d->contentViews.clear();
    delete d->overallView;
    d->overallView = nullptr;
    disconnect(&d->session, nullptr, this, nullptr);
    const auto attachments = d->views.values();
    d->views.clear();
    for (auto view : attachments) {
        if (!view)
            continue;
        disconnect(view, nullptr, this, nullptr);
        if (auto *editor = view->editorAdapter())
            editor->cancelPendingWork();
        delete view.data();
    }
    // QObject children can emit while QWidget's base destructor tears down the stack.
    // Disconnect their callbacks before the private state is released.
    for (auto *child : findChildren<QObject *>())
        disconnect(child, nullptr, this, nullptr);
}

MultiDocumentSession &MultiDocumentEditor::documentSession()
{
    return d->session;
}

const MultiDocumentSession &MultiDocumentEditor::documentSession() const
{
    return d->session;
}

bool MultiDocumentEditor::load(const QString &path, QString &error)
{
    QScopedValueRollback<bool> guard(d->loading, true);
    if (!d->session.load(path, d->store, error))
        return false;
    clearNavigation();
    d->pendingDisplayPages.clear();
    d->pendingActiveDisplay.reset();
    ++d->displayRestoreGeneration;
    if (d->overallView)
        d->overallView->reset();
    d->resourceError->hide();
    showFiles();
    if (const auto saved = d->localStateStorage ? DisplayStateStore::load(
                                                      d->session.filePath(),
                                                      d->session.manifest().documentId,
                                                      *d->localStateStorage)
                                                : std::nullopt) {
        d->pendingDisplayPages = saved->pages;
        if (saved->active >= 0)
            d->pendingActiveDisplay = saved->pages.at(saved->active);
    }
    if (isVisible())
        restoreSavedDisplayState();
    return true;
}

bool MultiDocumentEditor::save(const QString &path, QString &error)
{
    if (!d->session.save(path, d->store, error))
        return false;
    saveDisplayState();
    return true;
}

QString MultiDocumentEditor::selectedObjectId() const
{
    return d->objects->currentData().toString();
}

QPlainTextEdit *MultiDocumentEditor::activeEditor() const
{
    if (d->destroying || d->pages->currentWidget() == d->filePage)
        return nullptr;
    for (auto view : d->views) {
        const auto source = view ? view->content() : nullptr;
        if (source && source->isActive() && view->widget() == d->pages->currentWidget())
            return view->textEditor();
    }
    return nullptr;
}

QList<QPlainTextEdit *> MultiDocumentEditor::textEditors() const
{
    QList<QPlainTextEdit *> result;
    if (!d->destroying) {
        for (auto view : d->views) {
            if (view && view->textEditor())
                result.append(view->textEditor());
        }
    }
    return result;
}

SourceEditorAdapter *MultiDocumentEditor::editorAdapter(QWidget *page) const
{
    for (auto view : d->views) {
        if (view && view->widget() == page)
            return view->editorAdapter();
    }
    return nullptr;
}

SourceEditorAdapter *MultiDocumentEditor::activeEditorAdapter() const
{
    return activeEditor() ? editorAdapter(d->pages->currentWidget()) : nullptr;
}

QList<SourceEditorAdapter *> MultiDocumentEditor::editorAdapters() const
{
    QList<SourceEditorAdapter *> result;
    if (!d->destroying) {
        for (auto view : d->views) {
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
    d->viewingObject = false;
    d->pages->setCurrentWidget(d->filePage);
    d->filesAction->setChecked(true);
    updateActions();
    emit activeEditorChanged();
}

OverallView *MultiDocumentEditor::ensureOverallView()
{
    if (!d->overallView) {
        d->overallView = new OverallView(d->session, d->renderer, d->pages, {}, d->viewFont);
        d->pages->addWidget(d->overallView);
        connectView(*d->overallView);
    }
    return d->overallView;
}

void MultiDocumentEditor::showOverallView()
{
    advanceDisplayTarget();
    rememberPosition();
    auto *view = ensureOverallView();
    d->viewingObject = false;
    const bool alreadyVisible = view->isVisible();
    d->pages->setCurrentWidget(view);
    d->filesAction->setChecked(false);
    if (alreadyVisible)
        view->ensureCurrent();
    restorePendingPage(*view, DisplayKind::Overall, d->session.manifest().mainObjectId);
    if (view->hasSuccessfulBuild()) {
        const QSignalBlocker blocker(d->objects);
        d->objects->setCurrentIndex(d->objects->findData(view->displayedObjectId()));
        selectObject(view->displayedObjectId());
    }
    updateActions();
    emit activeEditorChanged();
    view->setFocus();
    if (view->hasSuccessfulBuild()) {
        if (d->navigationIndex >= 0 && displays(d->navigationHistory[d->navigationIndex].target))
            rememberPosition();
        else
            recordVisit(targetFor(*view));
    }
}

void MultiDocumentEditor::refreshOverallView()
{
    if (auto *view = qobject_cast<OverallView *>(d->pages->currentWidget()))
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
    const auto content = d->session.objectSession(id);
    if (!content) {
        error = tr("The selected object no longer exists.");
        return false;
    }
    const auto manifest = d->session.manifest();
    ObjectMetadata metadata;
    for (const auto &entry : manifest.objects) {
        if (entry.id == id)
            metadata = entry;
    }
    d->resourceError->hide();
    if (metadata.type == ObjectType::Audio || metadata.type == ObjectType::Binary) {
        d->viewingObject = false;
        {
            const QSignalBlocker blocker(d->objects);
            d->objects->setCurrentIndex(d->objects->findData(id));
        }
        selectObject(id);
        d->pages->setCurrentWidget(d->filePage);
        d->filesAction->setChecked(true);
        updateActions();
        emit activeEditorChanged();
        d->files->setFocus();
        return true;
    }
    const auto failed = [this, &metadata, &error, &id, preserveOnError] {
        error = metadata.path + QStringLiteral(": ") + error;
        if (preserveOnError)
            return false;
        d->openedObjectId = id;
        d->viewingObject = true;
        {
            const QSignalBlocker blocker(d->objects);
            d->objects->setCurrentIndex(d->objects->findData(id));
        }
        selectObject(id);
        d->pages->setCurrentWidget(d->filePage);
        d->filesAction->setChecked(true);
        updateActions();
        emit activeEditorChanged();
        d->resourceError->setText(error);
        d->resourceError->show();
        return false;
    };
    auto view = d->views.value(content.get());
    if (!view) {
        QWidget *page;
        std::unique_ptr<SourceEditorAdapter> editor;
        if (isTextObject(metadata.type)) {
            editor = d->editorFactory->create(content, metadata, d->pages, error);
            if (!editor)
                return failed();
            page = editor->editor();
            page->setProperty("multiDocumentObjectId", id);
        } else {
            page = imagePage(metadata, content, error);
            if (!page)
                return failed();
        }
        d->pages->addWidget(page);
        auto *createdEditor = editor.get();
        view = new ObjectView(content, *page, std::move(editor));
        d->views.insert(content.get(), view);
        connect(view, &QObject::destroyed, this, [this, key = content.get()] {
            d->views.remove(key);
        });
        connect(view, &ObjectView::invalidated, this, [this, view] {
            if (view && d->pages->currentWidget() == view->widget()) {
                d->pages->setCurrentWidget(d->filePage);
                d->filesAction->setChecked(true);
                emit activeEditorChanged();
            }
        });
        if (createdEditor)
            emit editorCreated(createdEditor);
    }
    view->activate();
    if (auto *image = qobject_cast<ImageView *>(view->widget()))
        image->setPath(metadata.path);
    d->openedObjectId = id;
    d->viewingObject = true;
    {
        const QSignalBlocker blocker(d->objects);
        d->objects->setCurrentIndex(d->objects->findData(id));
    }
    selectObject(id);
    d->pages->setCurrentWidget(view->widget());
    d->filesAction->setChecked(false);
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
    return new ImageView(decoded, metadata.path, d->pages);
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
    d->resourceError->hide();
    const auto selected = selectedObjectId();
    const auto manifest = d->session.manifest();
    {
        const QSignalBlocker objectBlocker(d->objects);
        const QSignalBlocker fileBlocker(d->files);
        d->objects->clear();
        d->files->clear();
        d->rows.clear();
        QString mainPath;
        for (const auto &metadata : manifest.objects) {
            const auto icon = objectIcon(metadata.type);
            d->objects->addItem(icon, metadata.path, metadata.id);
            QString role;
            if (metadata.id == manifest.mainObjectId) {
                role = tr("Main document");
                mainPath = metadata.path;
            } else if (metadata.id == manifest.styleSheetObjectId)
                role = tr("Stylesheet");
            auto *item = new QTreeWidgetItem(
                d->files, {metadata.path, objectTypeName(metadata.type), role, {}, {}});
            item->setData(0, Qt::UserRole, metadata.id);
            item->setIcon(0, icon);
            item->setToolTip(0, metadata.path);
            item->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
            d->rows.insert(metadata.id, item);
        }
        d->objects->setEnabled(!manifest.objects.isEmpty());
        int index = d->objects->findData(selected);
        if (index < 0)
            index = d->objects->findData(manifest.mainObjectId);
        if (index < 0 && d->objects->count() > 0)
            index = 0;
        d->objects->setCurrentIndex(index);
        selectObject(selectedObjectId());
        d->summary->setText(
            mainPath.isEmpty()
                ? tr("%1 objects — no main document selected").arg(manifest.objects.size())
                : tr("%1 objects — main document: %2").arg(manifest.objects.size()).arg(mainPath));
    }
    updateFileRows();
    if (d->viewingObject && !d->loading && d->session.objectSession(d->openedObjectId)) {
        QString error;
        if (!openObject(d->openedObjectId, error))
            emit diagnostic(error);
    }
    emit activeEditorChanged();
}

void MultiDocumentEditor::updateFileRows()
{
    for (auto it = d->rows.constBegin(); it != d->rows.constEnd(); ++it) {
        const auto content = d->session.objectSession(it.key());
        if (!content)
            continue;
        it.value()->setText(3, QString::number(content->data().size()));
        it.value()
            ->setText(4, d->session.isObjectModified(it.key()) ? QStringLiteral("*") : QString());
    }
    updateActions();
}

void MultiDocumentEditor::selectObject(const QString &id)
{
    const QSignalBlocker blocker(d->files);
    if (auto *item = d->rows.value(id)) {
        d->files->setCurrentItem(item);
        d->files->scrollToItem(item);
    }
}

} // namespace multidocument
