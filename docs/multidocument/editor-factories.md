# MultiDocument: Editor-Factory und Adapter 2.4

Stand: 1. Dezember 2026. **Etappe 2.4 ist implementiert.** Text-/HTML-/CSS-
Subeditoren werden über eine allgemeine Factory erzeugt. Eine neutrale Betriebsart
verwendet QPlainTextEdit, ToyLisp weiterhin den vorhandenen Editor mit Makros und
Auswertungen. Beide binden dasselbe QTextDocument der Inhaltsfassung direkt an.

## Öffentliche Komponente

`MULTIDOCUMENT_BUILD_WIDGETS=ON` aktiviert `MultiDocument::Widgets`. Die Option
ist standardmäßig OFF; ToyLisp aktiviert sie. Widgets benötigt Sessions und
Qt5::Widgets, damit mittelbar Archive/Core/QtGui. Ohne Sessions wird die Kombination
vor der Abhängigkeitssuche zurückgewiesen. Render, Network, Sanskrit, Evaluatoren
und Makrodienste gehören nicht zu diesem Baustein.

Die Komponente enthält in dieser Etappe ausschließlich die Editor-Anbindung.
Der vollständige MultiDocumentEditor und seine Ansichten bleiben bis 2.5 im
Anwendungs-Build. Öffentliche Header sind `sourceeditoradapter.h`,
`sourceeditorfactory.h` und der generierte `widgets_export.h`, jeweils unter
`multidocument/`, im Namespace `multidocument`. Alle fünf Komponenten zusammen
installieren 23 Header; Core/Archive/Sessions/Widgets ohne Render installieren 16.
Core, Archive, Sessions und Render erhalten dadurch keine Widgets-Abhängigkeit.

```cmake
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Widgets)
target_link_libraries(myapp PRIVATE MultiDocument::Widgets)
```

Für einen eigenständigen Build im Bibliotheksordner:

```bash
cmake -S . -B build-widgets -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/quazip" -DMULTIDOCUMENT_BUILD_WIDGETS=ON
cmake --build build-widgets
ctest --test-dir build-widgets --output-on-failure
```

Statisch/Shared, Komponenteninstallation, verschobene Prefixe und einzelne
öffentliche Header werden ebenso geprüft wie für die bisherigen Komponenten.
Das Paket importiert Widgets nur auf Anfrage und findet dabei Sessions/Archive
und Qt Widgets; Core-only sucht weiterhin weder QtGui noch QuaZip oder Widgets.
Die Entwicklungsversion bleibt 0.1.0, die Mindestversion Qt 5.15.13.

## Factory-Vertrag

`SourceEditorFactory::create(content, metadata, parent, error)` ist der gemeinsame,
synchrone Einstieg. Eine Ableitung implementiert nur das geschützte `build()` und
erhält einen geliehenen `SourceEditorRequest`:

| Feld | Bedeutung |
| --- | --- |
| `document` | Das vorhandene QTextDocument der Inhaltsfassung. |
| `content` | Die aktuelle ObjectSession, einschließlich Inkarnation und Generation. |
| `metadata` | Stabile Objekt-ID, aktueller interner Pfad und Text-/HTML-/CSS-Typ. |
| `parent` | QWidget-Parent für den neuen Editor, üblicherweise der Seitenstapel. |

Der gemeinsame Einstieg verlangt aktiven Textinhalt, öffnet dessen Quelldokument
und richtet bei Bedarf einmal QPlainTextDocumentLayout ein. Eine eigene Factory
erzeugt einen QPlainTextEdit oder eine Ableitung und bindet `request.document`
über setDocument an. Sie darf den Quelltext nicht initialisieren, setPlainText
aufrufen oder ihn durch Laden/Kopieren rekonstruieren. Vorhandene Revisionen,
Undo-Schritte und Quelldaten bleiben erhalten. Sie verarbeitet keine Ereignisse
und startet keine Aufträge während der Erzeugung.

Ein Erfolg liefert einen besitzenden `unique_ptr<SourceEditorAdapter>`. Dessen
Editor muss exakt das angeforderte Dokument und die angeforderte ObjectSession
verwenden und den angeforderten Widget-Parent haben. Der Adapter selbst hat bei
der Übergabe keinen QObject-Parent. Ein fehlender Editor, ein falscher Bezug,
ein Fehlertext zusammen mit einem Ergebnis oder eine fehlerhafte Besitzzuordnung
werden zurückgewiesen. Ein zurückgewiesener Adapter wird abgebrochen und
freigegeben. Ungültiges UTF-8 bleibt als Objektbytes verwaltbar; es wird kein
Texteditor daraus erzeugt.

`PlainTextEditorFactory` liefert einen normalen QPlainTextEdit mit den üblichen
Qt-Vorgaben. HTML-/CSS-Quellen bleiben darin wörtlicher Text. Eigene Editorfonts,
Umbruchvorgaben und weitere Funktionen können von einer Factory gesetzt werden;
sie sind keine Vorgabe des Datenmodells.

## Adapter, Besitz und Invalidierung

SourceEditorAdapter stellt den geliehenen QPlainTextEdit, die schwach referenzierte
Inhaltsfassung und allgemeine Operationen bereit:

- `activate()` erlaubt Schreiben ausschließlich für eine aktive Inhaltsfassung.
- `cancelPendingWork()` ist eine optionale, im neutralen Adapter leere Operation.
- `setTextPointSize()` und `resetTextSize()` erlauben gemeinsame Wiederherstellung
  und anwendungsspezifische Zoomregeln.

Der Adapter besitzt seinen Editor logisch und löscht ihn bei Freigabe. Der
Qt-Parent bleibt der Seitenstapel; QPointer erlaubt auch die umgekehrte Reihenfolge,
wenn dieser den Editor zuerst zerstört. Der Adapter besitzt das Quelldokument
nicht und hält keine starke Rückreferenz zur ObjectSession.

ObjectView bleibt der QObject-Anhang der Inhaltsfassung. Er besitzt den Adapter
und die Seite. Deshalb halten Datei-Undo/Redo genau den ursprünglichen Editor mit
Dokument, Text-Undo, Auswahl, Scrollen, Zoom und Umbruch am Leben. Der UI-Cache
hält nur QPointer. Das Verwerfen eines Redo-Zweigs gibt nicht mehr benötigte
Inhaltsfassungen samt Editor wieder frei. Anhänge/Editoren werden vor ihren
Quelldokumenten zerstört.

Bei ObjectSession::invalidated schaltet der Adapter den Editor sofort auf
read-only und ruft cancelPendingWork auf. Eine spätere Reaktivierung stellt keine
Aufträge oder alten Generationstoken wieder her. Eine asynchrone Ableitung muss
weiterhin die konkrete Inkarnation und deren Generation bei Ergebnisübernahme
prüfen, nicht allein die UUID. Beim Schließen/Verwerfen ruft der Besitzer den
Abbruch vor Freigabe auf; Adapter mit eigenen Aufträgen müssen auch ihren
direkten Destruktorpfad absichern.

## Allgemeine und ToyLisp-Oberfläche

Der noch anwendungsseitige MultiDocumentEditor hat einen neutralen Konstruktor
mit optionalem Renderer, Editor-Factory und Anfangsdokument. Ohne diese Angaben
verwendet er HtmlRenderer, PlainTextEditorFactory und das neutrale MultiDocument.
Dieser Einstieg benötigt weder EvaluatorRegistry noch ToyLisp-Services:

```cpp
MultiDocumentEditor plain;
```

`activeEditor()` und `textEditors()` liefern jetzt den gemeinsamen QPlainTextEdit-
Typ. `activeEditorAdapter()` und `editorAdapters()` erschließen die Adapter,
einschließlich versteckter Editorfassungen. `editorCreated` meldet einmal den
neu erzeugten Adapter. Inhalt, Navigation, lokale Wiederherstellung und Datei-
Abbruch verwenden die allgemeinen Schnittstellen. Die generischen Implementierungen
von Meta-Widget, ObjectView, Navigation und Display-Persistenz kennen keinen Editor.

Die bisherige Konstruktorform mit EvaluatorRegistry bleibt als ToyLisp-Einstieg
bestehen und delegiert in `toylispeditorfactory.cpp` an die allgemeine Form.
Sie wählt ToyLispEditorFactory, ToyLispRenderer und den Sanskrit-Anfangsbestand.
ToyLispEditorFactory erzeugt exakt den bisherigen Editor auf dem angeforderten
Dokument. ToyLispEditorAdapter delegiert Abbruch und Zoom an ihn. Die bestehenden
Generation-/Bereichsprüfungen, Highlighter, Makros und Auswertungslogik des Editor
werden nicht umgeschrieben.

MultiDocumentTab bleibt ein ToyLisp-Adapter. Er erschließt konkrete Editor nur
über ToyLispEditorAdapter, beobachtet jeden neu erzeugten Editor und liefert sie
an den bestehenden DocumentTab-/MainWindow-Vertrag. Damit gelten globale Makro- und
Evaluatorauswahl, Werkzeugleisten, Diagnosepfade und Aktivitätszählung weiter für
sichtbare und verborgene ToyLisp-Editoren. Der allgemeine Einstieg benötigt diesen
Anwendungsadapter nicht. Die endgültige Namespace-/Widget-Auslagerung folgt in 2.5.

## Nachweis für 2.4

Unter Linux, Qt 5.15.13, CMake 3.28.3 und GCC 13.3 geprüft:

- Beide Anwendungs-Builds einschließlich CLion erfolgreich, alle 28 Root-CTest-
  Suiten bestanden. Die vorhandenen Makro-/Evaluator-, Invalidierungs-,
  Navigations-, Wiederherstellungs- und M14-Abnahmen laufen über die neue Factory.
- `multidocument_editor_factory_tests`: 14 Qt-Prüfungen für Text/HTML/CSS,
  vorherige Textänderungen/Undo, Dokumentidentität, Zoom, ungültige Factory-
  Ergebnisse/Eingaben, Invalidierung/Reaktivierung und Widget-/Dokumentbesitz.
- Die UI-Editorsuite hat 36 Prüfungen. Neu sind ein MultiDocumentEditor ohne
  Registry mit normalem QPlainTextEdit, Datei-Undo samt Auswahl/Zoom und Freigabe
  des Redo-Editors sowie Save/Load der Plaintext-Darstellung ohne Quelldatenänderung.
- Eigenständige Widgets-Builds ohne Render/Network bestehen statisch und Shared
  je 6/6 CTest-Suiten. Externe Factory-Unterklassen funktionieren aus dem Quellbaum
  und nach Installation/Prefix-Verschiebung; Einzelheader und fehlende Komponenten/
  Abhängigkeiten sowie ungültige Optionen werden geprüft.
- Core-only ohne QtGui/QuaZip/Widgets besteht 3/3 Suiten, Core+Render Shared ohne
  Archive/Sessions/Widgets 5/5. Die frühere 1.4-Matrix bleibt ihr historischer Nachweis.

Windows/macOS und Qt 6 bleiben unbestätigt. Eine neue manuelle Desktop-Abnahme
gehört nicht zu diesem Nachweis. **Nächster Schritt ist 2.5:** die vollständige
Widget-Komponente mit allgemeiner Ressourcen-/Settings-Anbindung verselbstständigen.
