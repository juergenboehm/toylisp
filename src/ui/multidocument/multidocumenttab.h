#pragma once

#include "ui/documenttab.h"

#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;

class MultiDocumentTab : public DocumentTab
{
    Q_OBJECT

public:
    MultiDocumentTab(MultiDocumentEditor &editor, const QString &untitledName);

    QString documentPath() const override;

    QString displayName() const override;

    bool isModified() const override;

    bool load(const QString &path, QString &error) override;

    bool save(const QString &path, QString &error) override;

    QString saveDialogTitle() const override;

    QString fileDialogFilter() const override;

    QString defaultSuffix() const override;

    Editor *activeEditor() const override;

    QList<Editor *> textEditors() const override;

    bool canNavigateBack() const override;

    bool canNavigateForward() const override;

    void navigateBack() override;

    void navigateForward() override;

    void saveDisplayState() override;

protected:
    QString editorDiagnostic(Editor &editor, const QString &message) const override;

private:
    QPointer<MultiDocumentEditor> editor;
    QString untitledName;
};
