# MultiDocument

**A whole document project, inside a Qt widget.**

A field notebook may need a main text, a few pages of observations, a sketch and
some shared styling. A teaching workbook may bring together chapters, pictures
and reading notes. These pieces belong together, even when they are best edited
as separate files.

MultiDocument keeps them in an ordinary ZIP archive and provides a Qt Widgets
editor for working with the collection. Texts remain editable sources; linked
pages and a composed overall view make the same material comfortable to read.
The library builds independently of ToyLisp and is designed to fit inside another
Qt application.

![A field notebook in the standard MultiDocument editor, with Back and Forward, linked notes, an SVG river sketch and included observations](docs/images/multidocument-overall.png)

*One view, five source files. The notebook uses the standard editor and renderer,
with an ordinary stylesheet and a self-contained SVG.*

## A document with room for its sources

One text or HTML file is marked as the main document. It can include other texts,
refer to images and link to separate reading pages. A stylesheet belongs to the
same package and can be edited alongside the prose. The overall view refreshes
as its sources change; following a link opens the relevant content, while
Back and Forward retain the route and reading positions.

The local toolbar and file list create, import, rename, replace, delete and export
individual files. Each text has its own undo history. File operations have their
own undo and redo, so restoring a deleted file can also recover its source editor
and text history. Images can be viewed and replaced. Audio and other binary files
can travel with the document and be exported; audio playback is outside the
current feature set.

![The same notebook as a file list, with main.txt marked as the main document, style.css as the stylesheet, and separate observations, notes and SVG files](docs/images/multidocument-files.png)

*The readable page is assembled from an inspectable collection. Inside the ZIP,
these are individual files plus a manifest recording their identities and roles.*

Plain text is already useful input: blank lines separate paragraphs and ordinary
prose wraps naturally. HTML provides headings, links, images and tables through
Qt's rich-text HTML/CSS support. Three small additions connect the pieces:

```html
<h1>Field notebook</h1>

<include href="observations.txt">

<lines>
A line kept as written.
Another line beside it in the source.
</lines>

<markdown>
## Questions for the next visit
- A detail to check
- A thought to follow
</markdown>

<p><a href="notes.html">Reading notes</a></p>
<p><img src="river.svg" width="800" height="220"></p>
```

The document view is built on QTextBrowser and follows Qt's supported HTML/CSS
subset. Views are derived from the package; the original files remain editable
and available for export.

## A small application, one library header

The complete widget needs just one library include. This `main.cpp` embeds it in
a QMainWindow and adds the two navigation actions shown above:

```cpp
#include <QAction>
#include <QApplication>
#include <QMainWindow>
#include <QStyle>
#include <QToolBar>

#include <multidocument/multidocumenteditor.h>

using multidocument::MultiDocumentEditor;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("MultiDocument");

    auto *editor = new MultiDocumentEditor(&window);
    window.setCentralWidget(editor);

    auto *toolbar = window.addToolBar("Navigation");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto *back = toolbar->addAction(
        window.style()->standardIcon(QStyle::SP_ArrowBack), "Back");
    auto *forward = toolbar->addAction(
        window.style()->standardIcon(QStyle::SP_ArrowForward), "Forward");

    QObject::connect(back, &QAction::triggered,
                     editor, &MultiDocumentEditor::navigateBack);
    QObject::connect(forward, &QAction::triggered,
                     editor, &MultiDocumentEditor::navigateForward);

    const auto updateNavigation = [editor, back, forward] {
        back->setEnabled(editor->canNavigateBack());
        forward->setEnabled(editor->canNavigateForward());
    };
    QObject::connect(editor, &MultiDocumentEditor::navigationChanged,
                     &window, updateNavigation);
    updateNavigation();

    window.resize(1080, 840);
    window.show();
    return app.exec();
}
```

The default configuration supplies QPlainTextEdit source editors and the general
HtmlRenderer. The widget owns its editing session and document. Navigation state
comes from the widget, so the buttons follow the whole document's history.

The corresponding `CMakeLists.txt` is equally small:

```cmake
cmake_minimum_required(VERSION 3.16)
project(MultiDocumentDemo LANGUAGES CXX)

find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Widgets)

add_executable(multidocument_demo main.cpp)
target_link_libraries(multidocument_demo PRIVATE MultiDocument::Widgets)
```

The target supplies C++17, include paths and its required component dependencies.
No extra MOC setup is needed in this example because it declares no QObject
subclass of its own.

## Build and take a first look

The requirements are CMake 3.16+, a C++17 compiler, Qt **5.15.13 or later within
Qt5**, QuaZip **1.4+ for Qt5**, and zlib development files. The SVG example and
bundled SVG icons use Qt's SVG image plugin. The library needs no ToyLisp services,
Python, Network module, Sanskrit dependencies or utf8proc. Qt Test is optional.

The library currently lives inside the ToyLisp repository. From its root, a
standalone build and local installation can be made without building ToyLisp:

```bash
git clone https://github.com/juergenboehm/toylisp.git
cd toylisp

cmake -S libs/multidocument -B build/multidocument-library \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PWD/build/multidocument-install" \
  -DMULTIDOCUMENT_BUILD_RENDER=ON \
  -DMULTIDOCUMENT_BUILD_WIDGETS=ON \
  -DMULTIDOCUMENT_BUILD_TESTS=OFF
cmake --build build/multidocument-library --parallel
cmake --install build/multidocument-library
```

The two files above belong in a new `multidocument-demo/` directory at the
repository root. With the dependencies available through the normal search paths:

```bash
cmake -S multidocument-demo -B build/multidocument-demo \
  -DCMAKE_PREFIX_PATH="$PWD/build/multidocument-install"
cmake --build build/multidocument-demo --parallel
./build/multidocument-demo/multidocument_demo
```

For dependencies installed elsewhere, `CMAKE_PREFIX_PATH` accepts a semicolon-
separated list of Qt and QuaZip installation prefixes. The application configure
command also needs the MultiDocument installation prefix. Dependencies are
installed separately; configuration never downloads them automatically. The
[dependency guide](docs/multidocument/dependencies.md) covers less common setups,
and the [library reference](libs/multidocument/README.md) includes shared builds
and component options.

The window initially contains an empty `main.txt` and a neutral `style.css`.
The [five-file Riverside example](docs/examples/multidocument-field-notes/)
provides the material shown in the screenshots:

1. The local **Import files…** action brings in `main.txt`, `observations.txt`,
   `notes.html`, `style.css` and `river.svg` from that directory. **Replace** keeps
   the two existing main-text and stylesheet roles when their names conflict.
2. **Overall view** composes the notebook. The **Reading notes & questions** and
   **Open the sketch** links lead to separate content and image pages; Back and
   Forward retrace the route.
3. A double-click on a file in **Files** opens its source or image. Editing
   `observations.txt` changes the included passage on returning to the overall
   view; editing `style.css` changes its presentation.

The local toolbar manages the files *inside* the document. Whole-archive Open
and Save actions belong to the host application and call the widget's `load()`
and `save()` methods. For example, with the `editor` pointer above:

```cpp
QString error;
if (editor->load("riverside.zip", error))
    editor->showOverallView();

// A host Save action calls:
const bool saved = editor->save("riverside.zip", error);
```

A complete application connects errors to its own message or output area and
asks about unsaved changes before closing. The small example above supplies the
editing and navigation window; adding those application policies is a separate
step. Local restoration of cursor positions, zoom and active pages is available
through an explicitly selected settings store.

## The same core, different applications

A normal QPlainTextEdit is enough for the standard editor. An application can
supply its own editor factory for syntax highlighting, completion or domain tools,
and its own renderer or source extensions for richer derived views. Initial
content, fonts and local settings storage are also selected through options.

ToyLisp uses these extension points for its macro-aware editor and Sanskrit
reports. Stored analysis text becomes flowing grammar and dictionary tables
through an application profile; those rules are separate from the general
library. A field notebook, a technical handbook or another specialized editor
can use the same document, archive and session machinery with different tools.

The library is also usable below the widget level:

| Component | Purpose |
| --- | --- |
| `MultiDocument::Core` | Objects, stable identities, internal paths and manifest. QtCore only. |
| `MultiDocument::Archive` | Transactional ZIP loading, atomic saving and object export. |
| `MultiDocument::Sessions` | Editable sources, independent text histories and reversible file operations. |
| `MultiDocument::Render` | Text/HTML composition, Markdown regions, includes, package resources and extension contracts. |
| `MultiDocument::Widgets` | The complete editor, content and image views, navigation and editor-factory integration. |

Linux static and shared builds are tested, including independent applications
using the installed package. The current development version is **0.1.0** and targets Qt5.
Windows and macOS builds remain unverified; Qt6 support is planned for later.

The [build and API reference](libs/multidocument/README.md),
[widget integration guide](docs/multidocument/widgets.md) and
[acceptance record](docs/multidocument/library-acceptance-2.md) provide the details.
[Image provenance](docs/images/README.md#multidocument-library-introduction) records
how the screenshots were captured.
