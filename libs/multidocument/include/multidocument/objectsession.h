#pragma once

#include "documentobject.h"
#include "multidocument/sessions_export.h"
#include <memory>
#include <QObject>
#include <QTextDocument>

namespace multidocument {

class MULTIDOCUMENT_SESSIONS_EXPORT MultiDocumentSession;

// A content incarnation. File undo retains this object and its QTextDocument.
// Metadata (notably the path) belongs to MultiDocumentSession instead.
class MULTIDOCUMENT_SESSIONS_EXPORT ObjectSession : public QObject
{
    Q_OBJECT

public:
    ObjectSession(ObjectType type, const QByteArray &data);

    ~ObjectSession() override;

    const QByteArray &data() const;

    // Creates a plain source document once; never interprets HTML or executes text.
    // Invalid UTF-8 remains exportable as bytes but cannot be opened as text.
    QTextDocument *textDocument(QString &error);

    bool usesCrlf() const;

    bool isActive() const;

    quint64 generation() const;

    bool acceptsResult(quint64 submittedGeneration) const;

signals:
    void contentsChanged();

    // Connect editor job cancellation here. Reactivation never restores a token.
    void invalidated();

private:
    friend class MultiDocumentSession;

    void activate();

    void deactivate();

    void markSaved(const QByteArray &savedData);

    ObjectType type;
    QByteArray originalData;
    QString initialText;
    std::unique_ptr<QTextDocument> document;
    mutable QByteArray cachedData;
    mutable bool cacheValid = true;
    bool crlf = false;
    bool active = false;
    quint64 currentGeneration = 0;
};

MULTIDOCUMENT_SESSIONS_EXPORT bool isTextObject(ObjectType type);

} // namespace multidocument
