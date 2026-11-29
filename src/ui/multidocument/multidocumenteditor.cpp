#include "multidocumenteditor.h"

#include <QAction>
#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyle>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace multidocument;

MultiDocumentEditor::MultiDocumentEditor(QWidget *parent, const ArchiveStore &store)
    : QWidget(parent)
    , store(store)
{
    setObjectName("multiDocumentEditor");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto *toolbar = new QToolBar(tr("MultiDocument"), this);
    toolbar->setObjectName("multiDocumentToolbar");
    toolbar->setMovable(false);
    toolbar->setFloatable(false);
    toolbar->setIconSize(QSize(16, 16));
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *showFiles = toolbar->addAction(style()->standardIcon(QStyle::SP_DirIcon), tr("Files"));
    showFiles->setObjectName("multiDocumentFilesAction");
    showFiles->setCheckable(true);
    showFiles->setChecked(true);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(tr(" Objects: "), toolbar));
    objects = new QComboBox(toolbar);
    objects->setObjectName("multiDocumentObjectSelector");
    objects->setAccessibleName(tr("Document objects"));
    objects->setMinimumContentsLength(16);
    objects->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    toolbar->addWidget(objects);
    toolbar->addSeparator();
    auto *overall = toolbar->addAction(tr("Overall view"));
    overall->setObjectName("multiDocumentOverallViewAction");
    overall->setToolTip(tr("The overall view is not available yet."));
    overall->setEnabled(false);
    layout->addWidget(toolbar);

    pages = new QStackedWidget(this);
    pages->setObjectName("multiDocumentPages");
    auto *filePage = new QWidget(pages);
    auto *fileLayout = new QVBoxLayout(filePage);
    summary = new QLabel(filePage);
    summary->setObjectName("multiDocumentSummary");
    summary->setTextFormat(Qt::PlainText);
    summary->setWordWrap(true);
    fileLayout->addWidget(summary);
    files = new QTreeWidget(filePage);
    files->setObjectName("multiDocumentFiles");
    files->setHeaderLabels({tr("File"), tr("Type"), tr("Role"), tr("Bytes")});
    files->setRootIsDecorated(false);
    files->setSelectionMode(QAbstractItemView::SingleSelection);
    files->setSelectionBehavior(QAbstractItemView::SelectRows);
    files->setEditTriggers(QAbstractItemView::NoEditTriggers);
    files->header()->setStretchLastSection(false);
    files->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int column = 1; column < 4; ++column)
        files->header()->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    fileLayout->addWidget(files);
    auto *hint = new QLabel(
        tr("Individual file editing and the overall view are not available yet."), filePage);
    hint->setObjectName("multiDocumentAvailability");
    hint->setTextFormat(Qt::PlainText);
    hint->setWordWrap(true);
    fileLayout->addWidget(hint);
    pages->addWidget(filePage);
    layout->addWidget(pages);

    connect(showFiles, &QAction::triggered, this, [this, showFiles] {
        pages->setCurrentIndex(0);
        showFiles->setChecked(true);
    });
    connect(objects, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        selectObject(objects->currentData().toString());
    });
    connect(files, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *item) {
        if (!item)
            return;
        const QSignalBlocker blocker(objects);
        objects->setCurrentIndex(objects->findData(item->data(0, Qt::UserRole)));
    });
    connect(
        &session,
        &MultiDocumentSession::contentsChanged,
        this,
        &MultiDocumentEditor::refreshContents);
    connect(
        &session,
        &MultiDocumentSession::storageStateChanged,
        this,
        &MultiDocumentEditor::documentStateChanged);
    refreshContents();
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
    return session.load(path, store, error);
}

bool MultiDocumentEditor::save(const QString &path, QString &error)
{
    return session.save(path, store, error);
}

void MultiDocumentEditor::refreshContents()
{
    const auto selected = objects->currentData().toString();
    const auto manifest = session.manifest();
    const QSignalBlocker objectBlocker(objects);
    const QSignalBlocker fileBlocker(files);
    objects->clear();
    files->clear();
    QString mainPath;
    for (const auto &metadata : manifest.objects) {
        const auto type = objectTypeName(metadata.type);
        objects->addItem(metadata.path, metadata.id);
        QString role;
        if (metadata.id == manifest.mainObjectId) {
            role = tr("Main document");
            mainPath = metadata.path;
        } else if (metadata.id == manifest.styleSheetObjectId) {
            role = tr("Stylesheet");
        }
        auto *item = new QTreeWidgetItem(
            files,
            {metadata.path,
             type,
             role,
             QString::number(session.objectSession(metadata.id)->data().size())});
        item->setData(0, Qt::UserRole, metadata.id);
        item->setTextAlignment(3, Qt::AlignRight | Qt::AlignVCenter);
    }
    objects->setEnabled(!manifest.objects.isEmpty());
    int index = objects->findData(selected);
    if (index < 0)
        index = objects->findData(manifest.mainObjectId);
    if (index < 0 && objects->count() > 0)
        index = 0;
    objects->setCurrentIndex(index);
    selectObject(objects->currentData().toString());
    summary->setText(
        mainPath.isEmpty()
            ? tr("%1 objects — no main document selected").arg(manifest.objects.size())
            : tr("%1 objects — main document: %2").arg(manifest.objects.size()).arg(mainPath));
}

void MultiDocumentEditor::selectObject(const QString &id)
{
    const QSignalBlocker blocker(files);
    for (int row = 0; row < files->topLevelItemCount(); ++row) {
        auto *item = files->topLevelItem(row);
        if (item->data(0, Qt::UserRole).toString() == id) {
            files->setCurrentItem(item);
            files->scrollToItem(item);
            return;
        }
    }
}
