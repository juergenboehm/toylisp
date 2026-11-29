#pragma once

#include "documenttab.h"

class TextDocumentTab : public DocumentTab
{
    Q_OBJECT

public:
    TextDocumentTab(Editor &editor, const QString &untitledName);

    QString documentPath() const override;

    QString displayName() const override;

    bool isModified() const override;

    bool load(const QString &path, QString &error) override;

    bool save(const QString &path, QString &error) override;

    QString saveDialogTitle() const override;

    Editor *activeEditor() const override;

    QList<Editor *> textEditors() const override;

private:
    QPointer<Editor> editor;
    QString untitledName;
};
