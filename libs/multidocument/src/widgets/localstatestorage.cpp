#include "multidocument/localstatestorage.h"

namespace multidocument {

LocalStateStorage::~LocalStateStorage() = default;

SettingsStateStorage::SettingsStateStorage(QString organization, QString application)
    : organization(std::move(organization))
    , application(std::move(application))
{}

SettingsStateStorage::SettingsStateStorage(QString fileName, QSettings::Format format)
    : fileName(std::move(fileName))
    , format(format)
    , fileBased(true)
{}

std::unique_ptr<QSettings> SettingsStateStorage::settings() const
{
    return fileBased ? std::make_unique<QSettings>(fileName, format)
                     : std::make_unique<QSettings>(organization, application);
}

QByteArray SettingsStateStorage::load(const QString &key) const
{
    return settings()->value(key).toByteArray();
}

bool SettingsStateStorage::save(const QString &key, const QByteArray &data, QString &error)
{
    error.clear();
    auto store = settings();
    store->setValue(key, data);
    store->sync();
    if (store->status() != QSettings::NoError) {
        error = "Cannot save local display settings.";
        return false;
    }
    return true;
}

} // namespace multidocument
