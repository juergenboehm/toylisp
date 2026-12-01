# MultiDocument fixtures

The lower model/archive/session suites and `zipinterop.py` moved to
`libs/multidocument/tests/` in library extraction 1.2. Their synthetic data and
independent ZIP reader are described in the
[library fixture notes](../../../libs/multidocument/tests/fixtures/README.md).
The renderer and UI fixtures below remain specific to ToyLisp.

The M09 verse text fixtures follow the existing C++ and Python report formats.
They use synthetic/recorded example data: compact grammar and labels from the
offline verse cases, synthetic meanings, explicit partial failures and retained
ellipsis. They are not live provider recordings or copied user documents.
The renderer must preserve all supplied meanings, notices and unusual rest text.
The existing C++ offline lookup suite also composes its actual generated verse
output and verifies that doing so starts no additional requests.

`acceptance/` contains the M14 end-to-end project: mixed plain text, a complete
HTML alternative, an HTML link target, nested includes, CSS and two self-contained
SVG cards. All text and graphics are synthetic repository fixtures, authored for
the test; no user documents are copied. `verse-report.txt` in the staged project
is copied from the existing `verse-python-mw.txt` described above. The test
generates a tiny silent PCM WAV and opaque binary bytes in its temporary input
directory. Neither resource is played or executed.

`acceptance/uppercase.py` is an explicitly invoked test macro that uses no external
packages or services. The test runs it through the normal shared Python worker,
both as a selection macro in a simple tab and as a block in a MultiDocument
subeditor. Its source is never interpreted as instructions to the test runner.

The acceptance suite stages independent copies, drives file dialogs/actions and
writes its resulting ZIPs and screenshots to the build directory. UUIDs are
generated normally, so ZIPs are reproducible in content/behavior, not byte-for-byte
across separate test runs. Each run uses temporary native/INI settings and checks
their actual path before clearing or writing them.

Extraction acceptance 2.6 adds text/HTML archive interchange between the neutral
widget and ToyLisp. It reuses verse-python-mw.txt and creates its short main text,
CSS, four-by-three SVG and opaque bytes in memory. The Audio entry is an arbitrary
RIFF-prefix byte sample, deliberately managed without decoding or playback. No
new fixture binary or copied user document is required.
