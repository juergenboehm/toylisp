#pragma once

#include "multidocument/sourceeditorfactory.h"
#include <QTest>

enum class EditorFixtureMode {
    Valid,
    Empty,
    Error,
    WrongDocument,
    WrongContent,
    WrongParent,
    Parented
};

struct EditorFactoryProbe
{
    int builds = 0;
    int cancellations = 0;
    QPointer<QPlainTextEdit> widget;
};

class ProbeEditorAdapter final : public multidocument::SourceEditorAdapter
{
public:
    ProbeEditorAdapter(
        QPlainTextEdit &editor,
        const std::shared_ptr<multidocument::ObjectSession> &content,
        std::shared_ptr<EditorFactoryProbe> probe);

    void cancelPendingWork() override;

private:
    std::shared_ptr<EditorFactoryProbe> probe;
};

class ProbeEditorFactory final : public multidocument::SourceEditorFactory
{
public:
    EditorFixtureMode mode = EditorFixtureMode::Valid;
    std::shared_ptr<EditorFactoryProbe> probe = std::make_shared<EditorFactoryProbe>();

protected:
    std::unique_ptr<multidocument::SourceEditorAdapter> build(
        const multidocument::SourceEditorRequest &request, QString &error) const override;
};

class EditorFactoryTests : public QObject
{
    Q_OBJECT

private slots:
    void sharedDocument_data();

    void sharedDocument();

    void invalidFactory_data();

    void invalidFactory();

    void invalidInputs();

    void invalidationAndUndo();

    void widgetOwnership();
};
