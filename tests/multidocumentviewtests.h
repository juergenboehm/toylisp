#pragma once

#include "evaluators/evaluator.h"
#include "multidocument/multidocumentsession.h"
#include <QColor>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

class Editor;
class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
#include "multidocument/overallview.h"
using multidocument::OverallView;
class QTextBrowser;

class ViewDelayedEvaluator : public Evaluator
{
public:
    EvaluationJob *startEvaluation(const QString &input, QObject *parent) override;

    QList<QPointer<EvaluationJob>> jobs;
};

class MultiDocumentViewTests : public QObject
{
    Q_OBJECT

private:
    static MultiDocumentEditor *newDocument(MainWindow &window);

    static OverallView *view(MultiDocumentEditor &editor);

    static void setText(QTextDocument &document, const QString &text);

    static QTextDocument *source(MultiDocumentEditor &editor, const QString &id);

    static QString addObject(
        MultiDocumentEditor &editor,
        const QString &path,
        multidocument::ObjectType type,
        const QByteArray &data);

    static QByteArray snapshot(MultiDocumentEditor &editor);

    static QByteArray png(const QColor &color);

    static QImage image(QTextBrowser &browser);

    QTemporaryDir settingsDirectory;

private slots:
    void initTestCase();

    void init();

    void lazyReuseAndSourcePreservation();

    void injectedRenderer();

    void visibleChangesAreCoalesced();

    void hiddenChangesWait_data();

    void hiddenChangesWait();

    void errorAndRepair_data();

    void errorAndRepair();

    void cssAndFileUndo();

    void resourcesAndCandidateIsolation();

    void obsoleteCandidates_data();

    void obsoleteCandidates();

    void lateEditorResult_data();

    void lateEditorResult();

    void readingPositionAndFocus();

    void mainSelectionAndReload();

    void screenshots();
};
