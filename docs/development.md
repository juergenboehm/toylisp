# ToyLisp technical and development reference

The [project README](../README.md) introduces ToyLisp through Sanskrit examples.
This reference retains the detailed behavior, implementation status, development
setup and validation instructions. Commands below run from the repository root
unless stated otherwise. Workstation paths describe the existing development
machine; they are not requirements for other installations.

- [Implementation status and capabilities](#implementation-status)
- [Reusable MultiDocument library](#reusable-multidocument-library)
- [Evaluation blocks](#evaluation-blocks)
- [Python text macros](#python-text-macros)
- [Gemini translation, analysis and glossaries](#gemini-translation-analysis-and-glossaries)
- [Sanskrit lookup](#sanskrit-lookup)
- [Sanskrit verse analysis](#sanskrit-verse-analysis)
- [Reusable Sanskrit C++ library](#sanskrit-c-library)
- [Development evaluator](#development-evaluator)
- [Arithmetic session](#arithmetic-session)
- [Build and run](#build-and-run)
- [CLion and Qt selection](#clion-and-qt-selection)
- [Tests](#tests)
- [Standalone Lisp500 interpreter](#standalone-lisp500-interpreter)
- [Layout and development](#layout-and-development)

## Implementation status

ToyLisp is a Qt5 Widgets desktop editor with evaluatable text blocks. The first
version targets Linux using C++17 and CMake. Windows portability is intended,
but a Windows build has not yet been verified.

A short German introduction for Sanskrit students, including Python macros and
Linux build instructions, is available in [toylisp.md](../toylisp.md).

The ZIP-based MultiDocument editor is specified in German under
[docs/multidocument/](multidocument/README.md), with a staged
[implementation plan](multidocument/implementation-plan.md) and
[test plan](multidocument/test-plan.md). M01–M14 are implemented: a QtCore-only
model, version-1 manifest validation, canonical internal paths and focused tests.
The separate archive library loads complete validated ZIP candidates, saves the
whole model atomically and exports individual objects without changing the model.
The widget-independent QtGui [session layer](multidocument/sessions.md)
adds reversible file actions, retained text histories and a shared saved-state
comparison across text and structural changes.
M04 routes MainWindow's file actions, active text targets, diagnostics and job
lifecycle through a common [document-tab adapter](multidocument/tabs.md).
Existing simple tabs retain their Editor widgets.
M05 adds a visible [MultiDocument shell](multidocument/shell.md):
File → New MultiDocument, its toolbar button, object selection and an
archive listing. Open recognizes ZIP archives by suffix or signature; Save,
Save As and close use the whole session. ZIP saves default to `.zip`.
The [format contract](multidocument/format-v1.md) and
[dependency setup](multidocument/dependencies.md) describe the foundation.
M06 adds full text/HTML/CSS source editors, file-management controls and an image
viewer. Subeditors retain their own selection, scroll, zoom, wrap and text undo;
they share the existing evaluator environments and Python macro worker.
M07 adds the separate QtGui [language composer](multidocument/render.md):
paragraphs, Devanagari classes, HTML, explicit Markdown and preserved verse lines,
with source diagnostics, literal code regions and an isolated Qt candidate.
The composer is tested independently of the GUI.
M08 adds [includes and package resources](multidocument/resources.md), with
source-relative URLs, include-cycle errors and reference checks. Images and CSS
remain owned by each candidate after the snapshot/build ends. Missing resources
fail the new build and preserve the previous candidate.
M09 adds [stored evaluation presentation](multidocument/evaluations.md):
complete block markers are hidden in the candidate while input/output are retained.
Stored Sanskrit verse reports get independently wrapping Padapāṭha/grammar paragraphs
and vertical MW/PWG tables, including reports returned by selection macros.
This formats existing text without running evaluators, macros or provider requests.
Source editors and their existing plain-text output remain unchanged.
M10 connects the [overall view and refresh cycle](multidocument/views.md)
to the local toolbar. The QTextBrowser displays unsaved session contents, reuses
its last successful result, coalesces visible changes and waits while hidden.
Failed builds retain the last good view with a clear stale/error status and
source diagnostics in Output. Explicit refresh preserves the active subeditor.
M11 completes [images and opaque resources](multidocument/media.md):
the image view shows path, format and dimensions, and shares its bounded decoder
with embedded images. Replace and file undo/redo update both displays. Invalid
images remain manageable, saveable and exportable. Audio and unknown files open
in the file list and retain their exact bytes without playback or execution.
M12 adds [link navigation](multidocument/navigation.md): text/HTML content
views, anchors, image/file targets and a separate Back/Forward history per
MultiDocument. Navigation → Zum Hauptdokument and Objekt bearbeiten return to
the selected main object or open the current source. External web/mail links
use the desktop opener only on a click; tests inject a fake service.
M13 adds [local display restoration](multidocument/display-state.md): reopening
an archive restores the active source/view, selection, reading position, zoom and
source wrapping. Settings belong to the canonical archive path and document UUID;
Save As carries the current state to the new path. Discard restores no unsaved
content. Text/file undo and navigation history start fresh after reopening.
M14 adds the [end-to-end acceptance](multidocument/acceptance.md), synthetic
example projects and screenshots, including an additional X11 run. The native
file dialogs and an actual external browser launch have been confirmed by the
user. Windows remains unverified. Later features such as audio playback and generated
graphics remain outside this first stage.

## Reusable MultiDocument library

The reader-facing [MultiDocument introduction](../README_multidocument.md) shows
an independent Qt host with Back/Forward, the neutral Riverside notebook and local
build/install commands. Its five source files are under
[examples/multidocument-field-notes/](examples/multidocument-field-notes/); screenshot
provenance is in [images/README.md](images/README.md#multidocument-library-introduction).

Stages 1.1–1.4 of the [extraction contract](multidocument/library-extraction.md)
are complete as of December 1, 2026. The independent project in
[libs/multidocument](../libs/multidocument/README.md) provides `MultiDocument::Core`,
`MultiDocument::Archive` and `MultiDocument::Sessions` build-tree and installed
targets under the C++ namespace `multidocument`. Nine source public headers live in
`libs/multidocument/include/multidocument/`; implementation files and private
headers live in `src/` within that project. ToyLisp uses these same targets through
`add_subdirectory()`, without compiling duplicate library sources. Existing include
paths beginning with `multidocument/` remain valid.
Three generated component export headers and `version.h` complete the thirteen
public kernel headers; optional Render adds nine more and Widgets eight more. Class/function exports and hidden internal
visibility are target-specific; static consumers inherit the required defines.

Core needs only QtCore; Archive adds private QuaZip/zlib; Sessions adds QtGui.
None needs Widgets, Network, utf8proc, Sanskrit or the ToyLisp services. The
component options `MULTIDOCUMENT_BUILD_ARCHIVE` and `MULTIDOCUMENT_BUILD_SESSIONS`
default to ON; Sessions requires Archive. Disable both for Core-only, or just
Sessions for Core plus Archive. Tests default to ON for a standalone configuration
and OFF when embedded. ToyLisp follows its own `BUILD_TESTING` setting. C++17 and
MOC requirements are target properties, leaving the host's compiler defaults intact.

From the ToyLisp root, the current workstation can build the library independently:

```bash
cmake -S libs/multidocument -B build/multidocument -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr
cmake --build build/multidocument
ctest --test-dir build/multidocument --output-on-failure
```

The three lower suites, build-tree matrix and new installation suite pass in
static and shared configurations (5/5 CTest suites each). Core-only (3/3) and
Core plus Archive (4/4) pass without QtGui; Core-only also needs no QuaZip.
The consumers exercise value validation, archive roundtrips and current session
snapshots/undo. Both full application builds (`build`, `cmake-build-debug`) succeed,
all 29 root CTest suites pass, and the separate Qt-free Sanskrit suite passes.
Atomic saves and local TCP tests were run outside the restricted sandbox where needed.

Stage 1.4 completed the historical [K01–K11 kernel acceptance](multidocument/library-acceptance.md).
Stage 2.6 extends the same explicit runner to Core/Archive/Sessions/Render/Widgets,
Debug/Release, static/shared and tests ON/OFF: 40 builds, with 104 passing CTest
suites across twenty tests-enabled builds. The other twenty disable Qt Test.
Network is disabled throughout; Widgets only runs in the full configuration.
Core-only has no QtGui/QuaZip, Archive no QtGui and Core+Render no Archive/Sessions/
Widgets/QuaZip. Matrix files and per-phase logs stay under
`build/multidocument/tests/acceptance matrix/`, including a space in the path.

```bash
cmake -DMATRIX_PARALLEL=4 -P build/multidocument/tests/acceptance-matrix.cmake
```

The runner is generated when library tests are enabled and is intentionally not
a CTest entry, avoiding recursive matrices. MATRIX_CONFIGURATIONS/MATRIX_COMPONENTS
select subsets and MATRIX_ROOT changes the output directory; subsets are not full
acceptance. summary.cmake records counts and successful cases. Build-tree consumers
inherit the tested library type; installed consumers repeat component lookup,
reject incompatible versions, check dependency errors and compile public headers
individually. The production library API/implementation is unchanged from 2.5.
The [2.6 acceptance](multidocument/library-acceptance-2.md) records the new full run.

For a local installation, without writing to system directories:

```bash
cmake --install build/multidocument --prefix "$PWD/build/multidocument-install"
```

Other applications can then use
`find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Sessions)` and link only
`MultiDocument::Sessions`, with that prefix and their Qt/QuaZip prefixes in
`CMAKE_PREFIX_PATH`. No components means Core only; Archive and Sessions import
their lower dependencies. Core lookup never searches QtGui or QuaZip, including
from a full installation. Static Archive finds QuaZip for linking; shared Archive
does not expose that development dependency. Runtime dependencies remain separate.
Separate target exports and relative GNUInstallDirs paths allow prefix relocation.
Public headers are installed explicitly; `_p.h` and ToyLisp headers are excluded.

The package and header version is 0.1.0; generated `version.h` supplies numeric,
major/minor/patch and string macros. Package matching uses SameMinorVersion,
with a major.minor shared SOVERSION during development. The installation tests
move the prefix before building external consumers, compile each public header
alone, compare versions, test repeated component lookup and required/optional/
unknown component failures, and scan installed metadata for source/build paths.
They install only under the test build directory.

C++17, Qt 5.15.13 and the version-1 ZIP format, including the historical
`toylisp-multidocument` identifier, are retained. The historical initial Sanskrit
CSS now belongs to the ToyLisp application template; the general template is neutral.
Linux static/shared installation, consumer checks and the final 1.4 matrix are
complete. Windows and macOS are unverified. Qt 6 comes
later. Concrete composition and complete widgets belong to the library since 2.5.
ToyLisp integration, Sanskrit policy and editor/job services stay application-side.

Stages 2.1–2.5 implement the [renderer contract](multidocument/renderer-contract.md),
[context-aware source extensions](multidocument/source-extensions.md) and
[neutral/application profiles](multidocument/profiles.md) and
[editor factories/adapters](multidocument/editor-factories.md) and
[complete widgets/options/local storage](multidocument/widgets.md).
The optional `MultiDocument::Render` target links only Core and QtGui, independent
of Archive/Sessions/QuaZip. `MULTIDOCUMENT_BUILD_RENDER` defaults to OFF and
provides the concrete HtmlRenderer and ImageDecoder when enabled. ToyLisp enables
it explicitly. A full installation with Render/Widgets has thirty public headers.
Core-only requirements remain unchanged.
Installed consumers can request `find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Render)`.

`Renderer::render()` accepts a borrowed immutable `RenderRequest`, builds a local
result and preserves the caller's previous output on failure or malformed results.
`RenderResult` owns its detached QTextDocument and all required resource state;
its document and metadata outlive the renderer/snapshot. Source spans, diagnostics,
mappings, references and general parser nodes are neutral library types.
The renderer enforces package-only resource loading, including Qt image fallback;
the base checks its validation promise.

`SourceParser` belongs to Render and has no Editor/block-helper dependency. Its
optional SourceExtensions list prepares a reader once per source. Only active
text invokes readers; HTML attributes/comments/raw text, pre/code and Markdown
code stay literal. Recognized fragments own their data, become opaque nodes and
later produce HTML. Invalid readers/ranges and errors preserve previous outputs.
Generated HTML undergoes package resource preflight without activating own source
tags or further extensions.

`renderprofile.h` adds RenderProfile (source extensions, optional ParagraphClassifier,
base CSS, optional defaultFont). The default has no application/script rules. Automatic text paragraphs
can receive classes from decoded visible text, extracted with resource loading
blocked; explicit HTML, lines and Markdown keep their existing handling. Profile
CSS stays below user styles and undergoes package reference checks.
`HtmlRenderer` and the public in-memory ImageDecoder now belong to MultiDocument::Render.
Composer, CandidateDocument and package implementation headers are private in
`libs/multidocument/src/render/`; no toylisp_multidocument_render target remains.

`toylisp_multidocument_syntax` contains only saved evaluation blocks, locateBlock
indexing and literal default formatting, and privately links toylisp_editor_blocks.
ToyLispSourceExtension optionally owns an EvaluationOutputRenderer for saved output;
without one it knows no Sanskrit. The separate `toylisp_multidocument_profile`
target contains `src/multidocument/sanskrit/`: SanskritReportRenderer,
SanskritSourceExtension, SanskritParagraphClassifier and SanskritProfile. It uses
existing saved reports without the Sanskrit service library or any jobs/network.
ToyLispRenderer is an HtmlRenderer selecting SanskritProfile::rendering(). The
ToyLisp host options select it and share it across all views.

Core provides DocumentTemplate with ordered ObjectInput values, selected main/CSS
paths and transactional MultiDocument::create() with fresh UUIDs. ObjectInput now
belongs to documentobject.h, still available to session imports. MultiDocument()
and plainTextTemplate() create neutral main.txt/style.css defaults. The application
SanskritProfile adds exactly the historical Devanagari CSS line. The extra
MultiDocumentSession(initialDocument) constructor starts unsaved with no file/text
undo entries; ToyLisp host options use SanskritProfile::newDocument(). Loading
archives never applies templates or rewrites stored source/CSS bytes. Existing
format, jobs, undo, navigation and reading-state contracts remain in place.

MultiDocument::Widgets now contains the complete MultiDocumentEditor, OverallView,
ImageView, file actions/navigation, display persistence and editor factories.
MULTIDOCUMENT_BUILD_WIDGETS defaults OFF and requires Sessions, Render and Qt Widgets;
it has no Network/ToyLisp dependency. Private widget state and schema/navigation
headers are not installed. SourceEditorFactory::create() prepares the existing plain
layout and validates build() results against the actual document, content and parent.
SourceEditorAdapter owns the widget, borrows its incarnation and provides activation,
cancellation and zoom. ObjectView owns the adapter, retaining editors through file
history and freeing discarded redo branches. No source text is copied or initialized.

The general MultiDocumentEditor constructor needs no registry: it defaults to
PlainTextEditorFactory, HtmlRenderer and a neutral initial document. Its active/text
editor APIs expose QPlainTextEdit; adapter APIs include hidden incarnations. Navigation
and local restore use the common widget/adapter interface.
MultiDocumentEditorOptions selects initial data, ArchiveStore, renderer, factory,
optional LocalStateStorage and viewFont. ToyLisp assembles its defaults through
toylisp::multiDocumentEditorOptions() in toylispeditorfactory.cpp; the old registry
constructor is removed.
ToyLispEditorAdapter delegates to the existing Editor; MultiDocumentTab bridges those
adapters into the unchanged application DocumentTab/MainWindow command/job contract.
Editor evaluation/macro generation checks remain unchanged. Core/Archive/Sessions/
Render gain no Widgets dependency.

The neutral widget writes no local metadata unless storage is supplied explicitly.
SettingsStateStorage takes an organization/application or filename/format. ToyLisp
selects its historical settings namespace and key scheme, keeping existing display
profiles readable. Save errors in this local store produce nonmodal diagnostics and
do not fail successful ZIP saves. The host calls saveDisplayState() only after
accepted close; successful archive saves capture it automatically. Widget file
undo/redo icons are bundled under :/multidocument/icons/ and tested in static and
shared consumers. General fonts use Qt defaults; ToyLisp supplies DejaVu Sans 12
through its options and Sanskrit RenderProfile::defaultFont.

For an independent complete widget build (from the repository root):

```bash
cmake -S libs/multidocument -B build/multidocument-widgets -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr -DMULTIDOCUMENT_BUILD_RENDER=ON -DMULTIDOCUMENT_BUILD_WIDGETS=ON
cmake --build build/multidocument-widgets
ctest --test-dir build/multidocument-widgets --output-on-failure
```

Both application builds and all 29 root CTest suites pass. Independent full-component
Widgets builds pass statically and shared at 9/9 suites each, including installed
complete editor consumers, external factory subclasses, all 30 public headers,
component dependencies and relocation. The new neutral widget suite has eight Qt
checks, the extended Render contract suite thirteen. Core-only still passes 3/3
without QtGui/QuaZip/Widgets; Core+Render static/shared each pass 5/5 without
Archive/Sessions/Widgets/QuaZip. Stage 2.6 completes the joint acceptance: installed consumers combine external
editor/render policies, and two text/HTML workflows exchange an edited archive
between neutral and ToyLisp widgets without changing IDs, CSS or binary payloads.
The full matrix now includes Render/Widgets and repeats the kernel configurations.
Windows/macOS and Qt 6 remain unverified. The library extraction stages are complete;
a standalone example application and publication remain later work.

## Current capabilities

- File, Edit, View, Actions, Sanskrit and Macros menus; bundled New, Open and Save toolbar icons.
- Movable, closable editor tabs, a narrow right-hand tools placeholder, and a
  full-width bottom Output tab. Both boundaries can be resized with splitters.
- UTF-8 text files, Save As, modified indicators and save/discard/cancel prompts.
  Saves use `QSaveFile` for atomic replacement. Invalid UTF-8 is rejected.
- MultiDocument tabs alongside text tabs, with object/role/size/modified listings,
  atomic ZIP load/save, full existing text subeditors and image viewing.
  Local buttons and the file-list context menu create/import/export, rename,
  delete/replace and select the main document or stylesheet. Curved file undo/redo
  buttons have no shortcuts; Ctrl+Z remains text undo. Deleted/replaced editors
  retain their state for file undo, while cancelled jobs stay cancelled.
  Audio and opaque bytes can be managed and exported; audio playback remains
  unavailable. Overall view displays the main document with includes, CSS,
  images and stored verse reports. Links navigate through content, anchors,
  images and files with global Back/Forward actions. Local settings restore the
  last available display after close without rewriting the ZIP just for viewing.
- CRLF files retain CRLF when saved; new files use LF. Mixed endings in edited
  texts are normalized. Untouched MultiDocument objects retain their exact bytes.
- Qt's Fusion widget style, with Segoe UI requested at 9 points for the application
  and DejaVu Sans Mono at 12 points for editors. Qt substitutes an available font
  if needed.
- Per-tab text zoom with Ctrl+mouse wheel: 5% per notch, with fractional sizes for
  fine wheel and touchpad input, limited to 1–96 points. View → Normal Size (Ctrl+0)
  restores 12 points in the current editor. Tabs start at normal size; zoom is not
  saved with files or retained after closing a tab. Tab stops remain four spaces
  wide. Zoom preserves text, selections, modified state and undo/redo history.
- View → Line Wrap and the checkable toolbar button toggle visual wrapping in the
  current editor tab. Qt prefers word boundaries and breaks within words that are
  too wide. New and reopened tabs start with wrapping off.
- Text editors with undo/redo, clipboard operations, select all and
  case-sensitive find/replace (including Replace All).
- Matching `()`, `[]` and `{}` highlighting at or immediately before the cursor.
  Unmatched brackets are marked. Matching is textual, including inside strings
  and comments; language-aware highlighting is future work. A `QSyntaxHighlighter`
  caches bracket positions in each text block. Cursor movement searches this
  metadata without copying or scanning the document text. Highlight updates are
  coalesced until the next event-loop turn, after edited blocks have been updated.
- Arithmetic evaluation with a shared session across all editor tabs.
- Asynchronous Sanskrit lookup through Cologne C-SALT, with Devanagari input,
  German/English results and lookup of inflected forms through a separate
  Cologne service. Each meaning starts with its matched headword/base form.
- Sanskrit verse analysis through Dharmamitra with Padapāṭha, grammatical
  tags and short Cologne Monier-Williams glosses.
- A development evaluator for testing Devanagari/SLP1 transliteration locally.
- Asynchronous Python text macros selected in the toolbar, including a local
  Devanagari-to-IAST example. A shared interpreter retains common initialization
  between calls; a macro replaces the current selection in one undo step.
- A **Macro** evaluator (`==macro`) runs the selected Python macro on an evaluation
  block. The bundled **sanskrit_lookup** and **sanskrit_verse** macros implement
  Sanskrit word lookup and verse analysis entirely in Python, with PWG/MW results.
  The existing C++ Sanskrit evaluators remain active for comparison during migration.

The right-hand Tools tab is deliberately a placeholder. Identity, Lisp and
Macaulay2 evaluators, configurable font families/default sizes, and additional
helper views are planned, not implemented. Lisp is intended to become the primary
default evaluator later.
The separate Lisp500 command-line interpreter described below is implemented;
it is not yet connected to the editor's evaluator registry.

## Evaluation blocks

Enter the following, then press Return at the end of `==`:

```text
>>
x = 3
x * (x + 1)
==
```

The editor inserts the result directly into the document:

```text
>>
x = 3
x * (x + 1)
==
12
##
```

`>>` and `##` must occupy their own lines in column one. An evaluation line
starts with `==` in column one. Bare `==` uses the global default selected in
the toolbar. `==arith` explicitly selects arithmetic; unknown evaluator names
produce an error, so `==lisp` is reserved but is not executable yet.
`==sanskrit` explicitly selects the Sanskrit lookup. `==test` selects the
development evaluator. `==macro` runs the currently selected Python macro.

Return without modifiers at the end of an evaluation line evaluates all text
between the nearest preceding `>>` and that line, excluding the markers.
Opening files, pasting text and typing Return elsewhere do not evaluate anything.
A missing start marker reports a diagnostic without modifying the document.

Block lookup traverses the document's text blocks starting at the evaluation
marker, without copying or splitting the entire document. Only the surrounding
input and output region is visited; missing markers can still require a search
to the beginning or end of the document. Non-breaking spaces and soft line breaks
retain their plain-text interpretation during evaluation.

An existing result through the next standalone `##` is replaced. The search
stops at the next standalone `>>`. If no closing marker exists before that
boundary, the new result and `##` are inserted without deleting following text.
Markers remain freely editable. Generated output and errors are saved as ordinary
text. A complete result insertion/replacement is one undo operation. Undo changes
the document only; it does not roll back evaluator variables.

Errors appear in the result block and in the Output tab. The Output tab keeps
up to 2,000 lines of diagnostic text. Successful results appear in the document.

## Python text macros

Choose a macro in the toolbar and click **Run Macro** to replace the selected
text in the current editor tab. The button is disabled without a selection or
while that tab already has a pending macro. Macros use the Python interpreter
configured under **Macros → Python Interpreter…**; this shares the executable
setting with verse analysis. All tabs share one macro process, separate from the
Sanskrit worker. It starts on the first macro request and remains available for
later calls. Requests run one at a time, with up to 16 waiting requests. A blank
interpreter setting disables both features. Changing it stops the macro process
and fails its pending requests; the next request uses the new interpreter.

### Macro evaluator and Sanskrit macros

Choose a macro in the toolbar and press Return at the end of `==macro`:

```text
>>
कुटुम्बकम्
==macro
```

With **sanskrit_lookup** selected, this performs the Python word lookup. With
**sanskrit_verse** selected, a block can instead contain a verse such as
`कर्मण्येवाधिकारस्ते मा फलेषु कदाचन`. Select **Macro** as the default evaluator
to use bare `==`. No text selection is needed for block evaluation. The result
replaces the region between the evaluation marker and `##` using the usual block
boundaries and one undo step. Macro exceptions appear in that result region and
the Output tab. Empty strings produce an empty result block.

These two macros use only the Python standard library, including their own
transliteration, Cologne HTTP/TEI processing and Dharmamitra integration. They
need internet access for provider calls, but no Gemini, Ollama, `requests` or
`indic-transliteration` installation. The word macro accepts one Devanagari word;
the verse macro converts Devanagari text to IAST for Dharmamitra. Both use the
saved **Sanskrit → Result Language** selection: German PWG or English MW.
The verse macro retains Padapāṭha and grammar when dictionary requests fail.

`==sanskrit`, `==sanskrit-verse` and their default-evaluator entries continue to
use the existing C++ implementation. Its source and tests remain in the project
for comparison. In particular, the old verse evaluator continues to use MW
independently of the language setting; the new verse macro respects that setting.
The interpreter menu has moved to **Macros**, preserving the saved interpreter
path and using it for both the macro worker and the separate legacy verse worker.

Macros can read the captured application settings without changing `macro(txt)`:

```python
from macro_context import get_context

def macro(txt):
    context = get_context()
    # result_language is "de" or "en"; dictionary is "pwg" or "mw".
    return context["dictionary"] + ": " + txt
```

The bundled `macro_context` module is independent of the editable runtime and
optional SDKs. `get_context()` returns a read-only mapping for the current request;
call it inside each invocation, including from cached helpers. The macro file
path and context are captured when the request is submitted, including queued
requests. Changing the selection or language later does not retarget those jobs.
Selection macros and block macros share one process, runtime, serial queue and
one-pending-macro-per-tab limit. Escape, changed blocks, tab closure and interpreter
restart cancel block macros through the regular evaluator cancellation mechanism.

### Writing and running macros

Add Python files directly under `src/macro/python/`. For example, `foo.py`
appears as **foo** in the alphabetically sorted list and must define:

```python
def macro(txt):
    return txt.upper()
```

The input and return value are Python strings; selection line breaks are passed
as `\n`. An empty return string deletes the selection. The file list refreshes
whenever the combo box opens, preserving the selected macro if it still exists.
Each invocation reads the current Python source, so edits and new macros require
no application rebuild or restart. The macro directory is resolved from the
source tree at CMake configuration time, independently of the working directory.
Keep that directory available when running this development build; rebuild after
moving the source tree. Macros may import helper modules from their directory;
imported helpers remain cached until the macro interpreter restarts.

Shared initialization belongs in `src/macro/macro_runtime.py`, outside the
selectable macro directory. This editable module includes a general place for
shared helpers and the Gemini example:

```python
from google import genai

client = genai.Client()
```

A macro can use the same client across successive calls and editor tabs:

```python
from macro_runtime import client

def macro(txt):
    # Use client here when adding a Gemini operation.
    return txt
```

The runtime module is initialized on its first explicit import, once per
interpreter. Macros that do not import it, including **devanagari_iast**, do not
require Gemini. For the example, install `google-genai` in the configured Python
environment and make credentials such as `GEMINI_API_KEY` or `GOOGLE_API_KEY`
available in ToyLisp's inherited environment. Keep credentials out of source.
The current checked-in runtime also imports `ollama.Client` and creates `client_o`
for the local Ollama endpoint. Using this runtime unchanged therefore requires
both `google-genai` and `ollama`, including when the selected macro uses only
the Gemini `client`.
See the [Google Gen AI SDK documentation](https://googleapis.github.io/python-genai/)
for authentication options. Initialization errors are reported as macro errors.

Use **Actions → Restart Macro Interpreter** after changing the runtime or other
imported helpers. This stops the process and cancels its running and waiting
requests without replacing any editor text. The next macro starts a fresh process;
the runtime is initialized again when imported. Python bytecode writes are disabled
for the macro worker so quick source edits are read again after restarting.

The UI stays responsive during processing. Results belong to the original tab
and selection, even after switching tabs or moving the cursor. Edits before or
after the captured selection remain possible; editing the captured text cancels
the macro, including when that edit is later undone. Closing the tab or pressing
Escape cancels its pending work. Queued macros are removed before execution. A
macro already executing is allowed to finish and its result is discarded, preserving
the interpreter and shared objects; later requests wait for that call to finish.
Use the restart action to stop such a call immediately. Closing the application
stops the worker before the save prompts. Delayed completion does not move the
cursor to the original selection.
Errors appear in the Output tab and status bar without changing the selected text.
An unchanged return string leaves the document and undo history untouched.
Undo changes document text only, not shared Python state or external API calls.

The shared macro process transport enforces a five-second startup limit, a 360-second
request limit and a 256 KiB limit per UTF-8 JSON protocol message, including its
escaping and metadata. Oversized selections/results and timeouts report an error
without partial insertion. Python exceptions, missing `macro(txt)` functions and
non-string return values also preserve the text. Macro `print()` output is routed
to the process diagnostics; stdout remains reserved for the protocol. A normal
Python exception keeps the interpreter available. A crash, timeout or invalid
protocol response stops the process and fails pending requests. The next request
starts a fresh interpreter; failed requests are not retried automatically.

The bundled **devanagari_iast** macro uses `indic_transliteration.detect.detect`
for script detection and `sanscript.transliterate` for IAST conversion. Install
`indic-transliteration` in the configured interpreter. It retains every existing
line and inserts the transliteration directly below each qualifying line:

```text
नमस्ते
namaste
रामः
rāmaḥ
```

A qualifying line contains at least one Devanagari letter and otherwise only
Devanagari characters, spaces, tabs or punctuation. Blank lines, lines with Latin
or other-script letters, and lines containing ASCII digits are left unchanged.
Devanagari digits and danda punctuation are allowed. Existing line endings and
trailing newlines are retained. Repeating the macro inserts another IAST line
after each qualifying Devanagari line.

### Gemini translation, analysis and glossaries

Four selectable files under `src/macro/python/` import the shared `client` from
`macro_runtime` and call `client.models.generate_content`:

- `gemini-translate-text.py` requests literal and idiomatic German translations.
- `gemini-analyze-text.py` requests sandhi segmentation where possible, Devanagari
  and IAST forms, grammatical analysis, both translations and explanations. Its
  prompt asks for uncertainty to be marked and word forms not to be invented;
  these are model instructions, not a validation step.
- `gemini-make-glossar.py` interprets lines beginning with `:` as plain Latin
  spellings followed by German glosses. The prompt requests matching Sanskrit
  words, restored IAST diacritics and preserved German meanings. It asks for
  final `m` to be represented with anusvāra and for IAST to reflect that spelling.
- `gemini-make-verb-glossar.py` reads `:` lines with a slash marking the root,
  a Roman-number verb class, third-person singular present, an optional past
  participle and German meanings. It requests a single expanded entry per input
  line, with Devanagari and IAST forms, class, present and past participle.

Each macro returns `text + "\n" + response.text`. Selection replacement therefore
retains the original input and appends the answer within one text undo operation.
Block evaluation passes the same input to the macro and stores its entire returned
string as output. The source and response remain ordinary text; their formatting
and linguistic correctness are not validated. These prompts are German and do not
read `macro_context`, so PWG/MW result-language changes do not switch their language.

The current sources configure `model="gemini-3.5-flash"`.
Prompts and model strings are editable in the individual macro files. Their edits
are read on the next invocation; shared-runtime edits require restarting the macro
interpreter. `gemini-all.py` is also selectable, but currently assigns several
prompts in sequence and submits only the final glossary prompt. It does not run
the four operations as a pipeline; the introductions document the four explicit
macro names instead.

The unmodified runtime requires `google-genai` and `ollama` in the interpreter
selected under **Macros → Python Interpreter…**, plus Gemini credentials in the
application's inherited environment. Gemini macro bodies call the Google client;
they do not call `client_o`. Credentials belong outside source files. Requests send
the input to the configured cloud service; returned analyses, translations and
inflected forms need normal linguistic review.

The [saved glossary example](examples/gemini-glossaries.txt) is an unchanged copy
of the contributed `otter-4.txt`, containing original lists and generated replies
for both glossary types. Its [desktop screenshot](images/gemini-verb-glossary.png)
is also copied unchanged. They illustrate actual saved output and are not
linguistic regression expectations. The [image provenance](images/README.md#gemini-glossary-example)
records their source. Documentation checks use these saved files without SDK
initialization, credentials, provider calls or any retry of the original requests.

## Sanskrit lookup

Enter one Devanagari word and press Return at the end of `==sanskrit`:

```text
>>
गच्छति
==sanskrit
```

Choose **Sanskrit → Result Language → German (Petersburg)** or **English
(Monier-Williams)**. This global setting applies to every tab and is saved in
Qt's application settings; German is the initial choice. It selects C-SALT's
PWG or MW dictionary, whose contents and sense divisions differ. The toolbar's
**Sanskrit Lookup** default also allows bare `==`; the startup default remains
Arithmetic.

Devanagari is converted to SLP1 internally. The evaluator searches the entered
word and asks Cologne's MW Inflected Forms service for possible base forms and
verbal roots. Each distinct candidate is searched in the selected dictionary.
Thus `रामेण` can lead to `राम`, `गच्छति` to `गम्`, and `भवति` to `भू` as well
as nominal analyses. Direct matches do not suppress morphological alternatives.
For `कुटुम्बकम्`, Cologne returns `कुटुम्बक`, not `कुटुम्ब`. The MW adapter
also searches `re_headwords_slp1` when a main-headword search is empty, then reads
only the exact matching TEI subentry. PWG's leading, unnumbered `dass.` definitions
inherit the preceding source record: its number is searched in `xml`, and the
response must contain that exact `tail/L` number. Inherited meanings explicitly
name the source headword, e.g. `कुटुम्बक — wie कुटुम्ब: Hausstand, …`.
Each extracted meaning occupies one line, prefixed by the matched headword,
for example `गम् — gehen, sich bewegen; …`. Input stays unchanged; results use
the dictionary's wording without automatic translation or a language model.

Input accepts one word of at most 128 Unicode code units, with standard Sanskrit
letters, vowel signs, virama, anusvara, visarga, chandrabindu and avagraha.
Whitespace around the word is ignored. Vedic accent input, nukta letters, OM,
multiword input, compound splitting and sentence-level sandhi are unsupported.
For example, `वसुधैव` combines `वसुधा` and `एव`; look up those components
separately. Preserve vowel length and a final virama: `दूरतस्` has the PWG
meaning “aus der Ferne her”, while `दूरतस` includes a final vowel and is a
different lookup. Likewise, `भु` and the root `भू` are distinct inputs.
Use a system Devanagari keyboard/IME or paste text; font fallback needs a suitable
font such as Noto Sans Devanagari. Morphology coverage depends on Cologne's tables;
an unmatched form does not establish that a Sanskrit word is invalid.

The editor stays usable while requests run; the status bar shows their count.
Existing output remains until the finished result replaces it in one undo step.
Changes to the input, marker or existing output cancel the affected request;
unrelated edits may proceed. Re-evaluation supersedes the old request for that
block, and closing a tab cancels its requests. **Sanskrit → Cancel Pending
Work in This Tab** (Escape) also cancels them and the tab's macro. Delayed completion does not
move the cursor to the result. Running requests retain their original language.

No matches, network errors and malformed responses are distinguished. On partial
failure usable meanings remain, accompanied by an explicit incomplete-lookup
diagnostic. If morphology identifies a base form but the dictionary has no usable
meaning, the result names the recognized base form instead of reporting that no
base form was found. Requests have a 20-second timeout and 4 MiB response limit.
More than 16 derived candidates or a full 20-entry response reports a limit rather
than silently truncating results. PWG predecessor references are limited to four hops
per chain and 16 reference requests per evaluation; failures retain other meanings.
Opening and saving files never initiate requests.

Providers: [C-SALT](https://cceh.github.io/c-salt_sanskrit_data/) serves JSON at
`https://api.c-salt.uni-koeln.de/dicts/{pwg,mw}/restful/entries`;
[MW Inflected Forms](https://www.sanskrit-lexicon.uni-koeln.de/scans/csl-inflect/web/index.php)
uses a separate `getWord.php` endpoint returning HTML summary links.
The adapter reads those URLs without executing HTML or JavaScript.
The C-SALT REST/GraphQL search itself is not a general lemmatizer; morphology
comes from the separate, table-based
[csl-inflect project](https://github.com/sanskrit-lexicon/csl-inflect).
Finding a stem there does not guarantee a standalone C-SALT dictionary entry.

Dictionary adapters read the TEI-XML body instead of trusting MW's incomplete
flat `sense` array. PWG extracts leading italic glosses in the first numbered
meaning group; MW extracts leading sense text and skips paradigms where the TEI
marks an infinitive gloss. Examples, citations, embedded run-on entries and later
PWG derivations are omitted conservatively; a targeted MW subentry lookup reads
only that subentry's senses. This is an abbreviated lookup;
unusual markup may need adapter updates. No cross-request cache, authentication
or additional API providers are implemented yet.
PWG sub-senses whose initial label is encoded separately are supported, including
`वसुधा` → “die Erde; Land, Reich”. If a homonymous entry is unsupported or
malformed, usable meanings from the other entries remain visible with an
incomplete-lookup diagnostic; the unsupported entry does not discard them.

## Sanskrit verse analysis

Install `requests` and `indic-transliteration` in a Python 3 environment and
enter its executable under **Macros → Python Interpreter…**. Enter an absolute
path or a path starting with `~/`. ToyLisp saves the path and applies it
immediately. The same setting is used by Python text macros; a blank setting
disables verse analysis and macros. Changing the interpreter also resets the
shared macro process and its runtime objects.

Use `==sanskrit-verse` or select **Sanskrit Verse (Dharmamitra + MW)** in the
default evaluator list.

```text
>>
कर्मण्येवाधिकारस्ते मा फलेषु कदाचन
==sanskrit-verse
```

The bundled Python dispatcher transliterates the text to IAST and sends it to
Dharmamitra's online tagger. ToyLisp formats the returned word forms and tags
as Padapāṭha and grammar, then looks up distinct recognized lemmata in Cologne's
MW dictionary. The verse evaluator uses English MW independently of the
word lookup's language setting. It shows up to two extracted dictionary glosses
per lemma with an ellipsis for further glosses. The grammar display formats
the supplied features and shows empty tags as `Unspecified`. MW queries use
the supplied lemmata transliterated to SLP1.

One asynchronous Python process starts at launch when configured and is reused
across tabs. It processes one analysis at a time. Cancelling an active analysis
discards its reply. A worker failure or timeout fails pending requests, and a
later evaluation starts the worker again. A request supports up to 4,000 input
characters and 64 analyzed words, with a 40-second worker deadline once sent.
Dictionary failures preserve the analysis and available glosses.

## Sanskrit C++ library

`src/sanskrit` contains a C++17 library for use in ToyLisp and other programs.
The `sanskrit` target exposes `sanskrit::Sanskrit` and the abstract
`sanskrit::SanskritService` through `sanskrit/sanskrit.h`. Public inputs and
results use UTF-8 and standard C++ types. The target uses utf8proc internally.

- `transliterate` works locally on words and whole texts in Devanagari, IAST
  and SLP1. It preserves whitespace and punctuation outside recognized Sanskrit
  letters and marks. It supports the classical repertoire, including vowel
  length, virama, anusvāra, visarga, candrabindu and avagraha.
  `transliterateWord` checks the stricter single-word repertoire used for
  dictionary queries.
- `lookupDictionary` searches a word in PWG or MW, with optional base forms.
  `lookupHeadwords` searches a batch of exact SLP1 headwords. Results separate
  meanings and their sources, recognized base forms and diagnostics.
- `analyze` returns unsandhied forms, lemmata and grammatical features.
  `analyzeWithGlosses` looks up distinct recognized lemmata in the selected
  dictionary and preserves analysis and available glosses on partial failure.

The optional `sanskrit_qt` target provides `SanskritServiceQt`, using Qt Core,
Qt Network and the bundled Python dispatcher for the online operations. Provide
that backend or an implementation of `SanskritService` when constructing
`Sanskrit`. Keep the backend alive until the requests are done. Retain each
returned `Request` until its callback runs. Cancelling or destroying the
handle suppresses completion and stops follow-up work. Start and cancel
operations on the backend's execution context. The Qt implementation uses the
event loop of the thread that created it, including for local validation errors.

To embed the library from a CMake project, use `add_subdirectory` on
`src/sanskrit` and link to `sanskrit`. Set `SANSKRIT_BUILD_QT_SERVICE=ON`
and link to `sanskrit_qt` if using the Qt backend. To build and test the
Qt-free target separately:

```bash
cmake -S src/sanskrit -B build/sanskrit-core -DBUILD_TESTING=ON
cmake --build build/sanskrit-core
ctest --test-dir build/sanskrit-core --output-on-failure
```

Connected translation of sentences and verses through this C++ API is planned.
The separate Gemini text macros already provide translation drafts.

## Development evaluator

The **Test** evaluator provides a place to try features during development. It
currently accepts one Devanagari word using the same input rules as the Sanskrit
lookup. Enter a word and press Return at the end of `==test`:

```text
>>
गच्छति
==test
```

The first result line is the SLP1 spelling (`gacCati`). The second line is the
Devanagari spelling obtained by converting that SLP1 back (`गच्छति`). Both
conversions run locally. Invalid input produces an error in the result block.
Selecting **Test** as the default evaluator in the toolbar also allows bare `==`.

## Arithmetic session

Arithmetic supports decimal numbers (decimal point, optional scientific notation),
`+`, `-`, `*`, `/`, unary signs, round parentheses and standard operator precedence.
Calculations use `double`; output uses up to 15 significant digits. Variable names
match `[A-Za-z_][A-Za-z_0-9]*`. Use `name = expression` for assignment.

There is one statement per line; blank lines are ignored. The last statement's
value is returned; an empty block returns empty output. Comments, functions,
strings, exponentiation and semicolon-separated statements are not supported.
Division by zero, unknown variables, malformed syntax, non-finite results and
excessive nesting are errors, reported relative to the input block's line numbers.
A failed block commits none of its assignments.

Each evaluator owns one environment for the entire application, not one per
editor. Assigning `x` in one tab makes it available in every other tab using
arithmetic. Closing a tab does not reset the session. Sessions exist only for the
application lifetime and are not restored by opening saved files. Future evaluators
will have separate environments, with overrides using the same shared session.

## Build and run

The application requires CMake 3.16+, a C++17 compiler, Qt 5.15.13+ with
Widgets/Network, QuaZip 1.4+ for Qt5, and Qt Test when tests are enabled.
QuaZip needs zlib development files. Install utf8proc
development files, for example `libutf8proc-dev` and `pkg-config` on Ubuntu.
CMake finds utf8proc through its CMake package or the `libutf8proc`
pkg-config module. Add a custom installation prefix to `CMAKE_PREFIX_PATH`
when needed. The current verified development toolchain uses CMake 3.28.3,
GCC 13.3, Qt 5.15.13 and QuaZip 1.7.2 on Linux. Earlier revisions also used
Qt 5.15.2; it is below the current minimum. HTTPS requires a TLS runtime compatible
with the Qt build and a working certificate store. Qt's SVG image plugin is
needed for toolbar icons.

QuaZip is discovered through its `QuaZip-Qt5` CMake package; builds never
download it automatically. On this machine it is installed locally in the
ignored `build/dependencies/quazip-qt5` directory. See the
[setup instructions](multidocument/dependencies.md) before configuring a
fresh checkout or after deleting that directory.

On the current development machine:

```bash
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" \
  -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=ON
cmake --build build
./build/toylisp
```

The current machine's kit is built from the official Qt 5.15.13 sources and
installed under `/home/juergen/Qt/Qt5.15.13`. Its Qt libraries and plugins are
independent of Ubuntu's Qt installation. It includes the desktop modules, SVG,
QML/Quick, Designer/Linguist, Wayland and Multimedia, with shared release
libraries and separate debug information. Non-Qt runtime dependencies such as
OpenSSL 3 remain system libraries. No system packages were installed.

Sources, build directories and locally unpacked non-Qt development dependencies
live under `/home/juergen/Qt/Sources/Qt5.15.13`, `Builds/Qt5.15.13` and
`BuildDependencies/Qt5.15.13`, respectively. Build recipes, source checksums and
Linux compatibility patches are retained there; the kit's `README.md` documents
its configuration and rebuild commands. For command-line development:

```bash
source /home/juergen/Qt/Qt5.15.13/activate.sh
```

The workstation's `.bashrc` now sources this script in new interactive terminals;
its previous version was backed up before replacing the old Qt PATH entry.
WebEngine is excluded from this desktop kit.

The older `/home/juergen/Qt/5.15.2/gcc_64` kit is retained, but expects OpenSSL 1.1
and cannot perform HTTPS with this machine's OpenSSL 3. Never disable certificate
checks to work around a TLS mismatch.
On another machine, point `CMAKE_PREFIX_PATH` to its Qt5 installation, or omit
it if Qt is already discoverable by CMake. No qmake invocation is required.
For a multi-configuration generator, use `--config Debug` when building and
`-C Debug` when running CTest. Windows requires a matching compiler/Qt kit and
Qt runtime deployment (for example with that kit's `windeployqt`).

## CLion and Qt selection

Each CMake build directory has its own cached Qt selection. The local
`cmake-build-debug` build has also been configured and rebuilt against Qt 5.15.13.
The local Debug profile and Qt tool/QML paths have been updated in `.idea`.
For other profiles or projects, open **Settings → Build,
Execution, Deployment → CMake**, select **Debug**, and add this to **CMake options**:

```text
-DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;/home/juergen/projects/toylisp/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr
```

Use **Tools → CMake → Reset Cache and Reload Project** after changing Qt kits,
then build and run the `toylisp` target with the Debug profile. Updating the
prefix alone can leave old `Qt5*_DIR` cache entries pointing at Qt 5.15.2. From
the command line, retain other settings while clearing just those entries with:

```bash
cmake -S . -B cmake-build-debug -U 'Qt5*' \
  -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" \
  -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr
cmake --build cmake-build-debug
```

Keep compilation, linking and runtime Qt libraries from the same kit. The private
Qt kit lives outside the project, so cleaning either ToyLisp build directory
leaves it available for this and other projects. See
[CLion CMake profiles](https://www.jetbrains.com/help/clion/cmake-profile.html).

## Tests

```bash
ctest --test-dir build --output-on-failure
```

`toylisp_multidocument_tests` uses QCoreApplication, without QtGui/Widgets.
It covers M01/F01–F03: initial objects, stable IDs, selection/rename invariants,
transactional manifest parsing and model changes, format/type/selection errors,
Unicode paths, relative resolution, file/directory collisions and size limits.
It no longer links QuaZip. The separate `toylisp_multidocument_archive_tests`
owns the QuaZip dependency smoke check and covers M02/A01–A06:
byte-exact mixed-object roundtrips, transactional loads, malformed archives,
CRC checks and limits, cancellation, save-as/export, and injected open, write,
ZIP-finalization and commit failures. It uses real `QSaveFile` staging, including
preservation of existing files and absence of partial new files. If Python 3
is found, its standard-library ZIP reader independently verifies the output and
writes an interoperability fixture with directory records and ZIP64 headers.
Both suites run without QtGui/Widgets.
The additional `toylisp_multidocument_session_tests` uses QtGui without Widgets
and covers M03/U01–U06 plus the session aspects of A02–A05: atomic import batches,
conflict choices, both undo histories, content-version lifetime/invalidation,
exact saved-state comparisons, current draft export and failed/cancelled saves.
It also checks UTF-8 errors, untouched byte preservation and LF/CRLF behavior.
M06 binds existing Editor widgets directly to these source documents.
These three suites and their ZIP helper now live under `libs/multidocument/tests/`.
`multidocument_build_configuration_tests` additionally builds separate source-tree
consumers for each enabled component, checks dependency isolation and C++17
propagation, and rejects Sessions ON with Archive OFF. It does not test installation.
`multidocument_installation_tests` owns the installed consumer, public-header,
dependency isolation, component error and relocation tests described above.
The `toylisp_document_tab_tests` checks M04's common contract with mixed tab
fixtures: outer-document save/close and titles, editor/view switching, disabled
text actions, modal cancellation/failure, tab moves, hidden jobs, macro restart
and interpreter changes. It uses real Editor widgets and standard-library Python
macros; its compound host is a test fixture, not the production MultiDocument UI.
The additional `toylisp_multidocument_ui_tests` covers the real M05 shell:
new/save/reopen, mixed tabs, ZIP detection and corrupt archive rejection,
preservation of the active tab on failed opens, current-session roundtrips,
save-as/close cancellation and injected commit failures. It records screenshots
at normal and narrower window sizes.
The additional `toylisp_multidocument_editor_tests` covers M06 with real
subeditors, file-action dialogs/conflicts/cancellation, shared evaluator and macro
state, hidden jobs, deletion/replacement invalidation and file undo. It checks
selection, scroll, zoom, wrap and text histories, image replacement and undo,
audio/binary byte preservation, export of current drafts, diagnostics and
toolbar/context-menu/overflow access. Screenshots show source editors and file
lists at normal and narrower window sizes.
The format and remaining planned tests are documented under
[docs/multidocument/](multidocument/README.md).
The additional `toylisp_multidocument_render_tests` covers the M07 language core
with QtGui and no Widgets: paragraphs and actual wrapping, neutral script handling
(with Devanagari classification separately covered by the application profile),
native Markdown structures, HTML/CSS formatting, code contexts, source positions,
transactional failures and preservation of current session text/undo/dirty state.
Candidate resource requests cannot read host files or use the network. Archive
resource resolution is covered by the separate M08 suite. A rendered language example is written to
`build/toylisp-multidocument-language.png`; it is not a screenshot of a GUI view.
`toylisp_multidocument_resource_tests` covers nested/repeated includes, source modes,
Markdown and CSS reference origins/imports, encoded paths, missing/type errors,
independent resource lifetime, image pixels and file actions with undo. It checks
host-file blocking and self-contained SVG handling. Linked SVG assets, SVGZ and
DTD-based SVGs are currently rejected by the package adapter. The rendered
`build/toylisp-multidocument-resources.png` is an in-memory composition example;
the actual GUI view is covered separately by the M10 suite.
`toylisp_multidocument_evaluation_tests` covers saved block boundaries, next-input
limits, source offsets/line endings, literal code contexts, both verse formats,
partial/unknown results, complete long meanings, bare reports and source/undo
preservation. The offline C++ verse test also composes its actual output and
checks that request counts, text, cursor and undo remain unchanged. The rendered
`build/toylisp-multidocument-evaluation.png` shows a candidate, not a new GUI view.
`toylisp_multidocument_view_tests` covers the real overall view, refresh/reuse,
unsaved sources, hidden/debounced updates, stale/error recovery, revision checks,
CSS/resource file undo, late editor results, reading position and focus. It emits
`build/toylisp-multidocument-view-screenshot.png` and the corresponding narrow
screenshot.
`toylisp_multidocument_media_tests` covers standalone/embedded image consistency,
replace/undo/redo, shared PNG/SVG decoding and budgets, damaged-image preservation,
retained/released image views and byte-exact audio/binary archive and export
round trips. It writes `build/toylisp-multidocument-image-screenshot.png`.
`toylisp_multidocument_navigation_tests` covers actual link clicks, cached content
views, per-document history/positions, included and encoded URLs, media routing,
fake external opening, source/undo preservation and failed-target recovery.
It emits `build/toylisp-multidocument-navigation-screenshot.png` and a narrow variant.

`toylisp_multidocument_display_tests` covers close/reopen across source, overall,
content, image and file pages; cursor/selection, reading position, fractional zoom
and wrap; path/UUID identity, Save As, Discard and Cancel; changed/missing objects
and corrupt settings; deferred restoration after user input; and preservation of
archive bytes, clean state and ordinary text-tab defaults. A local settings error
is reported without failing a successful archive save. UI tests redirect both
native and INI settings to temporary directories.
`toylisp_multidocument_acceptance_tests` runs the complete workflow with text and
HTML main documents, ordinary tabs, shared arithmetic and a local Python macro,
file dialogs/conflicts, includes/verse/CSS/media, undo, failed-build repair,
navigation, ZIP save and display restoration. It requires Python 3 on PATH and
no third-party packages or network. Before changing settings it checks their
actual path. It writes `build/toylisp-multidocument-acceptance-text.zip`, the HTML
variant and overview/verse/narrow/error/reopened screenshots. Open an example ZIP
and choose Overall view to explore it. Stage 2.6 adds two neutral/ToyLisp archive
interchange cases to this same suite, with independent editors and configured
rendering, byte/identity checks and both undo types. See the acceptance report for exact names
and platform limits.

CTest sets `QT_QPA_PLATFORM=offscreen`, so tests need no display server. Tests
cover arithmetic, malformed input, transactional variables, shared sessions,
block boundaries, replacement and undo/redo, bracket matching, per-tab text zoom,
fine wheel/touchpad deltas, zoom limits, normal scrolling and the Ctrl+0 reset,
per-tab line wrapping and its linked controls, file round trips, write failures,
save/discard/cancel prompts and window construction. The window test writes
`build/toylisp-screenshot.png` when run through CTest.

`sanskrit_tests` links only the Qt-free Sanskrit library and covers text
transliteration, Unicode normalization, typed results, composition and cancellation.
`toylisp_macro_tests` uses Python 3 on PATH for offline fixtures. It covers toolbar
discovery, source reload, Unicode and multiline selection replacement, empty
results, undo/redo, Python failures, process limits, cancellation and tab lifetime.
It also verifies shared process/module reuse across tabs, fresh macro source,
queued request order and cancellation, restart/reset behavior and crash recovery.
The Gemini initialization example is tested offline with a fake SDK, without API calls.
Macro evaluator tests also cover block replacement, empty results, errors, undo/redo,
default selection, language/file snapshots in queued requests, shared selection/block
runtime state, cancellation and restart. They write
`build/toylisp-macro-evaluator-screenshot.png` independently of optional packages.
When Python 3 is discoverable at configuration time, `toylisp_sanskrit_macro_tests`
adds standard-library-only Python regressions using the same recorded Cologne and
verse fixtures, a local HTTP server and the actual selectable macro entry points.
The bundled transliteration macro is tested with the real package if available.
Set `TOYLISP_TEST_PYTHON` to a Python executable with `indic-transliteration` to
include those cases when the default `python3` lacks the package:

```bash
TOYLISP_TEST_PYTHON=/absolute/path/to/python ctest --test-dir build --output-on-failure
```

With that package available, the macro window test also writes
`build/toylisp-macro-screenshot.png` and `build/toylisp-macro-actions-screenshot.png`.

`toylisp_lookup_tests` covers word transliteration, recorded MW/PWG and morphology
responses, malformed data, local HTTP requests, timeouts/limits, partial failure,
PWG inline sub-sense labels, mixed supported/unsupported homonyms, exact final
virama spelling and the reported `दूरतस्`, `वसुधा` and `एव` examples,
`कुटुम्बकम्` morphology, exact MW subentry selection, verified PWG predecessor
references, bounded reference chains and cancellation during reference lookup,
cancellation, language snapshots, saved preferences, delayed replacement,
unrelated edits, superseded requests, editor lifetime and undo/redo. It writes
`build/toylisp-sanskrit-screenshot.png` from an offline example. Normal CTest runs
never contact Cologne. An explicit live probe checks both languages, including
`कुटुम्बकम्` through both dictionary adapters:

```bash
QT_QPA_PLATFORM=offscreen TOYLISP_LIVE_LOOKUP=1 ./build/toylisp_lookup_tests liveCologne
```

The separate evaluation block tests cover exact marker boundaries, missing markers,
empty lines, Unicode positions and normalization, large surrounding documents,
and block edits with undo/redo. Editor integration tests check that replacement
preserves surrounding text and remains a single undo operation.

The separate bracket tests cover cursor boundaries, mixed nesting, Unicode offsets,
edits to distant partners, splitting/merging blocks, undo/redo, and incremental
metadata updates. Matching preserves the preference for the bracket at the cursor
over the one immediately before it. Visual selections do not modify the document
or its undo history.

An optional benchmark measures metadata searches across 100,000 text lines, with
distant and missing partners and with the cursor away from brackets:

```bash
QT_QPA_PLATFORM=offscreen ./build/toylisp_bracket_benchmarks
```

The benchmark is built with `BUILD_TESTING=ON` but is not part of CTest and has no
timing pass/fail threshold. Partner searches still visit intervening blocks and
bracket entries; missing or distant partners can require a document-wide search.

For manual acceptance, launch the application, resize both splitters, create
and close tabs, try save/discard/cancel, use the File dialogs, and verify
find/replace and keyboard shortcuts. Try Ctrl+mouse wheel in different editor tabs,
check the four-space tab stops, and reset via View → Normal Size and Ctrl+0.
Try Line Wrap from the View menu and toolbar and check the state when switching tabs.
Select Devanagari lines, run **devanagari_iast**, and undo/redo the insertion.
Add or edit a macro file and reopen the combo box to check discovery and source reload.
Run macros from different tabs, then use Actions → Restart Macro Interpreter to
check that pending requests are cancelled and shared initialization is reset.
Evaluate a variable assignment in one tab and use it in another, edit the input,
reevaluate, undo, save and reopen.
Native file dialogs and Windows behavior require platform-specific manual checks.
The Codex sandbox can block atomic saves/settings and local TCP test servers
despite writable paths; the complete suite was verified outside the sandbox.
Do not disable atomic saving to work around this restriction.

## Standalone Lisp500 interpreter

`src/evaluators/lisp500/lisp500a.c` is the unchanged 32-bit C original. Its Linux
LP64 port, `src/evaluators/lisp500/lisp500a64.c`, uses `typedef long int lval` and
keeps the original function and variable names without adding interpreter functions
or variables.
`src/evaluators/lisp500/init500_64.lisp` ports the accompanying `init500.lisp` library;
the original Lisp file is also preserved, with the same definitions in the port.
The 64-bit version is separate from the Qt editor and does not enable `==lisp`.

Build directly, without `-m32`:

```bash
gcc src/evaluators/lisp500/lisp500a64.c -o build/lisp500 -lm -ldl
./build/lisp500
./build/lisp500 src/evaluators/lisp500/init500_64.lisp
```

Create `build/` first if it does not already exist. The normal CMake build also
builds `build/lisp500` on 64-bit Linux, using a C11 compiler. The interpreter reads
forms from standard input, evaluates file arguments before entering its REPL,
and exits at EOF. For example, `(+ 1 2)` returns `3`. The original startup symbol
listing is retained. This port requires eight-byte `long int` and pointers;
Windows LLP64 is unsupported by this source and is rejected at compile time.

Heap and stack capacities remain 2,097,152 and 65,536 Lisp words, respectively;
their byte sizes are now 16 MiB and 512 KiB. Allocation, clearing, copying,
strings, doubles and raw buffers use the 64-bit layout. Strings start after two
`lval` header words; their header is `(length + 8) << 5`. Raw bit buffers allocate
whole 64-bit words and store that word count in the header's high bits.
Bit-buffer headers also preserve the exact length: decode it as
`(header >> 8) * 64 + ((header >> 3) & 31) * 2 + (header & 1) - 63`.
`MAKEJ` with string type `20` uses the string header and reserves its terminator.
Variadic allocator payloads must have type `lval`: use `L` suffixes for integer literals
and explicit casts for native pointers. `GO`, `RETURN-FROM` and `THROW` transfer
their payload through the existing GC root `xvalues`; `longjmp` carries only `1`.
Nested `CATCH` unwinding invalidates the contained jump object correctly.

Fixnums occupy the signed range from `-2^58` through `2^58 - 1`; other numbers use
boxed doubles. Arithmetic still uses `double`, including its integer precision
limits. `IVAL`, `JREF` and `DPB` preserve exact raw integers for bit operations:
values outside the fixnum range retain their raw bits alongside the approximate
double in a two-payload-word numeric box. Ordinary arithmetic doubles have one
payload word. `LDB` and `(SETF JREF)` recognize this representation. `JREF` also
accepts a `(word-index . shift)` index, with shift `0` or `32`, to read or write
an unsigned 32-bit half without losing precision. The library uses those halves
for packed characters, bit vectors and generated C constants. The port retains the
legacy reader and evaluator behavior; it is not a new Common Lisp implementation.

The ported library loads completely, initializes its reader, streams, structures,
classes and REPL, and exits cleanly at EOF. String-stream reads and input-position
tracking also handle EOF correctly. Original incomplete features remain, including
string `REVERSE`, parts of the numeric reader and compiler operators.

Native FASL modules must be rebuilt for the new ABI and object layout. Relocations
use the top two bits of a 64-bit word and a 62-bit byte offset; table entries are
eight bytes. Existing 32-bit modules/data are incompatible. Add `-rdynamic` to
the direct GCC command when modules reference interpreter functions; the CMake
target already exports them. The library's Lisp-to-C compiler now emits eight-byte
offsets, exact 64-bit relocation expressions and correctly typed variadic arguments.
Generated modules contain their runtime declarations, so the absent original
`lisp500.h` is not needed. `fasr` supplies a vector of module objects in `f[1]`;
compiled functions retain it in their environment, keeping literal constants
alive across GC. `test-compilation` requires `cc` and writes `test.c` and
`test.so` in the current directory; for example:

```lisp
(test-compilation '(setq compiled-function #'(lambda (x) (+ x 2))))
(fasl "./test.so")
(funcall compiled-function 40)
```

On 64-bit Linux, CTest also runs `lisp500_tests`. These tests cover evaluation,
strings at word boundaries, complete array/buffer initialization, large numbers,
64-bit bit operations, forward/backward/nested jumps, zero and multiple return
values, cleanup and GC during unwinding, file streams, native FASL loading,
relocations, and 2.2 million allocations with live objects across collections.
They also load `init500_64.lisp`, check string and bit-vector lengths 0 through 130,
packed reads/writes across half-word and word boundaries, arrays, string streams,
structures, classes, hash-table growth and restarts. The real Lisp-to-C compiler,
`cc` and native loader round-trip constants and a callable function, including
package, symbol and class relocations, floating-point payloads and constants
referenced only by compiled functions across GC.
The suite has also been checked with GCC `-O2` and AddressSanitizer/UBSan. Leak
detection was disabled for that sanitizer run because the execution environment
uses tracing; memory access and undefined-behavior checks remained enabled.

## Layout and development

- `src/app/`: startup; the main window owns the application's evaluator registry.
- `src/ui/`: main window, file workflow and plain-text evaluation editor.
- `src/macro/`: the shared Python macro service, per-request jobs, bundled dispatcher
  and editable `macro_runtime.py`; `src/macro/python/` contains selectable macro
  files, including `devanagari_iast.py`, `sanskrit_lookup.py` and `sanskrit_verse.py`.
  `src/macro/sanskrit_macros/` contains the independent Python Sanskrit helpers.
- `src/lookups/`: reusable asynchronous HTTP client (`httpclient.h` / `httpclient.cpp`).
- `src/editor/`: widget-independent block recognition in the shared QtGui
  `toylisp_editor_blocks` library, reused by the editor and stored-output renderer.
  Bracket metadata highlighting and matching are compiled into `toylisp_ui`;
  `toylisp_core` contains the shared evaluator infrastructure and arithmetic (QtCore).
- `src/evaluators/`: shared evaluator interface, result, job and registry.
- `src/evaluators/arith/`: arithmetic parser, evaluator and persistent session.
- `src/evaluators/macro/`: the generic asynchronous Macro evaluator, built into
  `toylisp_ui` and backed by the shared Python macro service.
- `src/evaluators/lisp500/`: standalone Lisp500 C/library originals and Linux LP64
  ports; Qt evaluator integration remains planned.
- `src/sanskrit/` contains the Qt-free Sanskrit API and transliteration, the
  Qt backend, the Cologne and Dharmamitra adapters, and the Python dispatcher.
- `src/evaluators/sanskrit/` contains ToyLisp's word and verse adapters.
  `src/evaluators/test/` contains the development evaluator. They build into
  `toylisp_sanskrit_evaluators`.
- `src/processes/` contains the reusable QtCore JSON-line process channel.
  The `sanskrit_qt` target builds it and the HTTP client under `src/lookups/`.
- `tests/` contains Qt Test coverage, standalone Sanskrit tests, optional bracket
  benchmarks and Lisp500 C tests with a native FASL module.
- `resources/`: bundled SVG toolbar icons and Qt resource manifest.

Use the repository's `.clang-format` for C++ changes. It was exported from CLion's
Qt preset and uses four-space indentation and a 100-column target.
`BasedOnStyle: LLVM` supplies defaults; the explicit options implement the selected
Qt-based style. Configure CLion to use this file when formatting C++ code.

Declare C++ classes in headers and define their methods in the corresponding
`.cpp` files. Test classes follow the same split. Separate method declarations
and logical steps with blank lines.

Each concrete evaluator and its helpers belong under `src/evaluators/<name>/`;
shared infrastructure stays directly under `src/evaluators/`. The registry still
registers arithmetic automatically and owns the shared sessions.

Keep evaluator and block logic independent of widgets. See [AGENTS.md](../AGENTS.md) for
contributor instructions. Keep the [README](../README.md) concise and reader-facing;
update this reference and AGENTS.md as detailed behavior, commands and layout change.
The [German introduction](../toylisp.md) retains its student-facing walkthrough.
Curated README screenshots and their provenance live under [images/](images/README.md);
routine test screenshots and generated example archives stay in build directories.
The [complete saved Sanskrit analysis](examples/verse-analysis.txt) is a reader-facing
text example shared by the English README and German introduction; both illustrate
its source-editor form and the overall view with all four MW dictionary rows.
