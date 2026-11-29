#pragma once

#include "multidocument/multidocumentsession.h"
#include <QWidget>

class QComboBox;
class QLabel;
class QStackedWidget;
class QTreeWidget;

class MultiDocumentEditor : public QWidget
{
    Q_OBJECT

public:
    explicit MultiDocumentEditor(
        QWidget *parent = nullptr,
        const multidocument::ArchiveStore &store = multidocument::ArchiveStore());

    multidocument::MultiDocumentSession &documentSession();

    const multidocument::MultiDocumentSession &documentSession() const;

    bool load(const QString &path, QString &error);

    bool save(const QString &path, QString &error);

signals:
    void documentStateChanged();

private:
    void refreshContents();

    void selectObject(const QString &id);

    multidocument::ArchiveStore store;
    multidocument::MultiDocumentSession session;
    QComboBox *objects;
    QTreeWidget *files;
    QStackedWidget *pages;
    QLabel *summary;
};
