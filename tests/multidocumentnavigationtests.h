#pragma once

#include "evaluators/evaluator.h"
#include "multidocument/documentobject.h"
#include <QTemporaryDir>
#include <QtTest>

class MainWindow;
#include "multidocument/multidocumenteditor.h"
using multidocument::MultiDocumentEditor;
#include "multidocument/overallview.h"
using multidocument::OverallView;

struct NavigationFixture
{
    QString main;
    QString chapter;
    QString next;
    QString image;
    QString audio;
    QString binary;
    QString css;
};

class NavigationCountingEvaluator : public Evaluator
{
public:
    Evaluation evaluate(const QString &input) override;

    int calls = 0;
};

class MultiDocumentNavigationTests : public QObject
{
    Q_OBJECT

private:
    static MultiDocumentEditor *newDocument(MainWindow &window);

    static QString addObject(
        MultiDocumentEditor &editor,
        const QString &path,
        multidocument::ObjectType type,
        const QByteArray &data);

    static NavigationFixture populate(MultiDocumentEditor &editor);

    static void setText(MultiDocumentEditor &editor, const QString &id, const QString &text);

    static OverallView *rich(MultiDocumentEditor &editor);

    static QUrl link(OverallView &view, const QString &text);

    static void click(MultiDocumentEditor &editor, const QString &text);

    static QByteArray png();

    static QString paragraphs(int count);

    static QByteArray snapshot(MultiDocumentEditor &editor);

    QTemporaryDir settingsDirectory;

private slots:
    void initTestCase();

    void init();

    void mouseNavigationAndEditing();

    void anchorsAndReadingPositions();

    void independentHistoriesAndBranch();

    void includedOrigins_data();

    void includedOrigins();

    void resourceLinks_data();

    void resourceLinks();

    void externalLinks_data();

    void externalLinks();

    void externalFailureAndUnknownLinks();

    void unavailableHistory_data();

    void unavailableHistory();

    void staleLinkCannotRetarget();

    void failedTargetPreservesCurrent();

    void refreshAndSubeditors();

    void mainMarkerAndHome();

    void navigationDoesNotRunJobs();

    void loadResetsHistory();

    void screenshotsAndOverflow();
};
