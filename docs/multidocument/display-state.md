# MultiDocument: Lokalen Darstellungsstand wiederherstellen

Seit [2.5](widgets.md) liegt die Implementierung in der Widgets-Bibliothek.
LocalStateStorage/SettingsStateStorage werden ausdrücklich vom Host gewählt;
ToyLisp behält seine bisherige Zuordnung. Ohne Speicher findet keine lokale
Persistenz statt. Format und Wiederherstellungsvertrag bleiben erhalten.

Stand: 29. November 2026. M13 ist implementiert; M14 ergänzt die
[Gesamtabnahme](acceptance.md). Diese Erweiterung ändert weder ZIP noch Manifestformat.

## Bedienung und Umfang

Nach Speichern und nach einem bestätigten Schließen merkt sich ToyLisp den
Darstellungsstand eines MultiDocuments lokal. Beim erneuten Öffnen wird die
zuletzt aktive Seite wiederhergestellt:

| Seite | Gespeicherter Zustand |
| --- | --- |
| Text-/HTML-/CSS-Subeditor | Objekt-ID, Typ, Cursor/Auswahl, oberste sichtbare Textstelle, horizontales Scrollen, Schriftgröße und Zeilenumbruch. |
| Gesamtansicht | Aktuelles Hauptobjekt, Cursor/Auswahl, Leseposition und Schriftgröße. |
| Inhaltsansicht | Objekt-ID, Typ, Cursor/Auswahl, Leseposition und Schriftgröße. |
| Bildansicht | Objekt-ID, Typ und beide Scrollpositionen. |
| Dateiansicht | Ausgewähltes Objekt mit Typ und beide Scrollpositionen. |

Auch bereits geöffnete, inzwischen verborgene Subeditoren und Views behalten
ihre Einstellungen. Sie werden beim Wiederöffnen nicht alle erzeugt oder
komponiert. Ihr gespeicherter Zustand wird erst bei der ersten Aktivierung
angewendet. Ein bewusst angeklickter Link mit Anker beziehungsweise ein neuer
Linkbesuch bestimmt dabei die Leseposition; der gespeicherte Zoom bleibt nutzbar.

Die Wiederherstellung verwendet die neu geladenen Archivquellen. Sie führt keine
Auswertungsblöcke, Python-Makros, Provideranfragen oder externen Links aus. Eine
aktive Gesamt-/Inhaltsansicht wird wie gewohnt aus dem aktuellen Bestand neu
komponiert. Gerenderte Inhalte werden nicht lokal gespeichert.

Die Text- und Datei-Undo-Historien sowie Interpreter-/Jobzustände werden nicht
persistiert. Auch der Zurück-/Vorwärtsverlauf beginnt frisch; eine wiederhergestellte
Inhalts-/Gesamtansicht ist lediglich dessen neuer Ausgangspunkt. Einfache Texttabs
behalten ihr bisheriges Verhalten: nach Öffnen 12 Punkt und NoWrap.

## Zuordnung zu Archiven

Der lokale Schlüssel besteht aus einem SHA-256-Hash über den kanonischen äußeren
Archivpfad, ein Nullbyte und die Dokument-UUID des Manifests. Bei nicht kanonisch
auflösbaren Pfaden dient der bereinigte absolute Pfad als Ersatz.
Objekte innerhalb dieses Profils werden über ihre stabilen UUIDs und Typen
zugeordnet. Eine Umbenennung kann deshalb denselben Subeditor wiederfinden.

- Zwei Kopien mit derselben Dokument-UUID an verschiedenen Pfaden besitzen
  getrennte Profile. Gleiche interne Dateinamen vermischen keine Einstellungen.
- Dieselbe Datei über einen kanonisch gleichwertigen Pfad verwendet dasselbe Profil.
- **Speichern unter** schreibt nach erfolgreichem Archivsave den aktuellen
  Darstellungsstand unter die neue Zuordnung. Das alte Profil bleibt unverändert.
- Abbruch oder Fehler von Speichern unter behalten Pfad und bisheriges Profil.
- Verschieben/Kopieren mit einem externen Dateimanager übernimmt das lokale
  Profil nicht automatisch. Eine neue Dokument-UUID am alten Pfad startet frisch.
- Noch nie gespeicherte MultiDocuments besitzen kein dauerhaftes Archivprofil.

## Zeitpunkt und Fehlerverhalten

`MultiDocumentEditor::save` speichert die Metadaten nach einem erfolgreichen
Archivsave. Zusätzlich ruft MainWindow den virtuellen `DocumentTab::saveDisplayState`
nach einer akzeptierten Tab-Schließfrage auf. Beim Anwendungsschluss geschieht
dies erst nach allen erfolgreich abgeschlossenen Schließfragen. Cancel allein
schreibt keinen neuen Darstellungsstand; ausdrücklich zuvor ausgeführtes Speichern
bleibt selbstverständlich wirksam. Destruktoren speichern nichts.

Nur Betrachten, Scrollen, Zoomen oder Navigieren verändert weder Quelltext,
Dirty-Status noch ZIP-Bytes und verursacht keine Speicherfrage. Die lokale
Speicherung beim Schließen darf das Archiv nicht neu schreiben. Scheitern lokale
Settings, erscheint eine Meldung im Output. Ein erfolgreich gesichertes Archiv
bleibt trotzdem erfolgreich gesichert; auch Schließen wird dadurch nicht blockiert.

Discard speichert ausschließlich die momentanen Anzeigemetadaten, keine
verworfenen Quellinhalte. Ein ungespeichertes neues Objekt entsteht beim Öffnen
nicht wieder. Ein vorhandenes Objekt verwendet die tatsächlich gespeicherten
Bytes und begrenzt eine inzwischen zu große Auswahl/Position entsprechend.

## Sichere und verzögerte Wiederherstellung

Ein fehlendes aktives Ziel, ein geänderter Objekttyp oder eine andere
Hauptdokumentmarkierung führt zur Dateiansicht. Scheitert der notwendige View-Build,
bleibt das Archiv geöffnet und die Dateiansicht verwendbar; die normale
Kompositionsdiagnose erklärt den Fehler. Einzelne ungültige Seiteneinträge werden
ignoriert, unbekannte Versionen und beschädigte Gesamtprofile verworfen.

Cursor- und Scrollwerte werden auf gültige Bereiche begrenzt; Schriftgrößen
bleiben bei 1–96 Punkt. Bei unverändertem Inhalt und gleicher Fenstergeometrie
soll dieselbe Lesestelle sichtbar sein. Bei geändertem Text, anderen Schriftmetriken
oder einer anderen Fensterbreite ist die Wiederherstellung entsprechend angenähert.
Fenstergeometrie und geänderte Inhalte werden dadurch nicht rekonstruiert.

QPlainTextEdit berechnet umgebrochene Blöcke teilweise erst bei Bedarf. Deshalb
wird die oberste Textstelle in eine Zeile des neuen Layouts übersetzt, statt
einen alten numerischen Scrollwert als unveränderliche Zeilennummer anzunehmen.
Eine einmalige verzögerte Layoutkorrektur darf spätere Benutzereingaben nicht
überschreiben: Seitenwechsel, Cursor/Auswahl, Zoom, Umbruch, Scrollaktionen und
Quellrevision werden berücksichtigt. Sie verschiebt auch keinen Fokus zurück.

## Lokales Datenformat und Code

`libs/multidocument/src/widgets/displaystate_p.h` und `displaystate.cpp` definieren
DisplayStateStore und die Metadaten. ToyLisp wählt dafür
`SettingsStateStorage("ToyLisp", "ToyLisp")`; der Schlüssel bleibt
`multidocument/displayStateV1/<hash>`. Der Wert ist kompaktes JSON mit Version 1,
Archivpfad, Dokument-ID, aktivem Seitenindex und Seiteneinträgen. Er enthält keine
Quellbytes, Dateipayloads, HTML-Kandidaten, Historien oder ausführbare Zustände.
Die Grenze beträgt 4 MiB und höchstens `2 * maxObjects + 2` Seiteneinträge.
Es wird nur die Schriftgröße gespeichert; die aktuelle Schriftfamilie bleibt
Sache der Anwendung.

`displaypersistence.cpp` erfasst und restauriert die Widgets. Gemeinsame
Positionshelfer in `navigation.cpp` bedienen auch den sitzungslokalen Verlauf.
`MultiDocumentTab` leitet den Speicherhook weiter; der Standard im allgemeinen
Tabvertrag tut nichts. Sitzungen, Archivadapter und Renderer sind unabhängig von
QSettings. Die Zuordnung bleibt eine lokale UI-Aufgabe.

## Prüfung

`toylisp_multidocument_display_tests` prüft S01–S04 und die M13-Anteile von
G02–G03 mit realen MainWindow-/MultiDocument-Widgets im Offscreen-Backend.
Enthalten sind Tab- und Anwendungsschluss, alle Seitenarten, verborgene Editoren,
Auswahl/Lesestelle/Zoom/Wrap, unabhängige Kopien und Save As, Discard und Cancel,
fehlende/geänderte Ziele, gescheiterter View-Build, defekte/überlange Metadaten,
Benutzereingaben vor der Layoutkorrektur und ein tatsächlicher Settings-Schreibfehler.
Die Tests vergleichen ZIP-Bytes und prüfen leere Historien sowie ausbleibende
Jobs/externe Aufrufe. Native Dialoge, Desktop-Browserstart und Windows sind damit
nicht verifiziert.
