#pragma once

#include "evaluators/evaluator.h"
#include <memory>
#include <QPlainTextEdit>
#include <QPointer>
#include <QTextCursor>

class PythonMacroJob;
class PythonMacroService;
class BracketHighlighter;

namespace multidocument {
class ObjectSession;
}

class Editor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit Editor(EvaluatorRegistry &registry, QWidget *parent = nullptr);

    Editor(
        EvaluatorRegistry &registry,
        QTextDocument &sourceDocument,
        const std::shared_ptr<multidocument::ObjectSession> &source,
        QWidget *parent = nullptr);

    ~Editor() override;

    QString filePath;
    bool crlf = false;

    bool load(const QString &path, QString &error);

    bool save(const QString &path, QString &error);

    void resetTextSize();

    void setTextPointSize(qreal pointSize);

    void cancelEvaluations();

    int activeEvaluationCount() const;

    void runMacro(PythonMacroService &service, const QString &path);

    void cancelMacro();

    bool macroIsRunning() const;

signals:
    void diagnostic(const QString &message);

    void evaluationActivityChanged();

    void macroActivityChanged();

protected:
    void keyPressEvent(QKeyEvent *event) override;

    void wheelEvent(QWheelEvent *event) override;

private:
    Editor(
        EvaluatorRegistry &registry,
        QWidget *parent,
        QTextDocument *sourceDocument,
        const std::shared_ptr<multidocument::ObjectSession> &source);

    quint64 workGeneration() const;

    bool acceptsWork(quint64 generation) const;

    EvaluatorRegistry &registry;
    std::weak_ptr<multidocument::ObjectSession> sourceSession;
    bool objectBound = false;
    QPointer<BracketHighlighter> bracketHighlighter;

    struct PendingEvaluation
    {
        QPointer<EvaluationJob> job;
        QTextCursor marker;
        QString input;
        QString evaluator;
        QString markerText;
        QString output;
        bool macroEvaluation = false;
        quint64 generation = 0;
    };

    QList<std::shared_ptr<PendingEvaluation>> pendingEvaluations;

    struct PendingMacro
    {
        QPointer<PythonMacroJob> job;
        int start;
        int end;
        QString input;
        quint64 generation = 0;
    };

    std::unique_ptr<PendingMacro> pendingMacro;
    bool bracketHighlightPending = false;
    bool evaluationOutputChanging = false;

    bool evaluationIsCurrent(const PendingEvaluation &pending) const;

    void discardChangedEvaluations();

    void completeEvaluation(const std::shared_ptr<PendingEvaluation> &pending, bool immediate);

    void trackMacroSelection(int position, int removed, int added);

    void completeMacro(PythonMacroJob *job, const QString &text, const QString &error);

    void scheduleBracketHighlight();

    void highlightBrackets();
};
