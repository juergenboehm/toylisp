# MultiDocument library and editor

MultiDocument is a C++17 / Qt5 library for a collection of named text and binary
objects, stored as an ordinary ZIP with a version-1 manifest. It provides value
snapshots, atomic archive I/O and widget-independent editing sessions with separate
text and file-action histories. The optional editor provides source subeditors,
composed text/HTML views, image viewing, file management and navigation. The C++ namespace is `multidocument`.

The [illustrated introduction](../../README_multidocument.md) presents the idea,
a complete minimal host and a small notebook to explore.

The library builds independently of ToyLisp. Core/Archive/Sessions/Render need no
Widgets; only the opt-in Widgets component adds that Qt module. No component needs
Network, the Sanskrit library, evaluators, Python runtime or utf8proc. Python 3 is optional for
one independent ZIP-reader test. Qt 6 support comes later.

| Target | Requirements | Purpose |
| --- | --- | --- |
| `MultiDocument::Core` | Qt 5.15.13+ Core | Objects, manifest, paths, limits and complete value snapshots. |
| `MultiDocument::Archive` | Core, QuaZip 1.4+ for Qt5 and zlib | Transactional loading, atomic saves and individual export. |
| `MultiDocument::Sessions` | Archive, QtGui | Editable sources, retained content incarnations, file undo/redo and saved-state comparison. |
| `MultiDocument::Render` (optional) | Core, QtGui | Text/HTML composer, package resources, image decoding, renderer contracts and opt-in source extensions/profiles. |
| `MultiDocument::Widgets` (optional) | Sessions, Render, Qt Widgets | Complete MultiDocumentEditor, views, file actions/navigation, editor factories and optional local display storage. |

The complete widget and concrete renderer are reusable since stage 2.5. ToyLisp's
tab adapter, evaluator/macro editor and Sanskrit profile stay in the application.
See the [widget/options/storage contract](../../docs/multidocument/widgets.md),
[renderer contract](../../docs/multidocument/renderer-contract.md),
[source extensions](../../docs/multidocument/source-extensions.md),
[profiles](../../docs/multidocument/profiles.md) and
[editor factories](../../docs/multidocument/editor-factories.md).
Build-tree and installed targets are available, including component-aware
`find_package(MultiDocument)` support from extraction step 1.3. The current development
version is 0.1.0. The archive format remains version 1, including its historical
`toylisp-multidocument` identifier. Default templates are neutral; ToyLisp supplies
its historical Sanskrit initial CSS through its own application profile.
Extraction stages 1.1–1.4 and 2.1–2.6 are complete. The
[kernel acceptance](../../docs/multidocument/library-acceptance.md) and
[renderer/widget acceptance](../../docs/multidocument/library-acceptance-2.md)
document the Linux build/package matrices and application compatibility.

## Independent build

Run these commands from this directory. CMake 3.16+ and a C++17 compiler are
required. Set dependency prefixes to your own Qt and QuaZip installations; there
is no automatic download. Add `ZLIB_ROOT` if zlib is in a separate prefix.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/quazip" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The options `MULTIDOCUMENT_BUILD_ARCHIVE` and `MULTIDOCUMENT_BUILD_SESSIONS` default
to ON. Sessions requires Archive. To build only Core:

```bash
cmake -S . -B build-core -DCMAKE_PREFIX_PATH=/path/to/qt -DMULTIDOCUMENT_BUILD_ARCHIVE=OFF -DMULTIDOCUMENT_BUILD_SESSIONS=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

For Core plus Archive, set only `MULTIDOCUMENT_BUILD_SESSIONS=OFF`. These two
configurations do not discover QtGui. Core-only also does not discover QuaZip.
`BUILD_SHARED_LIBS` controls the library type; CMake defaults to static libraries.
Static and shared builds, installations and consumers are tested on Linux.
Windows and macOS remain unverified.

`MULTIDOCUMENT_BUILD_TESTS` defaults to ON for a standalone build, OFF when
embedded. Set it to OFF explicitly to omit tests and the Qt Test requirement.
ToyLisp sets it from its own `BUILD_TESTING` option. Test switches and C++17/MOC
requirements are applied without changing the embedding project's compiler defaults.

`MULTIDOCUMENT_BUILD_RENDER` defaults to OFF. Enable it for the concrete
`multidocument::render::HtmlRenderer`, public in-memory `ImageDecoder`, abstract
`multidocument::render::Renderer` contract, owning `RenderResult` and
`SourceParser` with `SourceExtension`/`SourceExtensionReader`/`SourceExtensionContent`.
It is independent of Archive/Sessions and QuaZip. For Core plus Render only:

```bash
cmake -S . -B build-render -DCMAKE_PREFIX_PATH=/path/to/qt -DMULTIDOCUMENT_BUILD_ARCHIVE=OFF -DMULTIDOCUMENT_BUILD_SESSIONS=OFF -DMULTIDOCUMENT_BUILD_RENDER=ON
cmake --build build-render
ctest --test-dir build-render --output-on-failure
```

Consumers use `find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Render)`.
The contract reads a constant value snapshot; an implementation produces its own
detached document and resource lifetime. The parser provides general HTML/text
contexts and opt-in extensions, without ToyLisp block syntax or editor helpers.
ToyLisp enables Render and supplies its own source extension through its renderer
adapter. Since 2.3, the Sanskrit rules belong to an explicit application profile.
`RenderProfile` and `ParagraphClassifier` are general library contracts; concrete
HtmlRenderer is public; Composer and package implementation headers remain private.

`MULTIDOCUMENT_BUILD_WIDGETS` defaults to OFF. It requires Sessions, Render and
Qt Widgets, with no Network or ToyLisp dependency. Consumers request
`find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Widgets)`.
`MultiDocumentEditor` defaults to PlainTextEditorFactory, HtmlRenderer and a neutral
initial document. `MultiDocumentEditorOptions` selects alternative factories,
renderers, initial data, archive I/O, an optional view font and local storage.
Without `localStateStorage`, no display settings are read or written. An explicit
`SettingsStateStorage(organization, application)` or `(fileName, format)` enables
persistence; hosts decide when to call `saveDisplayState()` on accepted close.
Successful archive saves capture metadata automatically when storage is enabled.

The factory binds the content incarnation's existing QTextDocument directly,
without loading/copying/reinitializing text. The adapter owns the editor widget,
borrows the content and cancels optional work on invalidation. The widget and its
text history can survive file undo through a content-owned attachment. Qt-only
and custom-factory examples are exercised by the independent tests and installed
consumer. Enable Widgets with the normal Archive/Sessions defaults:

```bash
cmake -S . -B build-widgets -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/quazip" -DMULTIDOCUMENT_BUILD_RENDER=ON -DMULTIDOCUMENT_BUILD_WIDGETS=ON
cmake --build build-widgets
ctest --test-dir build-widgets --output-on-failure
```

## Embedding from source

```cmake
add_subdirectory(path/to/multidocument multidocument-build)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE MultiDocument::Sessions)
```

Include public headers through `multidocument/`, for example
`#include <multidocument/multidocumentsession.h>`. The public include directory
contains nine kernel source headers plus generated version/export headers, thirteen
in total; optional Render adds nine more and Widgets eight, making thirty
with all five components.
Implementation headers and QuaZip include directories are
private. An embedding project can provide a compatible pre-existing
`QuaZip::QuaZip` target instead of having the dependency discovered again.

## New-document templates

`MultiDocument()` creates an empty `main.txt` and a neutral `style.css` with body
and paragraph defaults. Applications can start from `plainTextTemplate()`, customize
its ordered `ObjectInput` list, and call `MultiDocument::create(template, output, error)`.
`DocumentTemplate::mainPath` and `styleSheetPath` select entries by their exact
internal path; empty selections are allowed. Creation assigns fresh UUIDs and
validates through the existing manifest/model rules without changing output on
failure. ObjectInput now belongs to Core and remains usable for session imports.

`MultiDocumentSession(initialDocument)` starts an unsaved session from a complete
value snapshot without file/text undo entries. Archive loading and rendering never
apply templates or rewrite stored CSS. The ToyLisp-specific template and Sanskrit
rendering policy live outside the library; existing archive bytes retain their
meaning under the version-1 format.

## Installing and using the package

After building, install into a prefix of your choice:

```bash
cmake --install build --prefix /path/to/multidocument-install
```

The installation uses `GNUInstallDirs`: public headers in `include/multidocument`,
libraries in the configured library directory, Windows DLLs in `bin`, and the
package in `<libdir>/cmake/MultiDocument`. Only enabled components are installed.
The explicit header list excludes private headers and all ToyLisp sources.

A separate application can use the installed package without the library source:

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyApplication LANGUAGES CXX)
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Sessions)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE MultiDocument::Sessions)
```

```bash
cmake -S /path/to/myapp -B /path/to/myapp-build -DCMAKE_PREFIX_PATH="/path/to/multidocument-install;/path/to/qt;/path/to/quazip"
cmake --build /path/to/myapp-build
```

Without `COMPONENTS`, lookup imports only Core. Archive imports Core; Sessions
imports both. Widgets imports Sessions/Archive, Render and Qt Widgets. Render can also be used
independently without Archive/Sessions. Core lookup never searches QtGui or QuaZip, even from a full
installation. Static Archive finds QuaZip/zlib for the final link without exposing
their headers. Shared Archive needs no QuaZip development package at consumption
time; its runtime dependencies must still be available. Missing required or unknown
components report a configuration error. Missing optional components leave Core
usable. `MultiDocument_VERSION`, `MultiDocument_AVAILABLE_COMPONENTS` and
`MultiDocument_<Component>_FOUND` describe the package and lookup result.

Each component has its own generated `<component>_export.h`, with
`MULTIDOCUMENT_CORE_EXPORT`, `MULTIDOCUMENT_ARCHIVE_EXPORT` or
`MULTIDOCUMENT_SESSIONS_EXPORT`, plus `MULTIDOCUMENT_RENDER_EXPORT` for Render and `MULTIDOCUMENT_WIDGETS_EXPORT`
for Widgets.
Static targets propagate their `*_STATIC_DEFINE`
automatically. `<multidocument/version.h>` defines `MULTIDOCUMENT_VERSION_MAJOR`,
`_MINOR`, `_PATCH`, `_STRING` and the numeric `MULTIDOCUMENT_VERSION`.
Package version matching accepts the same major/minor and a sufficient patch
version. The development ABI is not yet a long-term stability promise.

With relative install directories, the prefix can be moved and found at its new
location; dependencies remain separate installations. Shared libraries locate
sibling MultiDocument libraries through a relative loader path. The default install
includes all built components. A component-specific install, for example
`--component Core`, installs only that component; higher components additionally
need their lower components installed in the same prefix.

## Tests and contracts

The three existing regression suites retain their CTest names:
`toylisp_multidocument_tests`, `toylisp_multidocument_archive_tests` and
`toylisp_multidocument_session_tests`. Only suites for enabled components are
built. Session tests use the offscreen Qt platform. Atomic saves may require
running tests outside a restricted sandbox; direct-write fallback is never enabled.

`multidocument_build_configuration_tests` configures separate build-tree consumers
for Core and each enabled higher component, builds and runs them. It checks C++17
propagation, disabled component boundaries, lack of application/Network dependencies
and Widgets isolation for lower components, archive roundtrips and current session snapshots. A separate
configuration must reject Sessions ON with Archive OFF. These consumers disable
nested library tests, so the check does not recurse.

`multidocument_installation_tests` installs into an isolated test prefix and moves
it before configuring independent consumers with `find_package`. It checks all
enabled components, individual public-header compilation, package/header versions,
incremental lookups, dependency isolation, runtime I/O/undo and missing required,
optional or unknown components. Installed metadata is checked for source/build
paths; the installed header list is checked for private or application files.
The same test runs for static and shared builds. Test installations stay under the
build directory; no system installation is performed.

With Render enabled, `multidocument_render_contract_tests` checks the transaction
and ownership contract with an independent renderer. The consumer and installation
suites also include Render, with Archive/Sessions disabled and QuaZip discovery
blocked. Its public headers are compiled individually; missing components and
QtGui dependencies are covered. Stage 2.2 adds `multidocument_source_extension_tests`
for independent extensions, protected code contexts, lifetime and transactional
errors. Static and shared Core+Render builds each pass five CTest suites, including
external source-extension/classifier subclasses and document templates in source-tree
and installed consumers. The renderer contract suite also checks neutral profile
defaults and shared policy lifetime.

With Widgets enabled, `multidocument_editor_factory_tests` covers direct document
binding, existing undo, literal HTML/CSS sources, invalid bindings, cancellation,
reactivation and widget ownership. `multidocument_widget_tests` covers a complete
neutral editor, resources/icons, views and navigation, last-good output, injected
local storage and nonfatal storage failure. Static and shared full-component
builds each pass nine CTest suites, including installed editor consumers and
external factory subclasses. Missing dependencies and invalid Widgets-without-
Sessions/Render options are checked. Core+Render remains independently tested
without Archive/Sessions/Widgets/QuaZip.

## Final acceptance matrix

Extraction stage 2.6 extends the explicit 1.4 matrix runner to all five
components. It is generated when tests are enabled. After configuring the
independent project, run from this directory:

```bash
cmake -P build/tests/acceptance-matrix.cmake
```

It configures and builds Core, Core+Archive, Core+Archive+Sessions, Core+Render
and the full Widgets configuration, each static/shared, Debug/Release and tests
ON/OFF: **40 builds**. The twenty builds with tests run **104 CTest suites** in
total, including regressions, source-tree consumers and installed-package consumers.
The other twenty disable Qt Test discovery. Network discovery is disabled
throughout. Widgets is enabled only for the full configuration; Core disables
QtGui/QuaZip, Archive disables QtGui, and Core+Render disables Archive/Sessions/QuaZip.

Source-tree consumers inherit the actual static/shared mode and check target
types and propagated static export definitions. Installed consumers additionally
check repeated lookup from sibling subdirectories, exact package versions,
rejection of a newer patch or different minor, and missing required dependencies.
Each public header is compiled individually. The Widgets consumer combines its own
editor factory and renderer, tests last-good output and repair, and uses foreign
source extensions/classifiers in the real HtmlRenderer. It needs no Qt Test or
ToyLisp sources. The application suite separately checks archive interchange with
ToyLisp's Editor and Sanskrit profile for both text and HTML main documents.

All matrix files, including prefixes and per-phase logs, stay below
`build/tests/acceptance matrix/`; the space in that path exercises path handling.
A successful run writes `summary.cmake` with counts and completed case names.
The runner is deliberately separate from CTest to avoid recursive execution.
`MATRIX_PARALLEL` controls parallel build jobs per case (default 2);
`MATRIX_CONFIGURATIONS`, `MATRIX_COMPONENTS` and `MATRIX_ROOT` select a subset or
another output directory. Set options before `-P`. For example, the historical
kernel-only subset is:

```bash
cmake '-DMATRIX_COMPONENTS=Core;Archive;Sessions' -P build/tests/acceptance-matrix.cmake
```

A subset does not replace full acceptance. See the
[2.6 evidence](../../docs/multidocument/library-acceptance-2.md) for the executed
matrix and application checks. A standalone example application, separate
repository and Qt 6 support remain later work.

See the [extraction contract](../../docs/multidocument/library-extraction.md),
[format contract](../../docs/multidocument/format-v1.md) and
[session contract](../../docs/multidocument/sessions.md) in the ToyLisp repository.
The [fixture notes](tests/fixtures/README.md) document the synthetic data and ZIP
helper. Those contracts and their documentation accompany the later repository
extraction; they are not build-time dependencies.
