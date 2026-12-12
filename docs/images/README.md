# README screenshots

These curated illustrations belong to the English [project README](../../README.md)
and the [German introduction](../../toylisp.md).
The original four Sanskrit illustrations were captured on 30 November 2026 from
the actual Qt5 Widgets application, using the Fusion style and the offscreen Qt
platform. They are direct window
captures, without image retouching. The resizable Tools and Output panes are
collapsed to give the text room.

- `sanskrit-lookup.png` shows the bundled Python word lookup's actual output for
  `गच्छति`, generated offline from `gacchati.html` and `pwg-gam.json` under
  [tests/fixtures/sanskrit](../../tests/fixtures/sanskrit/README.md). The transport
  returns an empty exact-form response and those recorded morphology/PWG results.
  The output was saved as ordinary text and opened in the editor. The dictionary
  fixtures' source and retrieval date are documented beside them.
- `sanskrit-workbook.png` shows an authored teaching example in the real
  MultiDocument overall view: Bhagavadgītā 2.47's first half, its IAST spelling,
  links to notes and the word notebook, an included stored evaluation, CSS and
  an embedded, self-contained SVG reading card. The Padapāṭha and grammar use
  `tests/fixtures/sanskrit/dharmamitra-gita-2-47.json`, formatted by the existing
  Python `compact_grammar` helper. This is an offline example, not a fresh
  Dharmamitra response. Only the grammar excerpt is included; dictionary rows
  are omitted rather than filled with invented glosses. The reading notes and
  SVG are authored demonstration material.

The first two captures used temporary NativeFormat and IniFormat QSettings paths and checked
the actual settings filename before opening the window. They made no provider
requests and did not read or modify personal documents or settings. The generated
example archive is `build/readme-sanskrit-workbook.zip`; it is not a tracked binary.
Routine test screenshots and generated test ZIPs continue to belong in build
directories. Only these selected documentation illustrations are maintained here.

## Complete saved analysis

`verse-analysis-editor.png` and `verse-analysis-table.png` show the same complete
analysis in the source editor and the MultiDocument overall view. The source is
the first complete evaluation block from the contributed `thomi.txt` lesson,
provided with a reference desktop screenshot on 30 November 2026. Only that block
was copied to [examples/verse-analysis.txt](../examples/verse-analysis.txt):
`यथा वृक्षस्तथा फलम्`, its Padapāṭha and grammar, and all four MW entries.
The block's text, including its original `==` marker, dictionary wording and
ellipses, is unchanged. The original lesson and desktop screenshot are unchanged.

These are new, direct window captures from ToyLisp, using the same Fusion style
and collapsed ancillary panes as above. They do not contain the unrelated desktop
windows visible in the supplied reference. The table uses ToyLisp's stored-result
renderer; a local stylesheet sets the body font to 12 points, Padapāṭha to 18 points
and table width to 100%. No meanings were invented, removed or shortened for the
images, and no analysis or dictionary requests were made during capture.

The capture helper checked that the editor loaded the source unchanged and that
the rendered table contained four data rows with meaning cells matching every
source meaning. It also checked that both views fitted without vertical scrolling,
so each image includes the whole analysis. Temporary NativeFormat and IniFormat
QSettings paths isolated application settings. The generated archive is
`build/readme-complete-verse-analysis.zip` and remains outside the tracked assets.


## MultiDocument library introduction

`multidocument-overall.png` and `multidocument-files.png` illustrate the
[English MultiDocument introduction](../../README_multidocument.md). They were
captured on 1 December 2026 from the actual standalone library widgets, using
Qt 5.15.13, the Fusion style and the offscreen platform. These are direct window
captures, without cropping, compositing or retouching.

The host is a QMainWindow with the standard MultiDocumentEditor and external
Back/Forward actions, as in the introduction's minimal program. Its UI font is
DejaVu Sans 10; the document's own style.css supplies the content fonts and colors.
The screenshots contain no ToyLisp editor, macro worker or Sanskrit renderer.
The five files under [examples/multidocument-field-notes](../examples/multidocument-field-notes/)
were authored for this illustration. The walking sketch is an original,
self-contained SVG; the observations and notes are fictional demonstration text.
No external map, provider data or personal document is used.

The capture helper linked the installed library package, loaded the example as
its initial document, and saved an ordinary ZIP. It followed the notes and image
links, returned through navigation and verified that Back/Forward were both
available. It also checked the complete overall composition, unchanged source
bytes and clean document state. The file-list capture shows all five objects.
Temporary NativeFormat and IniFormat paths isolated QSettings, and the neutral
widget had no local state store. No network request was made.

The helper sources, executable, source-editor capture and generated riverside.zip
remain under build/readme-multidocument/. Only the two selected documentation PNGs
are tracked. The README's main.cpp and CMakeLists.txt were separately extracted,
compiled against a fresh standalone installation and exercised with the example.

## Gemini glossary example

`gemini-verb-glossary.png` is a byte-for-byte copy of the contributed desktop
screenshot `toylisp-glossar.png`, supplied on 12 December 2026. It shows a ToyLisp
session with verb-glossary input above the saved Gemini reply. Unlike the newly
captured illustrations above, this supplied screenshot retains its original
desktop framing, other windows and diagnostic pane. It has not been cropped,
retouched or regenerated.

The associated [gemini-glossaries.txt](../examples/gemini-glossaries.txt) is an
unchanged copy of the supplied `otter-4.txt`. It contains the original word and
verb lists together with their saved generated replies. Both introductions quote
short, exact examples from this file; the full supplied output remains available
through the text link. Neither the screenshot nor the text is a corrected
linguistic reference or an expected provider-test result.

The original files were only read. No Gemini request, SDK initialization or
credential access was needed to copy or document them.
