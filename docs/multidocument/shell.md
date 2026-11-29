# MultiDocument: Oberfläche und Subeditoren

Stand: 29. November 2026. Shell, Subeditoren, Gesamt-/Bildansicht und Navigation implementiert.

## Ausprobieren

1. ToyLisp starten und **File → New MultiDocument** wählen. Dasselbe erledigt
   das neue Symbol mit dem Dokumentenstapel neben dem bisherigen New-Button.
   Der bisherige New-Button beziehungsweise Ctrl+N öffnet weiter einen Texttab.
2. Der neue Tab enthält `main.txt` und `style.css`. Seine eigene Bedienleiste
   zeigt **Files**, die ausklappbare **Objects**-Auswahl und die
   **Overall view**. Die Dateiansicht zeigt Icon, Pfad, Typ, Rolle, Byteanzahl und
   Änderungsstern. Objektwahl und markierte Zeile beziehen sich auf dieselbe ID.
3. `main.txt` oder `style.css` doppelklicken oder über die Objektauswahl öffnen.
   Text, HTML und CSS werden als Quelltext mit dem bestehenden Editor bearbeitet,
   einschließlich Makros und Auswertungsblöcken. Die globale Toolbar wirkt auf
   diesen sichtbaren Editor. **Files** kehrt zur Dateiliste zurück.
4. Die lokalen Buttons bieten **New file**, **Import files**, **Export selected
   file**, **Rename**, **Replace**, **Delete**, Hauptdokument- und CSS-Auswahl.
   Dieselben Actions stehen im Kontextmenü der Dateiliste; Tooltips erklären die
   Icons. Bei schmalem Fenster sind weitere Buttons im Toolbarüberlauf erreichbar.
5. **New file** legt Text, HTML-Quelltext oder CSS mit internem relativem Pfad an.
   Import übernimmt unabhängige Dateikopien. Bei Namenskonflikten sind Ersetzen,
   anderer Name und Abbrechen möglich. Ein Mehrfachimport ist ein Dateiaktionsschritt.
6. Die beiden gebogenen Pfeile **Dateiaktion rückgängig** und **Dateiaktion
   wiederholen** bedienen ausschließlich Dateiaktionen. Sie haben keine
   Tastaturbindung. Ctrl+Z bleibt Text-Undo und bewirkt in der Dateiliste kein Datei-Undo.
7. Bilder lassen sich betrachten und ersetzen; die vorherige Version bleibt
   über Datei-Undo verfügbar. Audio und sonstige Dateien werden nur verwaltet
   und exportiert, ohne Wiedergabe oder Ausführung. Ihre Auswahl öffnet die
   Dateiansicht. Die Bildansicht zeigt seit M11 Pfad, Format und Pixelmaße;
   nicht darstellbare Bilder bleiben mit einer Fehlermeldung zur Verwaltung ausgewählt.
8. Über das normale **Save** oder **Save As** das ganze Dokument sichern.
   Die vorgeschlagene Dateiendung ist `.zip`; bei einem Namen ohne Endung
   ergänzt der Speicherdialog sie. Explizit angegebene andere Endungen bleiben
   möglich. Einfache Textdateien erhalten keine neue automatische Endung.
9. Den Tab schließen und über **Open** wieder öffnen. Ein bereits geöffnetes
   Dokument wird wieder ausgewählt. Texttabs und MultiDocument-Tabs können
   gleichzeitig offen sein.

Objektwechsel erhalten Cursor/Auswahl, Scrollposition, Zoom, Umbruch und Text-Undo.
Löschen und Ersetzen erhalten alte Editorversionen für Datei-Undo, brechen deren
Jobs aber endgültig ab. Speichern leert keine Historie. Export schreibt den
aktuellen Objektstand atomar und markiert das Archiv nicht als gespeichert.
Umbenennen schreibt keine Verweise in anderen Texten um.

**Overall view** öffnet seit M10 das komponierte Hauptdokument; **Refresh view**
erzwingt einen Neubau der aktuellen Inhaltsansicht ohne Seitenwechsel. Ungespeicherte Änderungen werden
berücksichtigt, Fehler behalten den letzten guten Stand und erscheinen im Output.
HTML-Objekte werden im Subeditor weiterhin als Quelltext bearbeitet.
M13 stellt den verfügbaren [Anzeigezustand nach Schließen](display-state.md)
lokal wieder her; ohne passendes Profil erscheint die Dateiansicht.
M07 ergänzt den [Sprachkern](render.md) als einzeln testbare Kompositionsschicht.
M08 ergänzt die [Include-/Ressourcenauflösung](resources.md) auf Bestandssnapshots.
M09 ergänzt die [Darstellung gespeicherter Auswertungen](evaluations.md), ohne
die vorhandenen Quelltexteditoren oder deren Auswertungsausgabe zu verändern.
M10 verbindet dies mit der [sichtbaren Gesamtansicht und Aktualisierung](views.md).
M12 ergänzt die [Linknavigation](navigation.md): Back/Forward auf der Haupttoolbar,
Zum Hauptdokument und Objekt bearbeiten im lokalen Navigationsmenü.

## Öffnen und Fehler

Der gemeinsame Open-Dialog akzeptiert weiterhin beliebige Textdateien.
Die Endung `.zip` (ohne Unterscheidung der Groß-/Kleinschreibung) oder eine
ZIP-Signatur führt zum MultiDocument-Lader. So bleiben reguläre ZIP-Archive auch
unter anderen Dateinamen erkennbar. Als ZIP erkannte Dateien werden nicht bei
einem Archivfehler als Text geöffnet.

Nur ein vollständig gültiges [MultiDocument-Archiv](format-v1.md) wird als neuer
Tab veröffentlicht. Normales ZIP ohne Manifest, unbekannte Formatversion,
fehlende Objekte, beschädigte Archive oder ungültige Textdateien melden einen
Fehler. Der zuvor aktive Tab, dessen Bearbeitungen und Objektauswahl bleiben
erhalten. Die Meldung erscheint im Dialog und im Output-Fenster.

Vorhandene Dateien werden beim Speichern erst nach geprüftem ZIP-Abschluss
atomar ersetzt. Save-As-Abbruch oder Commitfehler behalten den bisherigen
Archivpfad und den bearbeiteten Bestand. Save/Discard/Cancel und fehlgeschlagenes
Speichern beim Schließen laufen über den gemeinsamen [Tabvertrag](tabs.md).
Der Stern im äußeren Tab bezeichnet den gemeinsamen Speicherstatus.

## Technische Anbindung

`MultiDocumentEditor` unter `src/ui/multidocument/` ist das sichtbare
Meta-Widget. Es besitzt eine MultiDocumentSession und einen
ArchiveStore. Die Sitzung bleibt die einzige Quelle für Metadaten und aktuelle
Objektbytes; die UI erstellt keine zweite autoritative Datenkopie.

`MultiDocumentTab` adaptiert das Widget an die globalen Dateiaktionen.
Speicherstatus und Pfad kommen aus der Sitzung. M06 liefert bei sichtbarem
Quelltext dessen Editor als `activeEditor()`, in Dateien-/Medienansichten nullptr.
`textEditors()` umfasst auch verborgene und für Datei-Undo erhaltene Editoren.
Globale Text-/Makroaktionen bedienen keine verborgene Auswahl. Einfache Texttabs
und Subeditoren verwenden dieselbe Registry und denselben Makrodienst.

Jede Inhaltsversion besitzt über einen QObject-Anhang ObjectView ihr Widget.
Das Meta-Widget führt nur schwache Zeiger; Datei-Historie und Sitzung bestimmen
die Lebensdauer. So bleibt Text-Undo beim Wiederherstellen erhalten und
verworfenes Datei-Redo gibt seine Editoren frei. Der Editor verwendet direkt das
QTextDocument der Objektsitzung mit öffentlichem QPlainTextDocumentLayout.
Jobs prüfen zusätzlich zur Textspanne die Inhaltsversion und deren Generation.
Datei-Undo reaktiviert keine alten Aufträge. Diagnosemeldungen nennen Archiv
und internen Pfad. Textänderungen aktualisieren nur Größe und Änderungsstern;
sie bauen keine Auswahlwidgets neu auf.

Bildansicht und Paketbilder verwenden seit M11 denselben ImageDecoder mit
QImageReader und einem Limit von 32 Mi Pixel je Bild. SVG-Prüfung und Budgets
gelten in beiden Ansichten; Details stehen unter [Medien](media.md).
Nicht darstellbare Bilder oder ungültiger UTF-8-Quelltext melden einen Fehler;
die Objektbytes bleiben verwaltbar und exportierbar.

`MainWindow::openDocument` erzeugt, lädt und validiert einen Kandidaten vor
seiner Registrierung im Tabcontainer. Der Dateidialog ist davon getrennt.
Die typabhängige Standardendung ergänzt den M04-Vertrag über `defaultSuffix()`;
für normale Texttabs bleibt sie leer.

Die UI-Tests erzeugen Screenshots in `build/toylisp-multidocument-screenshot.png`
und `build/toylisp-multidocument-narrow-screenshot.png`. M06 ergänzt
`build/toylisp-multidocument-editor-screenshot.png`,
`build/toylisp-multidocument-files-screenshot.png` und
`build/toylisp-multidocument-editor-narrow-screenshot.png`.
Die M06-Editor-/Dateiansichten wurden gesichtet. Die Dialogtests verwenden
das Offscreen-Backend; native Desktop-
Dialoge und Windows wurden nicht manuell geprüft.

Weitere Etappen und Nachweise stehen im [Umsetzungsplan](implementation-plan.md)
und [Testplan](test-plan.md).
