#pragma once

#include "archivestore.h"
#include "localstatestorage.h"
#include "renderer.h"
#include "sourceeditorfactory.h"
#include <functional>
#include <optional>
#include <QFont>

namespace multidocument {

struct MULTIDOCUMENT_WIDGETS_EXPORT MultiDocumentEditorOptions
{
    ArchiveStore archiveStore = ArchiveStore();
    MultiDocument initialDocument;
    std::shared_ptr<const render::Renderer> renderer;
    std::shared_ptr<const SourceEditorFactory> editorFactory;
    std::shared_ptr<LocalStateStorage> localStateStorage;
    std::optional<QFont> viewFont;
};

using ExternalUrlOpener = std::function<bool(const QUrl &)>;

} // namespace multidocument
