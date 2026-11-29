#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QWidget>

class Editor;

// QObject adapter owned by its outer tab widget. MainWindow owns that widget
// after registration. A tab may expose no active editor and still have jobs.
class DocumentTab : public QObject
{
    Q_OBJECT

public:
    ~DocumentTab() override;

    QWidget *widget() const;

    virtual QString documentPath() const = 0;

    virtual QString displayName() const = 0;

    virtual bool isModified() const = 0;

    virtual bool load(const QString &path, QString &error) = 0;

    virtual bool save(const QString &path, QString &error) = 0;

    virtual QString saveDialogTitle() const;

    virtual QString fileDialogFilter() const;

    virtual QString defaultSuffix() const;

    virtual Editor *activeEditor() const = 0;

    // Include hidden editors. Each live editor must appear exactly once.
    virtual QList<Editor *> textEditors() const = 0;

    virtual bool canNavigateBack() const;

    virtual bool canNavigateForward() const;

    virtual void navigateBack();

    virtual void navigateForward();

    virtual void saveDisplayState();

    int activeEvaluationCount() const;

    int activeMacroCount() const;

    void cancelPendingWork();

    void cancelMacros();

signals:
    void documentStateChanged();

    void activeEditorChanged();

    void textActionsChanged();

    void activityChanged();

    void diagnostic(const QString &message);

    void navigationChanged();

protected:
    explicit DocumentTab(QWidget &widget);

    // Call once for every editor, including editors added after registration.
    // Document state is supplied separately by the concrete tab's data owner.
    void observeEditor(Editor &editor);

    virtual QString editorDiagnostic(Editor &editor, const QString &message) const;

private:
    QPointer<QWidget> tabWidget;
    QSet<Editor *> observedEditors;
};
