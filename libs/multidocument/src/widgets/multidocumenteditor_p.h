#pragma once

#include "displaystate_p.h"
#include "multidocument/imageview.h"
#include "multidocument/multidocumenteditor.h"
#include "multidocument/overallview.h"
#include "objectview_p.h"
#include <QHash>
#include <QPointer>

class QAction;
class QComboBox;
class QLabel;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;

namespace multidocument::detail {

struct MultiDocumentEditorPrivate
{
    explicit MultiDocumentEditorPrivate(const MultiDocumentEditorOptions &options);

    multidocument::ArchiveStore store;
    multidocument::MultiDocumentSession session;
    std::shared_ptr<const multidocument::SourceEditorFactory> editorFactory;
    std::shared_ptr<const multidocument::render::Renderer> renderer;
    QHash<multidocument::ObjectSession *, QPointer<ObjectView>> views;
    QHash<QString, QTreeWidgetItem *> rows;
    QComboBox *objects;
    QTreeWidget *files;
    QStackedWidget *pages;
    QWidget *filePage;
    QLabel *summary;
    QLabel *resourceError;
    OverallView *overallView = nullptr;
    QHash<QString, OverallView *> contentViews;
    QVector<NavigationEntry> navigationHistory;
    int navigationIndex = -1;
    ExternalUrlOpener externalUrlOpener;
    QVector<DisplayPageState> pendingDisplayPages;
    std::optional<DisplayPageState> pendingActiveDisplay;
    quint64 displayRestoreGeneration = 0;
    bool restoringDisplay = false;
    QAction *overallAction;
    QAction *homeAction;
    QAction *editViewAction;
    QAction *filesAction;
    QAction *openAction;
    QAction *exportAction;
    QAction *renameAction;
    QAction *deleteAction;
    QAction *replaceAction;
    QAction *mainAction;
    QAction *styleAction;
    QAction *undoAction;
    QAction *redoAction;
    QString openedObjectId;
    bool viewingObject = false;
    bool loading = false;
    bool destroying = false;
    std::shared_ptr<LocalStateStorage> localStateStorage;
    std::optional<QFont> viewFont;
};

} // namespace multidocument::detail
