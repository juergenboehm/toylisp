#pragma once

#include "multidocument/widgets_export.h"
#include <memory>
#include <QSettings>

namespace multidocument {

// Host-selected local metadata storage. Never stores archive/source bytes.
class MULTIDOCUMENT_WIDGETS_EXPORT LocalStateStorage
{
public:
    virtual ~LocalStateStorage();

    virtual QByteArray load(const QString &key) const = 0;

    virtual bool save(const QString &key, const QByteArray &data, QString &error) = 0;
};

class MULTIDOCUMENT_WIDGETS_EXPORT SettingsStateStorage final : public LocalStateStorage
{
public:
    SettingsStateStorage(QString organization, QString application);

    SettingsStateStorage(QString fileName, QSettings::Format format);

    QByteArray load(const QString &key) const override;

    bool save(const QString &key, const QByteArray &data, QString &error) override;

private:
    std::unique_ptr<QSettings> settings() const;

    QString organization;
    QString application;
    QString fileName;
    QSettings::Format format = QSettings::NativeFormat;
    bool fileBased = false;
};

} // namespace multidocument
