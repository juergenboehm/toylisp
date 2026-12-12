# ToyLisp

**A desktop workshop for reading Sanskrit.** Look up words, explore the grammar
of a verse, and keep the results alongside your own notes. Gather a whole lesson
into a linked workbook with texts, pictures and a readable overall view.

ToyLisp is built with C++17 and Qt5 Widgets. Linux is the tested platform;
Windows support is intended but has not been verified.
A [German introduction for Sanskrit students](toylisp.md) is also available.

**MultiDocument is also a reusable Qt library.** The
[illustrated library introduction](README_multidocument.md) presents the document
model, its editor widget and a small application with Back/Forward navigation.

## From a word form to its root

You meet **गच्छति** in a text. Looking up the spelling alone is only the
beginning: ToyLisp also asks for possible base forms and roots, so the search can
lead you to **गम्**. Likewise, **रामेण** can lead to **राम**.

First set the full path to a **Python 3** interpreter under
**Macros → Python Interpreter…**. The two Sanskrit macros below need no
additional Python packages.

Choose **sanskrit_lookup** in the macro toolbar, enter this block, and press
**Return immediately after `==macro`**:

```text
>>
गच्छति
==macro
```

The result appears directly below your input, with each meaning prefixed by
its headword. Choose **German / Petersburg (PWG)** or **English / Monier-Williams
(MW)** under **Sanskrit → Result Language**. The meanings come from the Cologne
dictionary services; they retain the dictionary's wording.

![Sanskrit word lookup in ToyLisp, showing गच्छति and German meanings for गम्](docs/images/sanskrit-lookup.png)

*German PWG word lookup, shown with recorded example data.*

## Open up a verse

Switch the macro to **sanskrit_verse** and try a line from the Bhagavadgītā:

```text
>>
कर्मण्येवाधिकारस्ते मा फलेषु कदाचन
==macro
```

Dharmamitra's analysis supplies separated word forms (**Padapāṭha**), lemmata and
grammatical features; ToyLisp adds short PWG or MW dictionary glosses. For example,
the joined text above becomes **कर्मणि | एव | अधिकारः | ते | मा | फलेषु | कदाचन**.
Compare the analysis with your own reading, add a translation attempt, and keep
your questions beside the original. Results are ordinary editable text and are
saved with the document. Devanagari and IAST input are supported by the verse macro.

Word lookup and verse analysis use online services; opening a saved result does
not repeat the request. The single-word lookup expects one Devanagari word and
does not split sandhi or compounds. This dictionary-backed verse analysis supplies
reading aids; the Gemini macros below add translation drafts and further analysis.

### A complete analysis, in two views

Here is the complete saved analysis of **यथा वृक्षस्तथा फलम्** from a reading
lesson: the original input, Padapāṭha, grammar and all four MW entries.

![Complete saved Sanskrit analysis in the text editor, including Padapāṭha, grammar and all four MW entries](docs/images/verse-analysis-editor.png)

*In the text editor, the whole analysis remains editable text.*

![The same complete Sanskrit analysis in the overall view, with all four MW entries arranged in an HTML table](docs/images/verse-analysis-table.png)

*In the overall view, the same result becomes a readable HTML dictionary table.*

Open the [saved text example](docs/examples/verse-analysis.txt) in ToyLisp to try
it. For the table, import it into a MultiDocument, choose **Use as main document**
and switch to **Overall view**. Displaying the saved analysis needs no new online
requests; the existing meanings and their ellipses are preserved.

## Turn your notes into a workbook

A **MultiDocument** keeps a lesson together in one ZIP archive: source texts,
your translations, saved analyses, HTML pages, CSS and images. Each text has a
full ToyLisp editor with its own text undo history. Ordinary text tabs can stay
open alongside the workbook.

![A Sanskrit workbook in ToyLisp, with a verse, saved grammatical analysis and linked study notes](docs/images/sanskrit-workbook.png)

*A verse, a saved grammar excerpt and linked notes in the overall view.
Dictionary rows are omitted in this example. [About the screenshots](docs/images/README.md).*

Start with **File → New MultiDocument**, import or create your materials, and
choose **Overall view**. A main text can bring separate chapters together:

```html
<h1>My Sanskrit reading notebook</h1>
<include href="chapters/verse.txt">
<p><a href="notes.html">My translation and questions</a></p>
<p><img src="images/manuscript.png" width="480"></p>
```

Use `<lines>…</lines>` to retain verse line breaks, `<markdown>…</markdown>` for
Markdown passages, and CSS to style the result. Saved verse reports become
flowing grammar paragraphs and dictionary tables. You can read them offline
without running the analysis again.

Follow links between texts, notes and images, then retrace your route with
**Back / Forward**. Switch to a source to edit it; the overall view refreshes
as you work. File actions such as renaming or replacing have separate undo/redo,
and individual resources can be exported. ToyLisp remembers your workbook's
reading position and zoom locally. Audio and other binary files can be kept in
the archive and exported; audio playback is not implemented.

## Add your own tools

Python macros can replace a selection or run inside an evaluation block.
The bundled **devanagari_iast** macro inserts an IAST line beneath each suitable
Devanagari line, for example **रामः → rāmaḥ**. It runs locally and requires
`indic-transliteration` in the configured Python environment.

To make a simple tool of your own, save this as `src/macro/python/clean_spaces.py`:

```python
def macro(txt):
    return " ".join(txt.split())
```

Reopen the macro selector, choose **clean_spaces**, select text and click
**Run Macro**. Each replacement is one undo step; editing a macro takes effect
on its next invocation without rebuilding ToyLisp.

The editor also offers arithmetic blocks with shared variables, find/replace,
bracket matching, text zoom and optional line wrapping. Despite the project's
name, Lisp integration into the editor is still planned. A separate **Lisp500**
command-line interpreter is already available on 64-bit Linux.

## Translate, analyse and build glossaries with Gemini

Four bundled Python macros turn selected text into German translation drafts,
grammatical explanations or expanded learning materials:

| Macro in the toolbar | Requested result |
| --- | --- |
| **gemini-translate-text** | A literal and an idiomatic German translation. |
| **gemini-analyze-text** | Sandhi segmentation where possible, Devanagari and IAST forms, grammar, both translations and explanations of grammatical details. |
| **gemini-make-glossar** | Devanagari and restored IAST diacritics for glossary lines beginning with `:`, retaining the supplied German glosses. |
| **gemini-make-verb-glossar** | Verb entries with Devanagari and IAST, verb class, third-person singular present and past participle, retaining the supplied meanings. |

Select the text, choose the macro and click **Run Macro**, or use it in a
`==macro` block. Each of these macros returns the original input followed by
Gemini's answer, so the source remains beside the generated material. The prompts
currently request German output independently of **Sanskrit → Result Language**.

### Translation and analysis

For a sentence such as **यथा वृक्षस्तथा फलम्**, **gemini-translate-text** requests
two German versions: a close rendering and a fluent translation.
**gemini-analyze-text** also requests a breakdown of the words, their forms and
grammatical relationships. Its prompt asks for uncertain analyses to be marked.
The source and answer can then stay together with reading notes in an ordinary
text file or a workbook subeditor.

### From plain spellings to a study glossary

The [supplied glossary lesson](docs/examples/gemini-glossaries.txt) shows both
the input and saved generated output. For **gemini-make-glossar**, two lines are:

```text
: aranyam Wildnis, Dunkelheit
: ullukah Eule
```

The saved answer adds the Sanskrit spellings and diacritics:

```text
अरण्यं : araṇyaṁ Wildnis, Dunkelheit
उल्लूकः : ullūkaḥ Eule
```

### Verb glossaries

For **gemini-make-verb-glossar**, the same lesson expands
`: /gam (I gacchati) vi gehen` into:

```text
गम् ( गच्छति - गत ) /gam (I gacchati - gata-) vi gehen
```

The slash marks where the root begins; the entry combines the present form and
past participle in both scripts with the verb class and German meaning.

![ToyLisp showing a verb glossary before and after the Gemini macro, with Devanagari, IAST and additional verb forms](docs/images/gemini-verb-glossary.png)

*A saved verb-glossary session from the supplied example. The full text also
contains the general glossary; the image and text retain the generated answers.*

### Gemini setup

The configured Python interpreter needs the packages imported by the shared
runtime, currently **google-genai** and **ollama**:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install google-genai ollama
```

Set its full executable path under **Macros → Python Interpreter…** and make
`GEMINI_API_KEY` or `GOOGLE_API_KEY` available in ToyLisp's launch environment.
The shared client is reused between calls. Prompts and model selection live in
the macro source files; **Actions → Restart Macro Interpreter** reloads changes
to the shared runtime. More details are in the
[Gemini macro reference](docs/development.md#gemini-translation-analysis-and-glossaries).

These calls send the selected text to Google's service. Generated translations,
analyses and forms are drafts to check against grammar and dictionaries; the
saved examples illustrate the workflow rather than certify every form.

## Download, build and run

You need **Git**, **CMake 3.16+**, a **C++17 compiler**, **Qt 5.15.13+ within Qt5**
(Widgets and Network), **QuaZip 1.4+ for Qt5**, zlib and utf8proc development
files. Tests also need Qt Test; the offline Python tests use Python 3 on `PATH`.
On 64-bit Linux a C11 compiler builds the standalone Lisp500. Install Qt's SVG
image plugin for toolbar icons and a Devanagari font such as Noto Sans Devanagari.
Online lookups require working TLS support and a certificate store.

Install these dependencies before configuring; ToyLisp never downloads them
automatically. CMake must find the `QuaZip-Qt5` package and either utf8proc's
CMake package or its `libutf8proc` pkg-config module. On Ubuntu, the latter
development packages are `libutf8proc-dev` and `pkg-config`.
See the [dependency guide](docs/multidocument/dependencies.md) for QuaZip setup.

```bash
git clone https://github.com/juergenboehm/toylisp.git
cd toylisp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/toylisp
```

If Qt or QuaZip is installed outside the usual search paths, add their
installation prefixes to the configure command:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
  -DCMAKE_PREFIX_PATH="/path/to/Qt5;/path/to/quazip-qt5"
```

The test suite runs offline. Keep the source tree at its configured location:
the application finds editable Python macros there. After moving it, configure
and build again. Local Qt paths, CLion setup and troubleshooting are in the
[technical reference](docs/development.md#build-and-run).

## Further reading

- [Deutsche Einführung für das Sanskrit-Studium](toylisp.md)
- [Detailed behavior, Python macros, architecture, tests and Lisp500](docs/development.md)
- [MultiDocument format, rendering and navigation](docs/multidocument/README.md)
- [Reusable MultiDocument library: build, install and use](libs/multidocument/README.md)
- [MultiDocument library acceptance and build matrix](docs/multidocument/library-acceptance-2.md)
- [Renderer extension contract and ownership](docs/multidocument/renderer-contract.md)
- [Context-aware source extensions and ToyLisp syntax separation](docs/multidocument/source-extensions.md)
- [Neutral document templates and the Sanskrit application profile](docs/multidocument/profiles.md)
- [Editor factories for plain Qt and ToyLisp editors](docs/multidocument/editor-factories.md)
- [Reusable MultiDocument widget, views and local storage](docs/multidocument/widgets.md)
- [Contributor guidelines](AGENTS.md)

Sanskrit lookup uses the [Cologne Sanskrit Lexicon services](https://www.sanskrit-lexicon.uni-koeln.de/)
and [C-SALT](https://cceh.github.io/c-salt_sanskrit_data/); verse analysis uses
[Dharmamitra](https://dharmamitra.org/).
