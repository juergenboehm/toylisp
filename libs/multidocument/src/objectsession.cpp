#include "multidocument/objectsession.h"

#include <QTextCodec>

namespace multidocument {

bool isTextObject(ObjectType type)
{
    return type == ObjectType::Text || type == ObjectType::Html || type == ObjectType::Css;
}

ObjectSession::ObjectSession(ObjectType type, const QByteArray &data)
    : type(type)
    , originalData(data)
    , cachedData(data)
    , crlf(data.contains("\r\n"))
{}

ObjectSession::~ObjectSession()
{
    // Optional QObject view attachments must release their widgets before the
    // uniquely owned source document is destroyed.
    qDeleteAll(children());
}

const QByteArray &ObjectSession::data() const
{
    if (!cacheValid) {
        auto text = document->toPlainText();
        if (text == initialText) {
            cachedData = originalData;
        } else {
            if (crlf)
                text.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
            cachedData = text.toUtf8();
        }
        cacheValid = true;
    }

    return cachedData;
}

QTextDocument *ObjectSession::textDocument(QString &error)
{
    error.clear();
    if (!isTextObject(type)) {
        error = QStringLiteral("This object has no text editor.");
        return nullptr;
    }
    if (document)
        return document.get();

    QTextCodec::ConverterState state;
    auto text = QTextCodec::codecForName("UTF-8")
                    ->toUnicode(originalData.constData(), originalData.size(), &state);
    if (state.invalidChars || state.remainingChars) {
        error = QStringLiteral("The object is not valid UTF-8.");
        return nullptr;
    }
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    document = std::make_unique<QTextDocument>();
    document->setPlainText(text);
    document->setModified(false);
    initialText = document->toPlainText();
    connect(document.get(), &QTextDocument::contentsChanged, this, [this] {
        cacheValid = false;
        emit contentsChanged();
    });
    return document.get();
}

bool ObjectSession::usesCrlf() const
{
    return crlf;
}

bool ObjectSession::isActive() const
{
    return active;
}

quint64 ObjectSession::generation() const
{
    return currentGeneration;
}

bool ObjectSession::acceptsResult(quint64 submittedGeneration) const
{
    return active && submittedGeneration == currentGeneration;
}

void ObjectSession::activate()
{
    active = true;
}

void ObjectSession::deactivate()
{
    active = false;
    ++currentGeneration;
    emit invalidated();
}

void ObjectSession::markSaved(const QByteArray &savedData)
{
    if (document && data() == savedData)
        document->setModified(false);
}

} // namespace multidocument
