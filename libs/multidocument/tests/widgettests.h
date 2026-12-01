#pragma once

#include "multidocument/multidocumenteditor.h"
#include <QHash>
#include <QTemporaryDir>
#include <QTest>

class MemoryStateStorage final : public multidocument::LocalStateStorage
{
public:
    QByteArray load(const QString &key) const override;

    bool save(const QString &key, const QByteArray &data, QString &error) override;

    QHash<QString, QByteArray> values;
    bool fail = false;
};

class WidgetTests : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDirectory;

    static multidocument::MultiDocument fixture();

private slots:
    void initTestCase();

    void neutralEditorAndResources();

    void viewsAndNavigation();

    void lastGoodBuildAndRepair();

    void localStorageRestore();

    void storageFailureIsNotArchiveFailure();

    void fileSettingsStorage();
};
