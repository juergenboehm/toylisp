# Repository Guidelines

## Project scope and structure

ToyLisp is a C++17 / Qt5 Widgets desktop application built with CMake. Linux is
its initial target; Windows compatibility is intended but unverified. Arithmetic
and asynchronous Sanskrit word lookup, verse analysis, Python text macros and Macro
block evaluation are implemented.
Bundled Gemini macros provide German translation/analysis drafts and expansion of
word and verb glossaries; their generated forms are not linguistically validated.
Identity, Lisp and Macaulay2 remain planned capabilities.
The standalone Lisp500 CLI has a Linux LP64 port; Lisp integration into the Qt
editor remains planned.

- `src/app/`: application entry point.
- `src/ui/`: main window, text editors, menus and file dialogs, plus the M04
  DocumentTab contract and TextDocumentTab adapter for existing editor tabs.
- `src/ui/multidocument/`: ToyLisp's MultiDocumentTab, ToyLispEditorFactory/-Adapter,
  host option assembly and an internal forwarding header. The reusable meta-widget,
  views, file actions/navigation and display persistence now live in the library.
  MultiDocumentTab bridges only ToyLisp adapters to application commands/jobs.
- `src/macro/`: shared Python macro service, per-request jobs, bundled dispatcher
  and editable `macro_runtime.py`; `src/macro/python/` contains selectable macros,
  including Sanskrit lookup/verse and Gemini translation, analysis and glossary
  macros. `src/macro/sanskrit_macros/` contains the lookup/verse macros'
  independent, standard-library-only Python implementation.
- `src/editor/`: widget-independent QtGui block operations in the shared
  `toylisp_editor_blocks` library, reused by the editor and M09 renderer; the
  metadata-based bracket highlighter remains built into `toylisp_ui`.
- `src/evaluators/`: shared evaluator interface, result, job and registry.
- `src/evaluators/arith/`: arithmetic parser, evaluator and persistent environment.
- `src/evaluators/macro/`: asynchronous Macro evaluator using the shared macro worker.
- `src/evaluators/lisp500/`: unchanged `lisp500a.c` / `init500.lisp` originals and
  standalone `lisp500a64.c` / `init500_64.lisp` Linux LP64 ports; Qt integration
  remains planned.
- `src/sanskrit/` contains the reusable Sanskrit API, Qt backend, provider
  adapters, transliteration, and bundled Python dispatcher.
- `src/evaluators/sanskrit/` contains ToyLisp's word and verse evaluator adapters.
- `src/processes/` contains the reusable QtCore JSON-line child process channel.
- `libs/multidocument/` is the independently buildable/installable C++17/Qt5 library.
  Core supplies the QtCore value model/manifest; Archive transactional ZIP I/O;
  Sessions retained content incarnations, text/file undo and saved-state comparison.
  Optional Render supplies the general parser/composer, package resources, public
  HtmlRenderer/ImageDecoder and source-extension/profile contracts, using Core/QtGui.
  Optional Widgets supplies the complete MultiDocumentEditor, OverallView/ImageView,
  editor factory/adapter API, file actions, navigation and injected display storage.
  Widgets requires Sessions and Render; lower components never need Widgets.
  `include/multidocument/` has explicit public header lists: 13 installed kernel
  headers, nine additional Render headers and eight Widgets headers (30 in total).
  Implementation headers are private in `src/`, with rendering in `src/render/`
  and widgets in `src/widgets/`. Its `tests/` owns independent regressions, editor/
  view/storage checks, build-tree consumers and installed-package tests. The 2.6
  matrix runner covers 40 independent configurations for all five components,
  with 104 passing CTest suites across tests-enabled builds. Neutral/ToyLisp
  archive interchange and installed external editor/render policies are covered.
- `src/multidocument/render/` contains only application syntax/adapters:
  the toylisp_multidocument_syntax target owns stored-block indexing, literal
  formatting and EvaluationOutputRenderer. Only it uses the editor block helper.
  ToyLispRenderer is built by the application profile target. Concrete general
  composition/package decoding now belongs to MultiDocument::Render (2.5).
- `src/multidocument/sanskrit/` contains the 2.3 application profile and its
  saved-report formatter, bare-report extension and Devanagari paragraph classifier.
  The toylisp_multidocument_profile target also owns ToyLispRenderer, a configured
  HtmlRenderer. It depends on no Sanskrit service, provider or macro runtime.
- `libs/multidocument/cmake/QuaZip.cmake` discovers QuaZip for Qt5 only when
  Archive is enabled, without network fallback. Archive links `QuaZip::QuaZip`
  privately; root UI archive fixtures have their own direct test dependency.
- `src/evaluators/test/` contains the development evaluator for local transliteration.
- `src/lookups/` contains the reusable HTTP client.
- `tests/` contains Qt Test and Qt-free Sanskrit coverage, Lisp500 C regressions
  and a native FASL fixture. M14's multidocumentacceptancetests drives the full
  offline UI workflow using synthetic fixtures under fixtures/multidocument/acceptance.
- `resources/`: bundled toolbar SVG icons.
- `README.md`: concise English introduction with Sanskrit examples, MultiDocument
  workbooks, screenshots and portable download/build commands.
- `README_multidocument.md`: reader-facing English introduction to the independent
  MultiDocument library, with actual neutral-widget screenshots, a complete minimal
  host with Back/Forward, build instructions and the Riverside example. Keep the
  prose descriptive and free of second-person address. Its snippets must compile
  against the installed package without ToyLisp services.
- `docs/development.md`: detailed behavior, implementation status, architecture,
  macro/library contracts, workstation setup, CLion, tests and standalone Lisp500.
- `docs/images/`: curated README screenshots and their provenance; generated test
  screenshots and example ZIPs still belong in build directories.
- `docs/examples/`: reader-facing text examples, including the complete saved
  Sanskrit analysis and supplied Gemini word/verb glossaries illustrated in both
  README.md and toylisp.md. The neutral
  multidocument-field-notes/ example supplies five editable text/CSS/SVG files for
  README_multidocument.md; generated ZIPs stay in build directories.
- `toylisp.md`: descriptive German guide for Sanskrit students, with Python/Gemini
  macros and Linux setup; use no direct reader address.
- `docs/multidocument/`: agreed German specification, staged implementation plan
  and test plan for the ZIP-based MultiDocument editor, plus its M01 format
  contract/schema, dependency setup and M03 session contract.
  M01–M14 are implemented. Acceptance evidence and remaining desktop limits are
  in `docs/multidocument/acceptance.md`. The common tab contract
  is documented in `docs/multidocument/tabs.md`; the visible shell in `shell.md`.
  `library-extraction.md` records the subsequent reuse plan: stages 1.1–1.4
  are complete, including independent Core/Archive/Sessions builds, public exports
  and installation. `library-acceptance.md` records the passed K01–K11 matrix
  acceptance. The 2.1 Renderer contract is implemented in renderer-contract.md;
  source extension separation 2.2 is implemented in source-extensions.md; 2.3
  neutral templates/Sanskrit profiles are implemented in profiles.md. Editor
  factory/adapter 2.4 is implemented in editor-factories.md; full widget extraction
  2.5 and host storage/options are implemented in widgets.md.
  library-acceptance-2.md records the completed 2.6 joint acceptance. Example-app
  and publication stages remain later work.

Keep README.md concise and reader-facing. Update it, docs/development.md and this
file with relevant changes in project progress, layout, commands or capabilities;
put implementation details and workstation-specific instructions in the reference.
Keep toylisp.md as the descriptive German introduction without second-person
address, and check its build prerequisites when they change. Clearly distinguish
implemented and planned work. Document Gemini prompts and supplied saved responses
separately from dictionary-backed Sanskrit lookup; do not present model outputs
as verified linguistic results or make provider calls for documentation examples.
Preserve user changes already present in the working tree.

## Build, run and test

Require CMake 3.16+, C++17, Qt 5.15.13+ Widgets/Network, QuaZip 1.4+ for Qt5
with zlib development files, and Qt Test for testing. QuaZip is found through
the `QuaZip-Qt5` config package. The local QuaZip 1.7.2 build is installed
under `build/dependencies/quazip-qt5`; see `docs/multidocument/dependencies.md`
for manual setup, checksums and portable prefix instructions. Builds never
download dependencies automatically. Deleting build/ removes this local QuaZip
installation; the separate Qt kit remains available.
Install the utf8proc development files and make the CMake package or
`libutf8proc` pkg-config module discoverable. On Ubuntu use `libutf8proc-dev`
and `pkg-config`. Include a custom installation prefix in `CMAKE_PREFIX_PATH`
when applicable. Test the Qt-free target separately with
`cmake -S src/sanskrit -B build/sanskrit-core -DBUILD_TESTING=ON`,
`cmake --build build/sanskrit-core` and
`ctest --test-dir build/sanskrit-core --output-on-failure`.
The current machine has CMake 3.28.3 and GCC 13.3. Both build directories use
Qt 5.15.13 built from the official source archives and installed independently
under `/home/juergen/Qt/Qt5.15.13`, linked to system OpenSSL 3. Sources, build
recipes, source checksums, compatibility patches and non-Qt build dependencies
live separately under `/home/juergen/Qt/{Sources,Builds,BuildDependencies}/Qt5.15.13`.
The kit includes the desktop modules plus SVG, QML/Quick, Designer/Linguist,
Wayland and Multimedia; WebEngine is excluded. It has shared release libraries
with separate debug information. The older Qt 5.15.2 kit remains available,
but expects OpenSSL 1.1 and cannot use this machine's OpenSSL 3 for HTTPS.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/toylisp
./build/lisp500
./build/lisp500 src/evaluators/lisp500/init500_64.lisp
git diff --check
QT_QPA_PLATFORM=offscreen TOYLISP_LIVE_LOOKUP=1 ./build/toylisp_lookup_tests liveCologne
```

CTest uses the offscreen Qt platform. The window test emits a screenshot in the
build directory. Check native dialogs and desktop integration manually where a
GUI is available. Do not claim Windows verification without a Windows build.
CTest is offline; the explicit live probe is optional. Local TCP sockets and
atomic settings/saves can require running the suite outside the Codex sandbox.
The Sanskrit screenshot uses recorded dictionary excerpts. On fresh systems use
a compatible Qt development kit; the private installation is workstation setup,
not a bundled project dependency.

CLion's `cmake-build-debug` has a separate Qt cache and now also uses Qt 5.15.13.
Keep the Qt and QuaZip prefixes in its Debug profile's CMake options, plus the
local ZLIB_ROOT when needed; see `docs/multidocument/dependencies.md`.
After changing kits use Reset Cache and Reload
Project, or clear only Qt discovery entries with `cmake -S . -B cmake-build-debug
-U 'Qt5*' -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5"
-DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr`.
Rebuild the complete executable; changing runtime library paths alone does not
replace the headers/libraries used to compile and link it. The private Qt kit
stays available when ToyLisp build directories are cleaned. For command-line
development source `/home/juergen/Qt/Qt5.15.13/activate.sh`; the workstation's
`.bashrc` now does this for new interactive terminals. The local `.idea` Debug
profile and Qt tool/QML paths also select this kit. Do not set a global Qt
`LD_LIBRARY_PATH` or plugin-path override.

On 64-bit Linux the CMake build enables C11 for the standalone `lisp500` target
and its `lisp500_tests` CTest suite. Direct compilation is also supported:

```bash
gcc src/evaluators/lisp500/lisp500a64.c -o build/lisp500 -lm -ldl
```

Add `-rdynamic` when loading native FASL modules that call interpreter functions;
CMake exports those functions already. The port requires LP64 (eight-byte `long`
and pointers), so Windows LLP64 is unsupported. Never overwrite the 32-bit original.

Optional bracket search benchmarks (100,000 text lines, no timing assertions) are
built with tests but run separately from CTest:

```bash
QT_QPA_PLATFORM=offscreen ./build/toylisp_bracket_benchmarks
```

## Architecture and behavior

Reusable MultiDocument extraction is specified in
`docs/multidocument/library-extraction.md`. Stages 1.1–1.4 define, extract and
package Core, Archive and Sessions with nine source public headers and four
generated headers, excluding the two `_p.h` headers.
The independent subproject is `libs/multidocument`, C++ namespace `multidocument`,
CMake package/targets `MultiDocument` / `MultiDocument::Core`, `::Archive` and
`::Sessions`. Build-tree and installed targets exist. Install only explicit public
header lists; never install private headers or export the whole ToyLisp source path.
Generated component export macros distinguish shared symbols from static consumers;
static targets propagate their *_STATIC_DEFINE. Keep C++17 and Qt 5.15.13; Qt 6 is deferred.
Preserve version-1 ZIP semantics and its historical
`toylisp-multidocument` format identifier. Since 2.3 the historical initial
Devanagari CSS belongs to the application SanskritProfile template. Core defaults
contain only neutral body/paragraph CSS; loading archives never applies templates. The QuaZip probe
now belongs to Archive tests; Core-only tests discover neither QuaZip nor QtGui.
Keep rendering, widgets, editor blocks and host adapters outside the first
kernel boundary. Stage 2.1 adds MultiDocument::Render as an optional QtGui-only
contract, with MULTIDOCUMENT_BUILD_RENDER default OFF; ToyLisp enables it.
Since 2.5 Render includes concrete composition and optional Widgets contains the
meta-widget. Only ToyLisp syntax/editor blocks and host adapters stay application-side.
See the library README for
standalone builds and component options. ToyLisp sets MULTIDOCUMENT_BUILD_TESTS
from BUILD_TESTING; tests retain their existing CTest names.
`multidocument_build_configuration_tests` builds separate consumers of the public
aliases for each enabled component, checks C++17 propagation and dependency
boundaries, and rejects Sessions ON with Archive OFF. It does not test installation.
`multidocument_installation_tests` installs under the build tree, relocates the
prefix and builds/runs independent find_package consumers and individual public
headers. It checks dependency isolation, repeated lookups, version consistency,
missing required/optional and unknown components, and absence of source/build
paths or private headers in the installed interface. Core lookup must not discover
QtGui/QuaZip, even in a full package. Static Archive must find QuaZip transitively;
shared Archive must not require its development package at consumption time.
Use separate component exports so Core can import without Archive/Sessions.
GNUInstallDirs defaults are relative; shared sibling libraries use a relative loader
path. Version 0.1.0 uses SameMinorVersion matching and SOVERSION major.minor while
the API is in development. Linux static/shared installations pass; Windows/macOS
remain unverified. The final 1.4 Linux acceptance is in library-acceptance.md.
The explicit acceptance-matrix.cmake runner is generated with tests enabled but
is not a CTest entry: registering it would recurse through its child builds.
Since 2.6 it covers Core, Core+Archive, Core+Archive+Sessions, Core+Render and full
Widgets, Debug/Release, static/shared and tests ON/OFF (40 builds, 104 CTest suites).
Test-free builds disable Qt Test discovery. Core disables QtGui/QuaZip, Archive
QtGui, Render Archive/Sessions/QuaZip, and every non-Widgets case disables Widgets;
Network is disabled throughout. Build-tree consumers inherit BUILD_SHARED_LIBS,
check actual target types and static export defines, and keep Qt Test disabled.
Installed consumers also check sibling lookups, version limits, dependency errors
and combined external editor/render policies. The final 2.6 evidence is in
library-acceptance-2.md; production library API/implementations remain as in 2.5.
Keep logs, test prefixes and summary.cmake in build directories. MATRIX_COMPONENTS,
MATRIX_CONFIGURATIONS and MATRIX_ROOT allow subsets/isolated output;
MATRIX_PARALLEL sets per-case build jobs (default 2). A subset is not full acceptance.
The matrix path contains a space deliberately. The 1.4 record remains historical.
Read docs/multidocument/renderer-contract.md before extending the 2.1 contract.
Renderer consumes a borrowed immutable RenderRequest snapshot synchronously and
returns an owning RenderResult. Public render() keeps the previous output on
diagnostic/malformed result, including missing documents, QObject parents or
unvalidated packages. Documents/resources outlive renderer and snapshot; detach
from browsers before release. Renderer implementations must block host/network
loading and Qt image fallback; the base checks their package-validation promise,
not a second parser. No session/widget/evaluator/job dependencies enter Render.
SourceSpan/Diagnostic/SourceMapping, PackageReference and general parser nodes
remain neutral library types; stored Sanskrit/evaluation types stay application-side.
MultiDocumentEditor shares its injected/default HtmlRenderer with every
OverallView, including content pages. Views own generic results, never Composer
or native candidates; retain revision filtering, last-good output and navigation.
multidocument_render_contract_tests and injected-renderer/resource UI tests cover
ownership, transactional errors and alternative rendering. New package consumers
exercise Render without Archive/Sessions/QuaZip, statically and shared.
Read docs/multidocument/source-extensions.md before extending the 2.2 parser API.
SourceParser belongs to MultiDocument::Render and has no ToyLisp markers, report
classes or Editor/block-helper dependency. Prepare SourceExtension readers once
per source; match only in active text, preserving protected HTML/Markdown contexts.
The first matching reader wins. Validate positive bounded ranges and owned
SourceExtensionContent; preserve the caller's parsed source on errors. Content
must outlive providers/readers and emit HTML without jobs or source mutation.
Composer and HtmlRenderer default to a neutral RenderProfile. toyLispSourceExtensions()
provides only stored block syntax with literal output. ToyLispRenderer selects
SanskritProfile::rendering() for main/includes. Only toylisp_multidocument_syntax
links the editor block helper; Sanskrit report types/formatters stay in the
application profile target.
Generated HTML uses parseHtmlFragment without own source tags/extensions, then
normal resource preflight at the originating source. Never reinterpret generated
HTML as document commands. Keep extension CSS below user styles. The independent
source-extension suite and external installed subclasses cover these contracts.
Read docs/multidocument/profiles.md before extending 2.3 profile/template APIs.
RenderProfile contains optional source extensions, ParagraphClassifier, base CSS
and an optional defaultFont; the neutral profile uses Qt font defaults.
Classifiers receive decoded visible text only for automatically composed text
paragraphs; explicit HTML/lines/Markdown keep their existing behavior. Extract
visible text with resource loading blocked and escape returned CSS class attributes.
No script-specific rules enter general composition or MultiDocument::Render.
DocumentTemplate and ObjectInput belong to Core. MultiDocument::create() validates
through existing model/manifest rules, assigns fresh UUIDs and preserves output on
failure. Preserve ordered bytes, types and selected paths. The extra session
constructor takes a valid value snapshot as a new unsaved state, without file/text
undo entries. ToyLisp host options select SanskritProfile::newDocument() and
ToyLispRenderer; the library constructor defaults to neutral policy.
Do not apply templates or update CSS when loading/saving/rendering existing archives.
SanskritSourceExtension owns bare-report recognition; SanskritReportRenderer
formats saved output through the optional EvaluationOutputRenderer contract.
Keep both independent of jobs/services and retain all previously emitted text.
Read docs/multidocument/editor-factories.md before extending the 2.4 editor API.
MultiDocument::Widgets is opt-in (MULTIDOCUMENT_BUILD_WIDGETS default OFF), requires
Sessions, Render and Qt Widgets. It contains the complete meta-widget and views
since 2.5. No Widget dependency enters Core/Archive/Sessions/Render. SourceEditorFactory::create() binds the existing
ObjectSession QTextDocument, prepares QPlainTextDocumentLayout and validates build()
results. Never reset/copy source text or undo while creating an editor. The returned
adapter has no QObject parent and owns its editor widget; the widget's parent is
the requested stack. The adapter holds a weak content reference. ObjectView owns
it through the content incarnation; retain weak UI caches so discarded redo frees
widgets. Invalidation makes the widget read-only and cancels pending work; activating
an incarnation never restores jobs or old generation tokens. Async adapters also
cancel in their destructor and validate both incarnation and generation on completion.
The general MultiDocumentEditor exposes QPlainTextEdit and adapter APIs and has no
registry requirement. The ToyLisp factory retains existing Editor implementation
and shared registry behavior; MultiDocumentTab alone bridges ToyLispEditorAdapter
into the existing DocumentTab/MainWindow command/job contract. Keep hidden editors
observable and preserve plain/ToyLisp display state through the adapter zoom API.
Avoid global compiler/MOC settings in the library and duplicate copies of its sources.
Read docs/multidocument/widgets.md before extending the full widget/storage API.
MultiDocumentEditorOptions selects initial data, ArchiveStore, renderer, editor
factory, optional local storage and view font. No storage means no display-setting
reads/writes; use explicit SettingsStateStorage organization/application or filename.
Preserve the existing bounded display JSON/key semantics and nonfatal diagnostics
for storage errors. Host close handlers persist only after accepted close. ToyLisp
assembles its historical defaults in toylisp::multiDocumentEditorOptions(), including
SettingsStateStorage("ToyLisp", "ToyLisp") and DejaVu Sans 12; the library has no
hardcoded application/font policy. Widget icons use :/multidocument/icons/ and
must register in static consumers as well as shared libraries. Keep ObjectView,
Composer/CandidateDocument, navigation and display schema headers uninstalled;
private export annotations support repository white-box tests, not public API.


MultiDocument work is specified in `docs/multidocument/README.md`, with sequential
implementation and test plans beside it. M01–M14 are implemented and tested in
`toylisp_multidocument_tests`, `toylisp_multidocument_archive_tests` and
`toylisp_multidocument_session_tests`, `toylisp_document_tab_tests` and
`toylisp_multidocument_ui_tests`, `toylisp_multidocument_editor_tests` and
`toylisp_multidocument_render_tests`, `toylisp_multidocument_resource_tests` and
`toylisp_multidocument_evaluation_tests`, `toylisp_multidocument_view_tests` and
`toylisp_multidocument_media_tests`, `toylisp_multidocument_navigation_tests` and
`toylisp_multidocument_display_tests` and `toylisp_multidocument_acceptance_tests`.
Consult these
documents when that work is requested; documentation alone does not authorize
starting implementation.
Keep implemented and planned capabilities distinct. The agreed scope preserves
simple editor tabs, reuses full Editor/evaluator/macro behavior in subeditors,
and separates source data, derived views, file-action undo and locally persisted
display state. Later agreed decisions there supersede earlier design ideas,
notably normal Qt CSS resolution rather than an enforced stylesheet override.
The extension assumes the available Qt 5.15.13 kit and native Qt Markdown;
no Qt 5.12 compatibility layer or additional Markdown parser is required.
The root CMake requirements now enforce that Qt minimum. Keep the model and
manifest QtCore-only, with no dependency on widgets or on the existing
`toylisp_core`. The separate `MultiDocument::Archive` uses `QuaZip::QuaZip`
privately. Never let QuaZip auto-close/commit its QSaveFile device: set
`setAutoClose(false)`, check ZIP finalization and only then commit the atomic
output. Keep direct-write fallback disabled. Archive loads validate a complete
candidate before replacing the model; they never extract paths to disk or
execute document content. Preserve all object bytes, including opaque binary objects.
Unlisted files are errors, not silently discarded. Parent directory records
are allowed within limits; unrepresented empty directories are rejected.
Use the injectable `AtomicOutput` contract for failure tests, not chmod assumptions.
ArchiveStore is synchronous and stateless: save/export use value snapshots;
MultiDocumentSession now manages the archive path and saved comparison snapshot,
updating them only after successful saves. UI dialogs belong to later layers.
The separate `MultiDocument::Sessions` links QtGui, not QtWidgets; retain
the QtCore-only model/archive layers. Read `docs/multidocument/sessions.md`
before integrating editors. Each content incarnation owns one lazily created
source QTextDocument; preserve it and its undo stack across object changes.
File history retains content incarnations instead of replaying setPlainText.
Metadata changes keep object IDs and content instances; replacement keeps the
UUID but creates a new content instance. Imports are independent copies, and a
batch with all conflict decisions is one atomic file action.
Removing/replacing an incarnation invalidates its generation permanently for
old jobs. Editor bindings cancel jobs on ObjectSession::invalidated
and capture both incarnation and generation, not UUID/generation alone.
Global dirty state compares actual current metadata/bytes with the saved
snapshot, including after both undo types; do not infer it from one text flag
or the file-history index. Serialize current session data, never stale model
bytes. Failed/cancelled I/O preserves path, clean state and histories; export
does not mark the archive clean. New file actions discard only file redo, not
independent text histories. No file-undo keyboard shortcuts are introduced.
Follow `docs/multidocument/format-v1.md` and the schema for IDs, reserved paths,
selection types and limits. Failed parsing/mutations must preserve prior state.
Existing simple-tab zoom/wrap defaults remain unchanged; persistence described
in the plan applies to MultiDocument subeditors/views.

M07's general composer now belongs to MultiDocument::Render (Core/QtGui), without Widgets,
archive I/O, Editor widget/evaluator or macro services. Since 2.2, the application
syntax extension alone reuses the shared QtGui block helper; the neutral parser
is in MultiDocument::Render. Read `docs/multidocument/render.md`
before extending it. SourceParser scans contexts and emits source-bearing nodes;
do not replace it with global tag regex substitution. Text mode adds paragraphs
outside explicit HTML blocks; HTML mode does not. Only explicit markdown regions
use Qt's native GitHub dialect. lines retains explicit newlines and ordinary CSS
font/wrapping. Own tags inside Markdown code or HTML pre/code are literal; HTML
comments, attributes and raw-text elements do not activate own syntax.
Ordinary HTML is passed through without a sanitizer/validator. Own tags require
matching delimiters/quoted unique attributes; diagnostics name the original path,
line and column. Offsets/columns are UTF-16 units, CRLF is one line ending.
Render source mappings are node/range based, not character-exact inverses of Markdown.
Compose immutable value snapshots and replace candidate outputs only on success;
never change source text, selection, undo, revision or dirty state or run jobs.
Gather embedded CSS into one ordered style block before content, ending with
selected CSS; Qt keeps specificity and inline-style resolution. A CSS conflict
validator/global Qt message handler is not introduced. Normalize void HTML tags
only in the temporary Markdown importer input so Qt's tag counter stays balanced.
CandidateDocument blocks host/network resource loading, including Qt's direct
image-file fallback by returning a non-null image placeholder on failed requests.
The single-source overload remains a preview without packageValidated; the
snapshot overload now expands/includes and checks package resources with M08.
Read `docs/multidocument/resources.md` before extending it. Resolve paths exactly
once through QUrl decoding and InternalPath, retaining origin before flattening.
Internal URLs use the document UUID as authority; keep resource catalogs local
to each candidate, including different revisions of the same document. The
catalog owns prepared values and outlives the temporary builder/session/ZIP.
CandidateDocument must serve only that catalog, never delegate failed loads to Qt.
Include only Text/Html in each object's own mode; report active include cycles
with their chain, while allowing repeated independent includes. Links check only
target existence and never recursively compose it. Preserve fragments and allow
external http/https/mailto links without loading them during composition. Reject
host/foreign-package references, internal queries and include fragments explicitly.
Rewrite HTML/inline CSS at their source, CSS imports/URLs at the stylesheet source,
and native Markdown's actual output before publication. Preserve original reference
metadata even where the generated HTML map is only range based. Candidate failure
must preserve the caller's previous candidate. packageValidated is set only after
snapshot reference preflight, actual Qt document construction and resource checks.
Images are decoded once per object, with 32 Mi pixels per image and 64 Mi aggregate.
QtSvg can read linked files outside QTextDocument; inspect SVG before dimension
queries/decoding. Allow self-contained forms/local fragments/raster data images,
reject linked SVG assets, DTD/XML-stylesheet references, nested SVG data and SVGZ.
Keep ordinary HTML/CSS validation separate from these transport/decoder constraints.
M10's OverallView owns the visible error/stale/rebuild cycle and publication.

M09's stored-output contract is in `docs/multidocument/evaluations.md`. Reuse
locateBlock through `toylisp_editor_blocks`; its additional source/end-marker
metadata must not change editor replacement/undo semantics. Recognize complete
saved blocks before markup interpretation of their literal input/output, while
respecting the surrounding HTML/Markdown code, comment and attribute contexts.
Do not search an end marker beyond the next input. Preserve raw source offsets
through line-ending normalization and keep incomplete markers visible in source mode.
Sanskrit rendering depends only on existing report text, including bare selection-
macro reports with a strong header pair/dictionary section bounded by a paragraph.
Never run evaluators/macros/providers during rendering. Padapatha and grammar
are independent flowing paragraphs, with no aligned word boxes. Dictionary rows
retain all emitted meaning text and existing lemma/form mapping; do not split
meanings at semicolons, expand deduplicated rows, shorten further or infer data.
Keep partial failures, notices and unparsed lines visible. Unknown payloads are
literal text, not document commands. CSS defaults stay below user styles.

M10's UI contract is in `docs/multidocument/views.md`. OverallView builds only
immutable current session snapshots; never use a source QTextDocument as the
browser document or regenerate from stored ZIP bytes. Retain one browser and
the last good candidate/resources. Mark content revisions stale, debounce visible
changes, defer hidden pages/tabs, and let explicit refresh build immediately
without switching pages or stealing focus. Recheck the revision before publishing
or reporting errors; discard obsolete successes and errors. Builds are synchronous
on the GUI thread, without processing events or starting jobs. Failures retain
the previous candidate and report archive/source details to Output. Preserve valid
reading position/selection/zoom when the target stays the same. Detach documents
before releasing candidates and destroy the view before the owning session.
No global Qt message handler or CSS conflict validator is introduced.
QTextBrowser automatic link opening stays disabled; M12 routes clicks explicitly.
M13 restores local display metadata after validating the loaded archive.

M11's media contract is in `docs/multidocument/media.md`. Use the shared QtGui
ImageDecoder for both package and standalone images; never bypass its SVG checks
with a separate QImageReader/QPixmap file load in the UI. Retain the 32 Mi pixel
per-image and 64 Mi aggregate budget, including SVG raster data. Decode only
memory buffers and preserve output on failure. ImageView belongs to a content
incarnation through ObjectView, keeps scroll across switches/file undo, and updates
its path on rename. A discarded redo branch releases its image widgets. Bad
images stay selected in the file list with an inline error and remain saveable/
exportable as exact bytes. Audio/binary open in the file list, with no standalone
editor/player, execution or Multimedia dependency. Display failures never reject
an otherwise valid archive or alter its bytes.

M12's navigation contract is in `docs/multidocument/navigation.md`. Keep each
MultiDocument's history separate from file undo. Global Back/Forward use virtual
DocumentTab methods with disabled/no-op defaults for simple text tabs. Route
text/HTML links to derived views, image links to ImageView, and other resources
to the selected file-list row. Editing source is an explicit separate action.
Navigation must never change the main marker, run jobs, mutate sources/histories
or save an archive. Reuse content candidates and preserve entry reading state.
Refresh and ordinary editor/file-list switches do not append entries or discard
the forward branch. Validate targets before switching pages or moving the history
index; preserve current display on failure. Retain UUID, object ID and visited
path so stale links/history cannot retarget another file after deletion/reimport
or rename. Use compiled PackageReferences rather than resolving included links
against the overall document's base. Decode URL fragments once; set canonical
fragments with QUrl::DecodedMode. Keep QTextBrowser's automatic loading disabled.
HTTP/HTTPS/mailto clicks use the injectable ExternalUrlOpener (QDesktopServices
by default); never start an actual browser in offline tests. Clear history and
content-view caches only after a successful archive load. M13 restores the active
page with a fresh navigation history, not the old history entries.

M13's persistence contract is in `docs/multidocument/display-state.md`. Key local
QSettings metadata by canonical outer archive path and manifest document UUID;
use stable object IDs plus types within that profile. Store only display metadata,
never source bytes, rendered candidates, undo, worker state or jobs. Capture after
successful archive saves and accepted tab/application close; application close
waits for all confirmations before persisting display state. A cancelled close or
failed/cancelled Save As must not switch profiles. Successful Save As copies the
current display to the new association and leaves the old profile unchanged.
Restoration never saves the ZIP or changes source/dirty state. Clamp positions and
zoom; ignore unknown/corrupt metadata and use the file page when an active target
is missing, incompatible or cannot be built. Discard cannot recreate unsaved
objects/content. Defer inactive pages and retain their metadata until activation.
Restore wrapped editors by visible text position, since QPlainTextEdit's visual
line scrollbar includes lazy layout estimates. Deferred layout corrections must
respect subsequent page/cursor/zoom/wrap/scroll changes or source revisions.
Local settings write errors are nonmodal diagnostics, not archive save failures.
Simple text tabs keep the default no-op persistence hook and normal reopen defaults.
In UI tests redirect both NativeFormat and IniFormat QSettings paths: Qt5's
organization/application constructor ignores setDefaultFormat and uses NativeFormat.

M14's end-to-end suite, extended by 2.6, covers text and HTML main documents,
neutral/ToyLisp archive interchange, real file dialogs and conflicts, nested
includes, saved verse results, CSS/media changes, file/text undo,
failed-build repair, navigation, archive preservation and local restore while an
ordinary tab shares arithmetic and the real Python macro worker. It requires
Python 3 on PATH but no third-party modules, credentials or provider access.
Check the actual QSettings filename against the temporary directory before any
clear/write in this suite. Normalize null/empty QByteArray in payload snapshots:
both represent the same zero-byte archive entry. Generated example ZIPs and test
screenshots belong to build directories, not tracked binaries. Keep fixture
provenance in tests/fixtures/multidocument/README.md. The additional xcb run checks
real X11 widget windows and Qt widget dialogs; do not call it manual native-dialog
or external-browser verification. The user confirmed native file dialogs on
November 29 and actual external browser startup on November 30, 2026. Keep these
manual user confirmations distinct from automated tests. Windows remains unverified.

MainWindow now registers DocumentTab QObject adapters owned by their outer tab
widgets. Do not cast outer widgets to Editor or infer document state from a
visible subeditor. Use documentPath/isModified/load/save for the whole document,
activeEditor for text commands, and textEditors for every owned live editor,
including hidden editors. A view may have no active editor and still have jobs.
Concrete adapters must observe new editors and emit state/target/activity
notifications. TextDocumentTab preserves the existing Editor as its outer widget.
The production M05 shell is now present; M04's generic compound tabs remain fixtures.
Open classifies .zip names (case-insensitive) or ZIP signatures as archive
candidates and never falls back to text after an archive error. Validate/load
the candidate before publishing any new tab; failed opens must preserve the
current tab, its state and selection. Saves default to .zip only for MultiDocuments.
M06 opens text/HTML/CSS as existing Editor widgets directly on the session's
QTextDocument, supplying QPlainTextDocumentLayout without reinitializing text.
Preserve cursor/selection, scroll, zoom, wrap and text histories across switches
and file undo. The session/history owns each incarnation; its ObjectView QObject
attachment owns the corresponding page, with weak back-references and a QPointer
cache in the meta-widget. Release attachments before the source document and
before MultiDocumentEditor member teardown. Truncating file redo releases unused
editors; do not keep every discarded version alive in a UI-owned strong cache.
Editor completion checks incarnation and generation as well as the original range.
Inactive versions are read-only and have no jobs; file undo never restores jobs.
Do not call standalone Editor load/save on an object-bound editor.
The global registry/services serve simple tabs and all subeditors. MultiDocumentTab
observes every created Editor and adds its current internal path to diagnostics.
Structural changes rebuild selectors; text changes update size/dirty cells only,
so a hidden job cannot steal focus or reset the selection.
Local file actions and the context menu share QAction instances. File undo/redo
have no shortcuts; Ctrl+Z on the file list does not undo file actions. Toolbar
overflow keeps actions reachable at narrow widths. Imports infer types through
Qt MIME/suffix information, copy bytes independently and resolve conflicts within
one atomic session action. Image pages use the shared decoder and its 32 Mi pixel
per-image limit; failure leaves the original bytes manageable/exportable. Audio and binary
objects are only managed, with no playback or execution.
The overall view is available through the local toolbar. Route UI reads and
whole-archive saves through the existing session, not a duplicate byte model.
Cancel affected tab jobs before modal close/save-path prompts. App shutdown
cancels all tabs and restarts/stops the shared macro worker before prompts.
Keep modal targets guarded and identify closing documents by widget/controller,
not a saved tab index. Destroy tab widgets while services/registry still live;
disconnect UI callbacks before derived MainWindow member state is destroyed.
Read `docs/multidocument/tabs.md` before adding a new tab type.

Python text macros support selection replacement and evaluation blocks through the
registered Macro evaluator (`==macro`, or the Macro global default). The evaluator
passes block input to the selected macro and inserts its string result through the
normal block replacement/undo/cancellation logic. Keep the previous C++ Sanskrit
evaluators registered and functional under `==sanskrit` and `==sanskrit-verse` for
comparison; removal is deferred. Capture the selected macro path at submission.
The toolbar lists `src/macro/python/*.py` by basename in alphabetical order and
refreshes on opening; preserve the selected file when possible. CMake embeds the
source directory's absolute path, so launching from another working directory works.
Each invocation compiles the current source directly, avoiding stale bytecode after
rapid edits. The dispatcher is bundled as a Qt resource. One application-owned
`PythonMacroService` uses the saved shared interpreter path with a persistent,
asynchronous process separate from Sanskrit's worker. Configure it lazily: start
only on the first request, share it across tabs and run requests serially. Permit
at most one pending macro per editor and 16 queued requests across tabs. Keep the
protocol on stdout and route prints to stderr. Retain startup, timeout and message
limits (five seconds, 360 seconds and 256 KiB per JSON message). The interpreter
setting lives under Macros → Python Interpreter; retain the existing saved key/path
and apply it to the independent legacy Sanskrit worker as well.

The dispatcher provides `from macro_context import get_context` independently of
editable macro_runtime and optional SDKs. Supply a read-only per-request mapping
with `result_language` (`de`/`en`) and `dictionary` (`pwg`/`mw`), captured before
queueing. Cached helpers must read the current context inside each call. Both
Sanskrit macros honor the saved PWG/MW setting; the legacy C++ verse evaluator
continues to use MW. Selection and block macros share worker state, queue limits
and one pending macro per editor; restart cancels both kinds of editor jobs.
Python Sanskrit helpers retain exact spelling, morphology, TEI extraction, partial
results, exact MW subentry/PWG record matching and reference/candidate limits.
Use verified default TLS, bounded responses and timeouts without retries. Their
offline Python tests require only Python 3 and are registered when CMake finds it.

`src/macro/macro_runtime.py` is outside the selectable macro directory. Import it
only when a macro explicitly requests it; successful imports and shared objects
remain cached across calls. It contains a general initialization scaffold and
the `from google import genai; client = genai.Client()` example. The current
runtime also imports ollama and initializes client_o. With that runtime unchanged,
Gemini macros require both google-genai and ollama, plus credentials in the
inherited environment; keep keys out of source and never contact Gemini in offline
tests. Unrelated macros must work
without the SDK or credentials. The worker disables bytecode writes, retains a
stable import path and reloads only each requested macro's source. Shared helpers
and runtime edits take effect after Actions → Restart Macro Interpreter.

Normal cancellation removes queued work and discards an executing macro's reply
while letting its Python call finish. Preserve the process and its shared state;
other requests wait until it finishes. The restart action cancels all editor jobs,
stops the worker, clears the queue and starts afresh on the next request. Changing
the configured interpreter also resets the worker. A normal Python exception
retains runtime state; a crash, timeout or malformed protocol reply fails pending
requests and restarts only on demand. Never automatically retry API calls.

Pass the current selection with LF line breaks to `macro(txt)` and require a string
return value. An empty string deletes the selection. Replace the captured range in
one undo operation; identity results preserve modified state and undo history.
Track range offsets across unrelated edits, cancel any edit overlapping the captured
text, and revalidate the original selection before insertion. Switching tabs or
moving the cursor must not retarget the result or move the user's cursor back.
Cancel on tab close and Escape; stop the application worker before modal save
prompts. Errors go to the Output tab/status bar and preserve the document. Disable
Run Macro without a selection, without available macros or while its tab is busy.

`devanagari_iast.py` uses the installed `indic_transliteration` package's `detect.detect`
and `sanscript.transliterate` to insert an IAST line after each Devanagari-only line.
Require a Devanagari letter; allow Devanagari characters, spaces, tabs and punctuation.
Reject mixed-script letters and ASCII digits, retaining nonmatching and empty lines.
Preserve line endings, final virama and vowel length. Macro tests use Python 3 on PATH;
`TOYLISP_TEST_PYTHON` can select an interpreter with the real transliteration package.
Only the package-dependent probe cases are skipped when it is unavailable.
Cover cross-tab runtime reuse, source reload, queue ordering/limits, soft cancellation,
explicit restart and interpreter changes, error/crash/timeout recovery, and the real
runtime file with a fake Gemini SDK. Document undo does not undo shared Python state.

Lisp500 remains independent of the Qt evaluator registry. Preserve the existing
interpreter function and variable names. Its two-word headers, allocations and
copy/clear sizes must agree with eight-byte `lval`. Strings encode their length
as `(length + 8) << 5`; raw bit buffers store the 64-bit payload word count above
bit 7. Keep GC mark bit 2 clear in newly allocated headers. Variadic `ma`/`ms`
payloads must have type `lval`, including negative constants and native pointers.
Nonlocal jumps carry Lisp values in the existing GC root `xvalues`, with `1` as
the `longjmp` signal. Keep cleanup, nested jumps and multiple values covered.
Native FASL relocations use bits 62..63 and eight-byte table entries; 32-bit
FASLs are incompatible and require regeneration. Arithmetic still uses `double`.
Raw bit-buffer lengths decode as `(header >> 8) * 64 + ((header >> 3) & 31) * 2 +
(header & 1) - 63`. `MAKEJ` type 20 creates a string with its own byte-length header
and terminator. `IVAL`/`JREF`/`DPB` retain large raw integers in two-payload-word
numeric boxes; `LDB` and `(SETF JREF)` use that exact copy. Ordinary doubles have
one payload word. A `JREF` index `(word . shift)`, shift 0 or 32, transfers an exact
unsigned half-word. Keep the library's packed data and emitted C/FASL expressions
lossless. Generated C includes its declarations and needs no external header.
`fasr` roots all relocated module objects through a vector in `f[1]`; generated
initializers retain that slot and attach it to native function environments.
Cover literals referenced only by compiled functions across GC.
Library/compiler regressions require `cc` and run in a temporary directory.
Preserve the original library and its function/variable names. Its remaining
incomplete Common Lisp features are outside this port's scope.

The application uses Qt's Fusion widget style and requests Segoe UI at 9 points
for the application and DejaVu Sans Mono at 12 points for editors. Qt handles font
substitution when needed. Editor text zoom uses Ctrl+mouse wheel, with 5% per notch
and fractional sizes for fine wheel/touchpad input, limited to 1–96 points.
View → Normal Size (Ctrl+0) restores 12 points in the current editor. Zoom belongs
to each open tab; new/reopened tabs start at normal size and zoom is not persisted.
Keep tab stops four spaces wide at every size. Zoom must preserve document text,
selection, modified state and undo/redo history. Configurable font families and
default sizes remain planned.

View → Line Wrap and its checkable toolbar button share an action for the current
editor tab. New and reopened tabs start with `NoWrap` and the setting is not saved.
When enabled, use `QPlainTextEdit::WidgetWidth` with Qt's default
`WrapAtWordBoundaryOrAnywhere` policy. Wrap only the display and preserve text,
selection, modified state and undo/redo history.

Keep parser/evaluator logic separate from editor UI. One application-wide registry
owns one persistent environment per evaluator; editors do not own environments.
Evaluator overrides and the global default must use that same registry.
Keep shared infrastructure directly under `src/evaluators/` and each concrete
evaluator with its helpers under `src/evaluators/<name>/`. The registry still
registers arithmetic automatically; moving files does not change session ownership.

Markers are ordinary text. Preserve the agreed `>>`, `==`, `##` replacement
boundaries and stop end-marker searches at the next input block. Evaluation is
triggered only by unmodified Return at the end of an evaluation line. Output
replacement must be one undo operation. Document undo does not undo session state.
Locate evaluation blocks by traversing `QTextBlock`s from the evaluation marker;
do not flatten or split the entire document. Preserve plain-text normalization
of non-breaking spaces and soft line breaks, including marker boundaries within
a text block. Keep shared evaluator infrastructure and arithmetic in the
QtCore-only `toylisp_core`.

`EvaluationJob` handles editor completion and cancellation. Arithmetic completes
immediately and keeps its shared environment. The standalone `sanskrit` target
contains the Qt-free `Sanskrit` facade, the abstract `SanskritService` contract,
and transliteration for Devanagari, IAST and SLP1. Use utf8proc privately for
UTF-8 and normalization. Keep whole-text transliteration separate from strict
word validation. Use typed results for meanings, provenance, grammar and
diagnostics. Keep callbacks and cancellation on the service's serialized
execution context. Retain the request handle until completion and cancel
outstanding work before destroying the service.

`sanskrit_qt` provides `SanskritServiceQt` using Qt Core/Network, the generic HTTP
and JSON-line process transports and provider-specific adapters in `src/sanskrit/`.
`toylisp_sanskrit_evaluators` builds the word, verse and Test adapters. They
format library results and bind the handles to editor jobs. Register them once
at application setup. The Test evaluator uses strict word transliteration for
a local round trip via `==test`. Connected text translation through this C++ API
remains planned; the separate Gemini macros already provide translation drafts.

Sanskrit uses `==sanskrit` and
one global, saved German PWG / English MW setting. Running jobs capture that
language. Convert a single Devanagari word locally to SLP1; search both its exact
form and distinct Cologne MW Inflected Forms headwords/roots. Prefix every
meaning with its matched Devanagari headword. The word evaluator accepts a
single word and has no sentence sandhi, compound splitting or Vedic accent support.

The separate `==sanskrit-verse` evaluator sends IAST text to Dharmamitra through
the bundled Python dispatcher and uses the returned unsandhied forms, lemmata
and tags. Use the same formatting for all supplied tags, show empty tags as
`Unspecified` and send the supplied lemmata in SLP1 to the shared Cologne MW
headword and TEI code. Keep the response across the process channel compact.
Dictionary errors retain Padapāṭha, grammar and any available glosses. The interpreter
is configured under Macros → Python Interpreter and requires `requests` and
`indic-transliteration`. Keep user-specific paths out of source. Start one
configured worker asynchronously, reserve stdout for UTF-8 JSON lines and
route stderr separately. Match request IDs, bound queued requests, time and
message size, drop cancelled replies, and restart a failed worker on demand.
Offline tests use a recorded verse analysis, a fixture Python process and a
local dictionary server. The process fixture needs Python 3 on PATH.

Read TEI rather than trusting MW's incomplete flat `sense` array; PWG's schema
differs. Extraction is conservative and abbreviated: omit unrelated run-on entries,
examples and later derived/prefixed material. The separate morphology endpoint
returns HTML summary links; never execute provider HTML/JS. Keep jobs scoped to
their editor and marker. Cancel changed/superseded blocks and closed tabs;
allow unrelated edits. Revalidate input, marker and output before insertion,
preserve one undo step and do not move the cursor on delayed completion.
Show loading status outside document text. Retain usable meanings on partial
failure with a diagnostic. Distinguish no matches from transport and parsing
errors. Keep request timeout, size and candidate limits; never silently truncate
or disable TLS certificate checks. Test with recorded responses and a local HTTP
server, reserving live queries for an explicit opt-in probe.
PWG can encode an initial sub-sense as an empty label followed by sibling
definition text; retain that definition and its following lettered sub-senses.
Keep valid meanings from other homonyms when one entry is unsupported or
malformed and report the partial result explicitly. Regression fixtures cover
`दूरतस्`, `वसुधा` and `एव`. Preserve final virama and vowel length; do not silently
correct `दूरतस` or `भु`. Sandhi such as `वसुधैव` still requires separate component
lookups (`वसुधा`, `एव`).

After an empty MW main-headword lookup, search `re_headwords_slp1` and select only
TEI `re` elements whose own `form/orth[@ana='key1']` exactly matches the requested
headword. Do not mix the parent's meanings or neighboring subentries into it.
Resolve a leading, unnumbered PWG `dass.` through the preceding `tail/L` record
number, never by stripping letters from the headword. Search `field=xml` with
the number and `query_type=match`, then verify the exact returned record number;
an incidental citation match is insufficient. Keep the original matched headword
as the line prefix and name the inherited definition's source headword. Limit
reference chains to four hops and 16 reference requests per job, retain partial
meanings on failures and cancel these requests with the job. If morphology finds
a base form without dictionary meanings, show the recognized form explicitly.
Fixtures and live probes cover `कुटुम्बकम्` → `कुटुम्बक` in both languages.

Bracket matching uses `QSyntaxHighlighter` and block-relative `QTextBlockUserData`.
Keep cursor-triggered searches on cached metadata; do not materialize the document
text or rehighlight it on cursor movement. Preserve textual matching of `()[]{}`,
including in strings/comments, mixed-nesting validation, and right-before-left
cursor priority. Coalesce editor selection updates until block metadata is current.
Block data is owned by the document and rebuilt after edits, including undo/redo;
use one shared block-data type when adding language-aware highlighting later.

Arithmetic blocks commit assignments only after the whole block succeeds. Test
valid and malformed input, result formatting, error lines and environment state.
Use Qt's portable APIs and atomic saving; do not silently fall back to truncating
existing files when atomic saving fails.

## Style and validation

Use C++17 and the repository's `.clang-format`, exported from CLion's Qt preset
(four-space indentation, 100-column target). Its LLVM base supplies defaults;
preserve the explicit options implementing the selected Qt-based style. Keep IDE
formatting consistent with this file.
Declare C++ classes and structs in `.h` files and define their methods in the
corresponding `.cpp` files. This also applies to private helpers and test classes.
Keep implementation-only types in private headers or in their owning class's
private section. Leave a blank line between every pair of method declarations,
including constructors, signals and slots. Use blank lines to separate logical
steps within method bodies and keep long blocks readable.
Use PascalCase for types and camelCase for functions and variables. Prefer
specific names distinguishing editor behavior from evaluator behavior. Avoid
platform-specific APIs when Qt provides a portable equivalent.

Add meaningful regression tests for evaluator and block behavior changes. Include
boundary cases, undo/redo and file preservation where relevant. Run the documented
build and CTest commands, review documentation accuracy and check whitespace.

## Commits and pull requests

Use short imperative commit subjects and focused commits. PRs describe behavior,
purpose and validation, link relevant issues and include screenshots for UI changes.
Do not claim tests or manual checks that were not performed.
