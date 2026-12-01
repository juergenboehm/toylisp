# MultiDocument: Umsetzungsplan

Stand: 30. November 2026. M01–M14 sind umgesetzt; die automatisierte Gesamtabnahme
ist abgeschlossen. Native Dateidialoge und Browserstart sind vom Benutzer bestätigt;
Details und Plattformgrenzen stehen im [Abnahmeprotokoll](acceptance.md).

Die spätere Abtrennung aus ToyLisp hat einen eigenen
[Bibliotheksplan](library-extraction.md): 1.1–1.4 sind abgeschlossen.
Core, Archive und Sessions liegen jetzt im eigenständig baubaren Unterprojekt
`libs/multidocument/` mit Installation, öffentlichen Export-/Versionsheadern und
komponentenweiser CMake-Paketsuche. Die abschließende
[Matrixabnahme 1.4](library-acceptance.md) ist bestanden. Der allgemeine
[Renderer-Vertrag 2.1](renderer-contract.md) bindet bereits die bestehenden Views
an; Quell-/Profiltrennung und Editor-Schnittstellen folgen ab 2.2.

Abschlussnotizen älterer Etappen beschreiben den damaligen Stand. Ihre Hinweise
auf spätere Etappen sind historische Abgrenzungen, keine aktuellen offenen Arbeiten.
Die dortigen unteren Quell-/Testpfade und Targetnamen stammen aus der Zeit vor
1.2; aktuelle Pfade und Build-Namen stehen in der folgenden Aufteilung und im
Bibliotheksplan.

- Verbindlicher Funktionsumfang: [Spezifikation](README.md)
- Zugehörige Testfälle: [Testplan](test-plan.md)

## Arbeitsweise

Etappen werden in der angegebenen Reihenfolge abgeschlossen. Jede Etappe ist ein
eigenständig reviewbarer Änderungssatz mit klarer Abnahme; bei Bedarf besteht sie
aus mehreren kleinen Commits. Eine Etappe ist fertig, wenn ihre gezielten Tests,
die berührten vorhandenen Regressionen und ihre Dokumentationsanpassungen passen.
Kein späterer UI-Schritt darf eine ungetestete Grundschicht nachträglich ersetzen.

Vor jeder Etappe gelten die tatsächlichen AGENTS.md-Regeln und vorhandenen
Benutzeränderungen. Tests und Dokumentation werden zusammen mit der jeweiligen
Implementierung ergänzt. Die Testfälle dieses Plans sind Soll-Fälle; ausgeführte
Nachweise stehen ausdrücklich bei den abgeschlossenen Etappen.

## Technische Aufteilung

Modell, Manifest und Pfade sind mit M01 vorhanden, der Archivadapter mit M02,
die QtGui-Objektsitzungen und Dateiaktionshistorie mit M03. Seit Auslagerung 1.2
liegen diese drei Komponenten unter `libs/multidocument/`.
M04 ergänzt den gemeinsamen Tabvertrag und seine Anbindung im Hauptfenster.
M05 ergänzt die MultiDocument-Shell mit Dateiansicht und Archiv-I/O;
M06 ergänzt Subeditoren, vollständige Dateiverwaltung und Bildbetrachter.
M07 ergänzt den Einzelquellen-Sprachkern und abgetrennte Qt-Kandidaten.
M08 ergänzt Include-/Paketressourcenauflösung, M09 gespeicherte Auswertungen und
Sanskrit-Verse-Darstellung. M10 ergänzt Gesamtansicht und Aktualisierungszyklus.
M11 vervollständigt Bildansicht und Ressourcenverwaltung. Die Reihenfolge der
verbleibenden Etappen ist unverändert. M12 ergänzt Linknavigation und Verlauf.
M13 ergänzt lokale Anzeigemetadaten und Wiederherstellung ohne Archivänderung.
Die folgende Aufteilung beschreibt den realisierten technischen Zustand:

| Bereich | Aktueller Ort | Verantwortung |
| --- | --- | --- |
| Bestand und Manifest | `libs/multidocument/`, Core | Objektidentitäten, Pfade, Bytes, Versionierung, Referenzen, Speicherstatus |
| Archivadapter | `libs/multidocument/`, Archive | QuaZip lesen/schreiben, Fehler und atomarer Abschluss |
| Text-/Objektsitzungen | `libs/multidocument/`, Sessions (QtGui) | Autoritativer Textstand, Dokumentlebensdauer und Undo-Erhaltung |
| Komposition | `src/multidocument/render/` | Eingabemodi, eigene Tags, Includes, Quellenzuordnung, Sanskrit-Formatierung |
| Meta-Widget und Verwaltungsansicht | `src/ui/multidocument/` | Subeditoren, Dateiansicht, Bildansicht, lokale Actions |
| Äußere Tabs | `src/ui/` | Gemeinsamer Vertrag für einfache Editor- und MultiDocument-Tabs |
| Regressionen | `libs/multidocument/tests/` sowie `tests/` und `tests/fixtures/multidocument/` | Untere Bibliothekstests und Anwendungsregressionen mit kleinen Offline-Fällen |

Der bestehende `toylisp_core` bleibt QtCore-only. MultiDocument-Modell und
Archivadapter benötigen keine Widgets. QTextDocument-bezogene Funktionen werden
bei Bedarf in einer getrennten QtGui-Schicht gehalten. Widgets liegen weiterhin
in der UI-Schicht. Sanskrit-Library, Prozesskanal und Provideradapter bekommen
keine Abhängigkeit vom neuen Meta-Widget.

### Lebensdauer und eindeutiger Textstand

Ein Objekt hat genau einen autoritativen bearbeitbaren Textstand. Die
Archivserialisierung und der Composer lesen diesen Stand, einschließlich
ungespeicherter Änderungen. Eine zweite, veraltete Bytekopie darf ihn beim
Speichern nicht überschreiben.

Textdokumente gehören zu einer Objektsitzung mit einer Lebensdauer über den
sichtbaren Editorwechsel hinaus. Ein Editor darf beim Umschalten nicht über
`setPlainText` mit demselben Inhalt neu initialisiert werden: das würde Undo und
weitere Zustände verlieren. Eine getrennte Sitzungsverwaltung muss ebenso
Löschen/Ersetzen und Datei-Undo abbilden. QPlainTextEdit-spezifische Layoutdetails
gehören zur Editor-Anbindung, nicht in das QtCore-Modell.

Dateikommandos behalten entfernte beziehungsweise ersetzte Objektsitzungen so
lange, wie sie für Undo/Redo benötigt werden. Ein wiederhergestellter Text bekommt
seine vorherige Historie zurück. Die Abbruchmarkierung alter Jobs wird dabei
nicht rückgängig gemacht.

### Build und Ressourcen

```text
aktueller Bestand mit Revision
    -> konsistenter Quell-/Ressourcen-Snapshot
    -> Kontextparser und Include-Auflösung mit Quellenbezug
    -> zusammengesetztes HTML, Styles und interne Ressourcen
    -> neues, zunächst unsichtbares QTextDocument
    -> bei Erfolg Veröffentlichung; bei Fehler altes Ergebnis behalten
```

Parser und Composer werden von der Editor-Ereignisbehandlung getrennt. Die
vorhandene widget-unabhängige Blockerkennung wird nach Möglichkeit
wiederverwendet; es entsteht keine zweite Auswertungssemantik. Eigene Tags
brauchen kontextbewusste Erkennung, insbesondere für Codebereiche. Eine globale
Regex-Ersetzung von Tags ist dafür ungeeignet.

Jede Referenz behält ihren Ursprungsdateipfad, auch nach Includes und
Markdown-Umwandlung. Eine interne URL-/Ressourcenauflösung verbindet den Viewer
mit dem Objektbestand. Relative Verweise dürfen nicht erst nach dem Zusammenfügen
pauschal gegen das Hauptdokument aufgelöst werden.

Vor der Veröffentlichung werden benötigte Ressourcen und die tatsächliche
Qt-Dokumenterzeugung geprüft. Von Qt spät angeforderte Bilder/Styles dürfen
fehlende Dateien nicht still durch Platzhalter verdecken. Der Kandidat und seine
Ressourcen bleiben nach Veröffentlichung ausreichend lange gültig.

Für die erste Stufe genügt eine zusammenfassende, ereignisgesteuerte
Aktualisierung; ein neuer Workerprozess ist nicht vorgesehen. Auch bei einer
späteren asynchronen Komposition entscheidet die Bestandsrevision, welches
Ergebnis noch veröffentlicht werden darf.

## Etappen

### M01 — Abhängigkeiten, Formatvertrag und Minimalmodell

**Voraussetzung:** diese Spezifikation.

**Änderung:** QuaZip passend zum Qt5-Kit in CMake entdecken und kapseln. Keine
private Qt-API und keine automatische Netzinstallation beim normalen Build.
Das JSON-Schema der Formatversion 1, stabile Objektidentitäten und kanonische
Archivpfade festlegen. Ein Minimalmodell mit Hauptdokument-/CSS-Auswahl und
neuem Bestand aus main.txt/style.css bereitstellen.

Für die Erweiterung ist Qt 5.15.13 als verfügbare technische Grundlage
festgelegt. M01 hat das CMake-Minimum auf 5.15.13 angehoben und die Anforderungen
in README.md sowie AGENTS.md angepasst. Markdown verwendet später
die native Qt-Unterstützung; eine zusätzliche Markdown-Bibliothek und eine
Kompatibilitätsschicht für ältere Qt-Versionen sind nicht vorgesehen.

**Abnahme:** Schema-/Pfadregeln und Abhängigkeiten sind dokumentiert; der
bestehende Editor baut weiterhin. Ein Modell kann ohne Widgets erzeugt und
serialisierbare Metadaten können validiert werden.

**Tests:** F01–F03, bestehende Konfiguration und Kernregressionen.

**Abgeschlossen am 29. November 2026:**

- QtCore-only-Modell unter `src/multidocument/` mit main.txt/style.css,
  stabilen IDs und transaktionalen Minimaländerungen.
- [Formatvertrag Version 1](format-v1.md), [JSON-Schema](manifest-v1.schema.json)
  und zentrale Grenzen; Manifest-Parsing/Serialisierung ohne Archiv-I/O.
- [QuaZip-Einrichtung](dependencies.md), Dependency-Target `toylisp_zip`
  und verständlicher Konfigurationsfehler bei fehlendem Paket.
- `toylisp_multidocument_tests`: F01–F03 mit 92 bestandenen Qt-Testprüfungen;
  QCoreApplication ohne QtGui-/Widgets-Verknüpfung.
- Konfiguration und vollständiger Build in `build` und `cmake-build-debug`
  mit Qt 5.15.13 und lokalem QuaZip 1.7.2 erfolgreich.
- Vollständiges CTest in `build`: 9/9 bestanden; wegen der bekannten
  Socket-/Dateibeschränkungen außerhalb der Sandbox ausgeführt.
  Separater Qt-freier Sanskrit-Build und CTest: 1/1 bestanden.
- Clang-Format-Prüfung und `git diff --check` erfolgreich.

Zum Abschluss von M01 waren Archiv-Roundtrip, Dateiaktionshistorien, Subeditoren
und Views noch offen. Der Archivteil wird in M02 ergänzt.

### M02 — Archiv-Roundtrip und atomare Sicherung

**Voraussetzung:** M01.

**Änderung:** Archive in einen temporären Kandidatenbestand laden; erst nach
vollständiger Prüfung übernehmen. Objektbytes und Manifest schreiben,
ZIP-Abschluss prüfen und danach atomar committen. Export als Einzeldatei.
Archivfehler bleiben von Inhalts-/Buildfehlern unterscheidbar.

**Abnahme:** Text, Unicode-Pfade, Unterordner und Binärdaten überleben den
Roundtrip. Abgebrochene/fehlgeschlagene Operationen verändern weder bisherige
Dateien noch den aktiven Bestand. ZIP ohne Manifest wird erklärt zurückgewiesen.

**Tests:** A01–A06.

**Abgeschlossen am 29. November 2026:**

- Separates QtCore-only-Target `toylisp_multidocument_archive` mit `ArchiveStore`,
  ohne Widgets oder bestehende UI-/Evaluatorabhängigkeiten.
- Vollständige Kandidatenprüfung vor Bestandsübernahme: ZIP-Struktur,
  UTF-8-/Pfadregeln, Eintragsarten, Größenlimits, Manifestabgleich und CRCs.
  Eintragspositionen umgehen QuaZips kürzere Grenze bei der Namenssuche;
  die vereinbarten 1024 Pfadbytes funktionieren auch beim Lesen.
- Atomare Sicherung eines vollständigen Wert-Snapshots und atomarer
  Einzelobjektexport über den austauschbaren `AtomicOutput`-Vertrag.
  QuaZip darf das QSaveFile nicht selbst committen; ZIP-Abschluss wird geprüft,
  bevor der explizite Commit erfolgt. Kein direkter Schreib-Fallback.
- `MultiDocument::fromManifest` übernimmt Metadaten und Payloads transaktional.
  Unbekannte Binärdaten und Zeilenenden bleiben bytegenau erhalten.
  Fehler und Abbrüche lassen bestehende Ziele unverändert und erzeugen keine
  unvollständige neue Zieldatei.
- A01–A06 auf Archivebene in `toylisp_multidocument_archive_tests` umgesetzt:
  49 bestandene Qt-Testprüfungen, einschließlich injizierter
  Öffnungs-/Schreib-/ZIP-Abschluss-/Commitfehler. Unabhängiger Python-ZIP-Leser
  und Rückweg mit ZIP64-Headern und optionalen Verzeichniseinträgen bestanden.
- Vollständiger Build in `build` und `cmake-build-debug` mit Qt 5.15.13 und
  QuaZip 1.7.2 erfolgreich. Vollständiges CTest in `build`: 10/10 bestanden,
  wegen Socket-/Dateibeschränkungen außerhalb der Sandbox.
  Separater Qt-freier Sanskrit-Build und CTest: 1/1 bestanden.
- Clang-Format-Prüfung und `git diff --check` erfolgreich.

Der Adapter ist synchron und speichert keinen aktuellen Archivpfad oder
Clean-/Dirty-Zustand. Speichern unter verwendet einen anderen Zielpfad; Erfolg
und Fehler sind auf dieser Ebene getestet. Zum Abschluss von M02 blieben
Pfadwechsel, Textsitzungen, Undo-Historien und Speicherstatus M03–M05 vorbehalten;
M03 ergänzt deren Sitzungsebene, spätere Etappen ihre UI-Anbindung.
M02 führt keine neuen Bedienelemente ein.

### M03 — Dateiaktionen und gemeinsame Strukturhistorie

**Voraussetzung:** M01–M02.

**Änderung:** Anlegen, Import, Ersetzen, Umbenennen, Löschen und Auswahländerungen
als reversible Dateiaktionen umsetzen. Konfliktentscheidungen über einen
testbaren Vertrag an die UI übergeben. Text-/Objektsitzungs-Lebensdauer und
gemeinsamen Clean-/Dirty-Zustand aufbauen.

**Abnahme:** Undo/Redo erhält Identitäten und nicht gespeicherte Inhalte.
Speichern, Textänderungen und Strukturänderungen werden beim Speicherstatus
korrekt zusammengeführt. Kein automatisches Umschreiben von Quellverweisen.
Vorwärtszweige und unabhängige Text-Historien werden korrekt behandelt.

**Tests:** U01–U06, A03–A05.

**Abgeschlossen am 29. November 2026:**

- Getrenntes QtGui-Target `toylisp_multidocument_sessions` ohne QtWidgets.
  [Sitzungsvertrag](sessions.md) für autoritative Textstände, Metadaten,
  Inhaltsversionen, Konflikte, Historien und Speicherstatus dokumentiert.
- Anlegen, Importbatches aus Dateien/Bytes, Ersetzen, Umbenennen, Löschen und
  Hauptdokument-/Stylesheetauswahl als reversible Dateiaktionen implementiert.
  Namenskonflikte haben einen testbaren Cancel-/Rename-/Replace-Vertrag.
  Auch ein Abbruch nach vorbereiteten Ersetzungen veröffentlicht nichts.
- Langlebige ObjectSessions mit einmalig bei Bedarf erzeugten Quelltext-
  QTextDocuments erhalten unabhängige Text-Historien. Datei-Undo hält die
  passenden Inhaltsversionen; ein neuer Dateischritt verwirft nur Datei-Redo.
  Originalbytes bleiben beim bloßen Öffnen und nach Rückkehr zum Ausgangstext
  erhalten. Ungültiges UTF-8 bleibt exportierbar und wird beim Textöffnen erklärt.
- Entfernen/Ersetzen und entsprechende Undo-/Redo-Wechsel invalidieren die alte
  Inhaltsinstanz/Generation dauerhaft für vorherige Aufträge. Umbenennen erhält
  sie. Job-Cancellation-Signal und Ergebnisprüfung sind als Integrationsvertrag
  vorhanden; reale Editor-/Job-Anbindung folgt in M06.
- Speicherstatus vergleicht Metadaten und aktuelle Bytes mit dem tatsächlich
  gesicherten Snapshot. Pfad und Cleanmarker ändern sich erst nach erfolgreichem
  Archiv-Commit. Export, Fehler und Abbruch erhalten Vergleichsstand/Historien.
  Eine spätere Textänderung während I/O bleibt dirty.
- U01–U06 sowie Sitzungsteile von A02–A05 in
  `toylisp_multidocument_session_tests`: 48 bestandene Qt-Testprüfungen,
  keine Skips. Darunter echte Text-Undo-/Redo-Operationen, zwei Ersetzungsversionen,
  Konflikte, Freigabe verworfener Versionen, Commitfehler, Abbruch und Zeilenenden.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich.
  Vollständiges CTest in `build`: 11/11 bestanden, wegen Socket-/Dateizugriffen
  außerhalb der Sandbox. Bestehende optionale Live-/Paketproben bleiben übersprungen;
  keine Live-Anfragen. Separater Qt-freier Sanskrit-Build und CTest: 1/1 bestanden.
- Clang-Format-Prüfung und `git diff --check` erfolgreich.

M03 fügt keine Toolbar oder Tastaturbindung hinzu. QPlainTextEdit-spezifisches
Layout, Editorzustände und echte Job-Cancellation werden in M06 angebunden.
Dialog-/Tabintegration und gemischte äußere Tabs folgen ab M04. Die bestehenden
einfachen Editorfenster bleiben unverändert.

### M04 — Vertrag für gemischte äußere Tabs

**Voraussetzung:** M03.

**Änderung:** Gemeinsamen Dokumenttab-Vertrag für Dateipfad, Speichern,
Speicherstatus, Schließen, aktiven Texteditor, Diagnosen und Job-Lebensdauer
einführen. Zunächst den einfachen Editor daran anbinden.

Alle direkten Annahmen in MainWindow prüfen: aktuelle Editorauflösung,
Tabschleifen, Titel, Makro-/Evaluierungszähler, Interpreterwechsel, Restart,
Close und Anwendungsschluss. Ein aktueller Tab ist nicht immer selbst Editor.

**Abnahme:** Das Verhalten einfacher Texttabs bleibt vollständig erhalten.
Save/Discard/Cancel und Job-Abbruch funktionieren über den gemeinsamen Vertrag;
es gibt keine ungeprüften Editor-Casts in gemischten Tabpfaden.

**Tests:** G01–G02, E01, bestehende Fenster-, Datei-, Block- und Makrotests.

**Abgeschlossen am 29. November 2026:**

- [Dokumenttab-Vertrag](tabs.md) als QObject-Adapter für ein äußeres Widget
  implementiert. `TextDocumentTab` bindet den bisherigen Editor an, ohne ein
  zusätzliches Wrapper-Widget oder ein neues Textdokument zu erzeugen.
- MainWindow löst Datei-I/O, Titel, Dirty-Markierung, Pfad und Schließen über
  DocumentTab auf. Aktiver Texteditor und alle zugehörigen Editoren sind
  getrennte Abfragen; kein Editor-Cast eines äußeren Tab-Widgets bleibt übrig.
- Textaktionen adressieren nur den aktiven Editor und sind ohne Textziel
  deaktiviert. Dateiaktionen bleiben für ein reines Anzeigeziel verfügbar.
  Auswahl, Wrap, Zoom, Undo und Standalone-Dateiverhalten bleiben erhalten.
- Aktivitätszählung, Escape, Makro-Neustart, Interpreterwechsel und
  Anwendungsschluss berücksichtigen auch verborgene Editoren.
  Bestehende globale Registry und Makrodienst werden weiterverwendet.
- Job-Abbruch erfolgt vor modalen Schließ-/Speicherpfadfragen. Beim
  Anwendungsschluss wird der gemeinsame Makro-Worker vor Nachfragen gestoppt.
  QPointer und Dokumentidentitäten schützen den ursprünglichen Empfänger beim
  Wechsel/Verschieben von Tabs während einer Nachfrage.
- Fensterabbau trennt Benachrichtigungen und zerstört die Tab-Widgets vor den
  Diensten und Verwaltungsdaten. Der neue gemischte Tabtest deckt diesen
  Lebensdauerpfad ab.
- `toylisp_document_tab_tests`: 21 bestandene Qt-Testprüfungen, keine Skips.
  G01/G02/E01 auf Vertragsebene mit echten Editoren und generischem
  zusammengesetztem Testtab geprüft: Save/Discard/Cancel, Save-As-Abbruch/-Fehler,
  äußere Titel/Pfade, Zielwechsel, verschobene Tabs, verborgene Evaluierungen
  sowie echte Python-Makros und Worker-Neustart/Interpreterwechsel.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich.
  CTest in `build`: 12/12 bestanden, wegen Socket-/Dateizugriffen außerhalb
  der Sandbox. Separater Qt-freier Sanskrit-Build und CTest: 1/1 bestanden.
  Bestehende optionale Live-/Paketproben bleiben übersprungen; keine Live-Anfragen.
- Clang-Format-Prüfung und `git diff --check` erfolgreich. Den erzeugten
  `build/toylisp-screenshot.png` gesichtet; bisheriges Fensterlayout erhalten.
  Dialoge automatisiert offscreen, keine manuelle native Desktop-/Windows-Prüfung.

M04 liefert noch keine MultiDocument-Shell, Archiv-Öffnen-Action oder Navigation.
Die echten MultiDocument-Anteile von G01/E01 werden in M05/M06 geprüft;
Back-/Forward-Anteile von G02 bleiben der Navigationsetappe vorbehalten.
Als Nächstes folgt M05.

### M05 — MultiDocument-Shell und globale Datei-Actions

**Voraussetzung:** M04.

**Änderung:** MultiDocumentEditor mit eigener Bedienleiste, Dateiansicht-Platz
und QStackedWidget einführen. Neues MultiDocument, Öffnen, Speichern,
Speichern unter und Schließen an den Bestand anbinden. Gesamtansicht noch nicht
als fertig anzeigen.

**Abnahme:** Einfache und zusammengesetzte Tabs können gemeinsam geöffnet und
geschlossen werden. Ein neuer Bestand lässt sich speichern und wieder öffnen.
Ein gescheitertes Öffnen zerstört keinen bestehenden Tab.

**Tests:** G01–G03, A01–A05.

**Abgeschlossen am 29. November 2026:**

- [Sichtbare MultiDocument-Shell](shell.md) unter `src/ui/multidocument/`
  implementiert: Meta-Widget mit lokaler Toolbar, synchronisierter Objektwahl
  und lesender Dateitabelle im QStackedWidget. Hauptdokument-/CSS-Rolle und
  Byteanzahl sind sichtbar. Die Gesamtansicht ist ausdrücklich deaktiviert.
- Neue globale Action `New MultiDocument` in File-Menü und Haupttoolbar.
  Bisheriges New/Ctrl+N erzeugt weiterhin einen einfachen Texttab.
  Neue MultiDocuments enthalten main.txt/style.css und sind zunächst dirty.
- MultiDocumentTab bindet Dateipfad, gemeinsamen Speicherstatus und Archiv-I/O
  an den vorhandenen Tabvertrag an. Es gibt keine zweite UI-Datenkopie.
  Die globale Toolbar hat in der Shell kein Textziel und bearbeitet keine
  verborgene Auswahl.
- Open erkennt .zip-Namen sowie ZIP-Signaturen. Ein Kandidat wird vollständig
  geladen, bevor ein Tab registriert wird. Fehler erhalten bisherigen Tab,
  Bearbeitungen und Objektauswahl; Meldung in Dialog und Output.
  Bereits geöffnete kanonische Dateipfade werden wieder ausgewählt.
- Save/Save As schreiben die gesamte Sitzung atomar, verwenden für
  MultiDocuments die Standardendung .zip und erhalten alte Pfade/Dateien bei
  Abbruch oder Fehler. Andere explizite Dateiendungen bleiben möglich.
  Die ursprüngliche Textdatei-Speichersemantik bleibt erhalten.
- Save/Discard/Cancel beim Tab-/Anwendungsschließen funktioniert mit realen
  MultiDocument- und Texttabs. Ein Fehler beim Commit verhindert das Schließen.
- `toylisp_multidocument_ui_tests`: 27 bestandene Qt-Testprüfungen, keine Skips.
  G01–G03/A01–A04 auf Shell-Ebene mit neuen und geladenen Archiven, Unicode,
  Text/HTML/CSS/Bild/Audio/Binärdaten, aktuellen Sitzungsentwürfen, leeren
  Manifestarchiven, beschädigten/inkompletten Archiven und Commitfehlern.
  A05 bleibt über die vorhandenen Archiv-/Sitzungstests abgedeckt; die
  Export-Action wird erst mit M06 Teil der Oberfläche.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich.
  CTest in `build`: 13/13 bestanden, wegen Socket-/Dateizugriffen außerhalb
  der Sandbox. Separater Qt-freier Sanskrit-Build und CTest: 1/1 bestanden.
  Bestehende optionale Live-/Paketproben bleiben übersprungen; keine Live-Anfragen.
- Clang-Format-Prüfung und `git diff --check` erfolgreich. Screenshots
  `build/toylisp-multidocument-screenshot.png` und
  `build/toylisp-multidocument-narrow-screenshot.png` erzeugt und gesichtet.
  Dialoge automatisiert offscreen geprüft; keine manuelle native Windows-Prüfung.

Einzelobjektbearbeitung, Datei-Actions, lokales Datei-Undo und deren echte
Editor-Jobs folgen in M06. Aktuelle Entwürfe wurden für die Shell-Abnahme über
die bereits vorhandene Sitzung erzeugt; das ist noch keine Subeditor-UI.
Die Komposition der Gesamtansicht bleibt ihren späteren Etappen vorbehalten.

### M06 — Vollwertige Subeditoren und Dateiverwaltung

**Voraussetzung:** M05.

**Änderung:** Bestehenden Editor an Objektsitzungen anbinden. Dateiliste mit
Icons und Markierungen, Neue Datei/Import/Export/Umbenennen/Löschen/Ersetzen und
Hauptdokumentauswahl ergänzen. Dieselben Actions für Buttons und Kontextmenü
verwenden. Lokale Datei-Undo-/Redo-Buttons ohne Shortcuts anbinden.

**Abnahme:** Toolbaraktionen treffen nur den aktiven Texteditor. Subeditorwechsel
erhalten Auswahl, Cursor, Undo und Modi. Bestehende Makro-/Evaluator-Dienste
funktionieren tabübergreifend. Löschen und Ersetzen behandeln laufende Jobs
korrekt; Undo belebt keine alten Jobs.

**Tests:** E01–E05, G03–G05, U01–U06. Vollständige bestehende Makro-/Blocktests.

**Abgeschlossen am 29. November 2026:**

- Bestehende Editor-Instanzen arbeiten direkt auf den autoritativen QTextDocuments
  der Objektsitzungen, mit öffentlichem QPlainTextDocumentLayout. Text, HTML und
  CSS bleiben Quelltext. Umschalten lädt den Inhalt nicht erneut ein und erhält
  Auswahl/Cursor, Scrollpositionen, Zoom, Wrap und Text-Undo/Redo.
- Pro Inhaltsversion hält ein QObject-Anhang ObjectView das Widget; Sitzung und
  Datei-Historie bestimmen die Lebensdauer. Die UI hält nur schwache Verweise.
  Löschen/Ersetzen sperrt den alten Editor, bricht Aufträge ab und invalidiert
  ihre Generation. Undo stellt den alten Editor wieder her, ohne Jobs zu beleben.
  Ein neuer Dateischritt gibt nicht mehr benötigte Redo-Editoren frei.
- Lokale Toolbar und Kontextmenü teilen Actions für Öffnen, Anlegen, Import,
  Export, Umbenennen, Löschen, Ersetzen, Hauptdokument- und CSS-Auswahl.
  Konfliktdialoge bieten Ersetzen/anderen Namen/Abbrechen; ein Mehrfachimport
  bleibt ein atomarer Dateiaktionsschritt. Dateiliste mit Icons, Rollen,
  Größen und Änderungssternen; kompakte Buttons und Toolbarüberlauf.
- Gebogene lokale Datei-Undo-/Redo-Pfeile ohne Shortcuts und mit Schrittnamen
  im Tooltip. Ctrl+Z bleibt Text-Undo. Export sichert den aktuellen Entwurf
  atomar, ohne den Archiv-Speicherstatus zu ändern.
- Hauptfenster und alle Subeditoren verwenden denselben Makrodienst und
  dieselben Evaluatorumgebungen. Verborgene Jobs bleiben gezählt; Neustart,
  Interpreterwechsel und Schließen erfassen sie. Diagnosen ergänzen den
  aktuellen internen Objektpfad. Textänderungen aktualisieren Tabellenzellen,
  ohne den Fokus oder die Objektauswahl umzulenken.
- Bildbetrachter über QImageReader mit 32-Megapixel-Anzeigelimit; ungültige
  Bilder bleiben als Bytes verwaltbar. Ersetzen und Datei-Undo erhalten beide
  Versionen. Audio und Binärdaten werden verwaltet/exportiert, ohne Wiedergabe.

**Ausgeführte Prüfung:**

- `toylisp_multidocument_editor_tests`: 34 bestandene Qt-Testprüfungen, keine
  Skips, mit realen Subeditoren/Dialogs und standardbibliotheksbasierten
  Python-Makros. Prüft E01–E03/E05, Öffnen ohne automatische Auswertung als
  bestehenden Teil von E04, G03–G05, UI-Anteile von U01–U06 und A05 sowie Medien.
  Kompositions-/Refresh-Anteile von E04 bleiben den folgenden Etappen vorbehalten.
- Vollständiger Build in `build` und `cmake-build-debug` erfolgreich;
  vollständiges CTest in `build`: 14/14 bestanden, außerhalb der Sandbox wegen
  lokaler Sockets und atomarer Einstellungen/Dateien. Bestehende Makro-, Block-,
  Sanskrit- und Lisp500-Regressionen laufen weiter. Keine neuen externen APIs.
- Qt-freies Sanskrit-Projekt separat konfiguriert, gebaut und 1/1 CTest bestanden.
- Screenshots von Subeditor, Dateiansicht und schmaler Oberfläche erzeugt und
  gesichtet. Überlauf und geteilte Kontextmenü-Actions automatisiert geprüft.
  Native Desktopdialoge und Windows sind nicht manuell verifiziert.
- `git diff --check` ohne Befund.

Zum Abschluss von M06 blieb die Gesamtansicht deaktiviert. Quelltextkomposition/Markdown beginnt mit
M07, Includes mit M08, persistierter Darstellungsstand mit M13. M06 verändert
weder ZIP-Format noch bestehende einfache Texttab-Defaults. Anleitung: [Oberfläche](shell.md).

### M07 — Absatzautomatik, HTML und literale Codebereiche

**Voraussetzung:** M06.

**Änderung:** Eingabemodi, Quellenzuordnung, Absatzbildung, Devanagari-Klasse,
weitergereichtes HTML, lines/markdown und Erkennung literaler Codebereiche
implementieren. Qt-Rendering über einen Kandidatenadapter testbar machen.
Markierte Markdown-Bereiche mit der nativen Qt-5.15.13-Unterstützung umwandeln.
CSS zunächst ohne zusätzlichen Konfliktlöser einbringen.

**Abnahme:** Gemischter einfacher Text und HTML sowie vollständiges HTML
funktionieren ohne Quelltextänderung. Eigene Syntaxfehler sind nachvollziehbar.
Markdown wird nur ausdrücklich verarbeitet. Dieses Teilstück ist mit
Einzeldatei-/In-Memory-Komposition prüfbar, auch vor Include-Navigation.

**Tests:** P01–P06, C01–C03, R01.

**Abgeschlossen am 29. November 2026:**

- Separate Bibliothek `toylisp_multidocument_render` mit QtGui/Modell, ohne
  Widgets, Archiv-I/O oder Evaluator-/Makroabhängigkeit. Der Compiler arbeitet
  auf unveränderlichen Quell- beziehungsweise Bestandssnapshots. Parser und
  Composer veröffentlichen Ausgaben erst bei Erfolg.
- Kontextparser mit Originalpfad, UTF-16-Bereichen und einbasierter Zeile/Spalte.
  Textmodus ergänzt Absätze außerhalb expliziter HTML-Blöcke und erkennt
  Devanagari anhand sichtbarer Buchstaben. HTML-Modus bleibt ohne zusätzliche
  Absatzbildung; gewöhnliches HTML wird nicht sanitisiert oder validiert.
- lines bewahrt LF/CRLF/CR als sichtbare Umbrüche, erlaubt zusätzliche visuelle
  Umbrüche und übernimmt Schrift/Farbe aus CSS. Native Qt-Markdown-Konvertierung
  nur in markierten Bereichen, mit Listen, Tabellen, Links und Code.
- Eigene verschachtelte Bereiche; literale Tags in HTML-pre/code sowie
  Markdown-Inlinecode, eingerücktem Code und Fences, auch in Listen/Zitaten.
  Kommentare, Attribute und Rohtext wie CSS aktivieren keine eigenen Befehle.
  Fehlende Endtags und fehlerhafte eigene Attribute liefern Quellendiagnosen.
- CSS-Regeln aus eingebetteten Style-Blöcken werden in Quellreihenfolge vor den
  Inhalt gestellt; ausgewähltes CSS folgt im selben Style-Block zuletzt. Dies
  stellt die benötigte Reihenfolge auch mit Qt 5.15 her. Spezifität, Inline-Styles
  und unbekannte CSS-Eigenschaften bleiben Qt überlassen.
- Detached CandidateDocument verhindert Host-/Netzwerkzugriffe, einschließlich
  Qt-internem direktem Bildnachladen. Offene Qt-Ressourcenanforderungen bleiben
  sichtbar, auch aus temporärer Markdown-Konvertierung. Die Kandidaten sind
  noch keine vollständig ressourcengeprüften Views.

**Ausgeführte Prüfung:**

- `toylisp_multidocument_render_tests`: 59 bestandene Qt-Testprüfungen, keine Skips.
  P01–P06, CSS-Reihenfolge/ignorierte Eigenschaften und erneute CSS-Komposition
  als M07-Anteile von C01–C03; reine Kandidatenerzeugung aus aktuellen Entwürfen
  ohne Quell-/Auswahl-/Undo-/Dirty-/Revisionsänderung als M07-Anteil von R01.
  Echte Qt-Zeichen-/Blockformate, Tabellen, Linkziele und Layoutzeilen bei
  schmalen/breiten Dokumenten; Codekontexte und transaktionale Fehler.
- Vollständiger Build in `build` und `cmake-build-debug` erfolgreich;
  vollständiges CTest in `build`: 15/15 bestanden, außerhalb der Sandbox wegen
  bestehender Socket-/Datei-/Einstellungstests. Vorhandene M01–M06-, Editor-,
  Makro-, Block-, Sanskrit- und Lisp500-Suites laufen weiter.
- Qt-freies Sanskrit-Projekt separat konfiguriert/gebaut, 1/1 CTest bestanden.
- Die erzeugte Darstellungsprobe `build/toylisp-multidocument-language.png`
  wurde gesichtet. Keine neue GUI-Gesamtansicht oder Windows-Prüfung behauptet.
- `git diff --check` ohne Befund.

Gültige Includes werden syntaktisch erkannt, ihre Komposition meldet bis M08
einen erklärten Fehler. Paketressourcen, relative CSS-Ressourcen und harte
Existenzprüfung folgen mit M08. Viewer-Wiederverwendung, Veröffentlichung und
Aktualisierung (übrige Anteile von R01/R02 usw.) bleiben M10 vorbehalten.
Zum Abschluss von M07 blieb die Toolbar-Gesamtansicht deaktiviert. Details: [Sprachkern](render.md).

### M08 — Includes und paketinterne Ressourcen

**Voraussetzung:** M07.

**Änderung:** Include-Auflösung, zyklische Ketten, Herkunft relativer Pfade und
Ressourcenadapter für Bilder/Styles/CSS-Referenzen ergänzen. Interne Linkziele
auf Existenz prüfen, ohne deren Inhalt rekursiv zu komponieren.

**Abnahme:** Verschachtelte Includes und ../ innerhalb des Bestands funktionieren.
Mehrfaches Einbinden ist erlaubt, aktive Zyklen und fehlende Ressourcen sind
harte Buildfehler. Ressourcen bleiben bei mehreren offenen Views getrennt.

**Tests:** I01–I05, C02–C03, R02.

**Abgeschlossen am 29. November 2026:**

- Snapshot-Komposition mit PackageResolver: Text-/HTML-Includes in ihrem eigenen
  Modus, verschachtelte und wiederholte Einbindung, aktive Zyklenerkennung mit
  Dateikette. Include-Beispiele in literalen Bereichen bleiben unberührt.
- Referenzen behalten vor dem Zusammenfügen ihren Quellpfad. HTML-Bilder/-Links,
  Inline-CSS, eingebettete/verknüpfte Stylesheets und CSS-Importe/URL-Funktionen
  werden gegen ihren jeweiligen Ursprung aufgelöst. Der Lexer berücksichtigt
  Kommentare, Strings und CSS-Escapes. Tatsächliche Markdown-Links/-Bilder werden
  nach nativer Qt-Konvertierung geprüft; Codebeispiele laden nichts.
- URLs mit Dokument-UUID als Namensraum, einmaliger Dekodierung und bestehender
  InternalPath-Normalisierung. Unicode, Leerzeichen und kodierte Sonderzeichen
  bleiben eindeutig. Ausbruchspfade, fremde/Host-Ressourcen und interne Queries
  werden erklärt zurückgewiesen. Fragmente bleiben Links erhalten; externe
  Web-/Mail-Links werden beim Build nicht geöffnet.
- Dateilinks prüfen nur die Ziele und komponieren diese nicht rekursiv.
  Fehlende Includes, Bilder, CSS-Dateien/-Ressourcen, Linkziele, falsche Typen,
  ungültiges Quell-/CSS-UTF-8 und Bildfehler verhindern einen neuen Kandidaten.
  Die übergebene letzte erfolgreiche Ausgabe bleibt unverändert.
- PackageResources besitzt die vorbereiteten Werte unabhängig von Sitzung, ZIP
  und Builder. Kandidaten verschiedener Bestände und verschiedener Stände des
  gleichen Bestands behalten getrennte Bilder/Styles. CandidateDocument bedient
  ausschließlich diesen Katalog. packageValidated wird erst nach Preflight und
  tatsächlicher Qt-Dokumenterzeugung gesetzt; Referenzen tragen Art, ID und Herkunft.
- Bilder mit Dekodierbudgets; SVG wird vor dem Qt-Decoder auf Selbstenthaltenheit
  geprüft. Verknüpfte SVG-Assets, DTD/XML-Stylesheets, verschachtelte SVG-Datenbilder
  und SVGZ sind ausdrücklich noch nicht unterstützt, ohne Host-Nachladen oder
  Änderung der gespeicherten Bytes.

**Ausgeführte Prüfung:**

- `toylisp_multidocument_resource_tests`: 54 bestandene Qt-Testprüfungen ohne
  Skips, QtGui/offscreen ohne Widgets. I01–I05 mit realen Bildpixeln, Markdown,
  CSS-Import-/Referenzherkunft (C02), Dateiumbenennung/-löschung/-ersatz und Undo.
  Fehler erhalten den vorherigen Kandidaten als Backendanteil von R02; C03
  und die Sprachregression laufen in der vorhandenen M07-Suite weiter.
- Pfad-/Kodierungsfehler, Include-Tiefengrenze, gegenseitige Links, Quellzeilen,
  getrennte Ressourcen nach Builder-/Snapshotabbau, alte/neue Kandidaten nach
  Bildersatz, SVG-Referenzen und blockierter Host-Dateizugriff geprüft.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich;
  vollständiges CTest in `build`: 16/16 bestanden, außerhalb der Sandbox wegen
  bestehender Socket-/Datei-/Einstellungstests. Keine neuen externen API-Aufrufe.
- Qt-freies Sanskrit separat konfiguriert/gebaut und 1/1 CTest bestanden.
- `build/toylisp-multidocument-resources.png` erzeugt und gesichtet;
  es ist eine Backend-Darstellungsprobe. `git diff --check` ohne Befund.

Die Einzelquellen-API ohne Bestand bleibt eine Vorschau. Sichtbare Veröffentlichung,
Veraltet-Markierung und Reparaturanzeige des GUI-Views (übrige R02-Anteile) folgen
mit M10. M08 ändert weder ZIP-Format noch die Quellbytes oder Editor-Historien.
Vertrag und aktuelle Grenzen: [Includes und Paketressourcen](resources.md).

### M09 — Vorhandene Auswertungsergebnisse formatieren

**Voraussetzung:** M08.

**Änderung:** Vorhandene Blockgrenzen für die Darstellung nutzen, Marker
ausblenden und Eingabe/Ergebnis erhalten. Sanskrit-Verse-Textausgaben aus beiden
bestehenden Wegen in horizontale Absätze und vertikale Wörterbuchtabelle
überführen.

**Abnahme:** Alle ausgegebenen Bedeutungen, Hinweise und Teilergebnisse bleiben
sichtbar. Keine neuen Übersetzungen, Provideraufrufe oder Evaluierungen.
Unbekannte oder nicht vollständig strukturierbare Ergebnisse bleiben lesbar.

**Tests:** V01–V04, E04, vorhandene Sanskrit- und Blocktests.

**Abgeschlossen am 29. November 2026:**

- Vorhandene locateBlock-Implementierung in der gemeinsamen widgetfreien
  QtGui-Bibliothek `toylisp_editor_blocks`; Editor und Renderer nutzen dieselben
  Grenzen. Zusätzliche Positions-/Endmarker-Metadaten ändern die bestehende
  Auswertungs-/Ersetzungslogik nicht.
- Schreibgeschützter Quellenindex für vollständige gespeicherte Blöcke. Die
  Steuerzeilen werden im Kandidaten verborgen, Eingabe und Ergebnis bleiben als
  literale Daten erhalten. Nächste Eingabe begrenzt die Suche; unvollständige
  Blöcke bleiben Quelltext. Code-/Kommentar-/Attributkontexte aktivieren keine
  gespeicherten Auswertungen. CRLF-/Unicode-Zeilentrenner behalten ihre Zuordnung.
- C++- und Python-Versberichte mit MW/PWG: unabhängig umbrechende horizontale
  Padapāṭha-/Grammatikabsätze und vertikale Wörterbuchtabelle. Reihenfolge,
  Wiederholungen, gegebene Formzuordnung und alle ausgegebenen Bedeutungen bleiben
  erhalten. Keine Aufteilung an Semikolons, keine zusätzliche Kürzung/Übersetzung.
- Teilfehler, Notices, fehlende Glossen und unstrukturierte Restzeilen bleiben
  sichtbar. Unbekannte Ausgabe erhält eine vollständige Textdarstellung.
  Versberichte aus Auswahlmakros ohne Blockmarker werden nur mit starker
  Header-/Wörterbuchsignatur innerhalb einer klaren Quellabsatzgrenze erkannt.
- CSS-Klassen und niedriger priorisierte Vorgaben für die Darstellung. Keine
  Veränderung der Quellbytes, Auswahl, Undo-/Dateihistorien oder Sitzungsrevision;
  keine automatischen Evaluator-, Makro- oder Provideraufrufe.

**Ausgeführte Prüfung:**

- `toylisp_multidocument_evaluation_tests`: 26 bestandene Qt-Testprüfungen ohne
  Skips, QtGui/offscreen ohne Widgets. V01–V04, C++-/Python-Formatfixtures,
  Semikolons/lange Bedeutungen, Wiederholungen/deduplizierte Lemmata, Unspecified/_,
  Teilfehler/Fallbacks, vollständige/mehrfache/unvollständige Blöcke, Codebereiche,
  Bare-Reports, Includes, Quelloffsets, CSS und echter Qt-Umbruch.
- Bestehender Offline-C++-Vers-Test komponiert seine tatsächlich erzeugte Ausgabe
  und prüft unveränderte Netzwerk-Requestzahl, Editorinhalt, Cursor und Undo
  (E04). Die vollständigen Sanskrit-, Makro- und Blockregressionen laufen weiter.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich;
  vollständiges CTest in `build`: 17/17 bestanden, außerhalb der Sandbox wegen
  bestehender Socket-/Datei-/Einstellungstests.
- Qt-freies Sanskrit separat konfiguriert/gebaut und 1/1 CTest bestanden.
- `build/toylisp-multidocument-evaluation.png` erzeugt und gesichtet;
  Darstellungsprobe eines Kandidaten, keine neue GUI-Gesamtansicht.
- `git diff --check` ohne Befund. Native Desktop-/Windows-Prüfung nicht behauptet.

Die Gesamtansicht bleibt bis M10 deaktiviert. Die aktiven Quelltexteditoren und
deren bisheriges Plaintext-Ausgabeformat bleiben unverändert. Vertrag und
Erkennungsgrenzen: [Gespeicherte Auswertungen](evaluations.md).

### M10 — Gesamtansicht und Aktualisierungszyklus

**Voraussetzung:** M09.

**Änderung:** Gesamtansicht/Refresh an die Shell anbinden, Revisionen und
Veraltet-Zustand führen. Verborgene Views verzögert, sichtbare Views
zusammengefasst aktualisieren. Fehler mit Ursprung ins Output-Fenster geben.
Nur erfolgreiche aktuelle Kandidaten veröffentlichen.

**Abnahme:** Ungespeicherte Quellen erscheinen im View. Keine unnötigen
Neubuilds bei Navigation/Anzeigeänderungen. Fehler erhalten das letzte gute
Ergebnis; ein erfolgreicher Folgebuild räumt den Zustand auf.
Qt-Warnungen werden, soweit vorhanden, ohne Garantie vollständiger CSS-Diagnosen
weitergereicht.

**Tests:** R01–R05, C01–C03.

**Abgeschlossen am 29. November 2026:**

- Lazy angelegter OverallView mit einem wiederverwendeten QTextBrowser in der
  lokalen Shell. Overall view ist aktiv; Refresh overall view baut sofort,
  auch ohne Seitenwechsel aus einem Subeditor oder der Dateiansicht heraus.
- Aktuelle Sitzungssnapshots einschließlich ungespeicherter Quellen/CSS/Bilder.
  Keine Bearbeitung des Quell-QTextDocument und keine Evaluator-/Makroaufträge.
  Sichtbare Änderungen werden mit 150-ms-Single-Shot gebündelt, verborgene
  Seiten/äußere Tabs warten bis zum Anzeigen. Speichern und Anzeigeänderungen
  sind keine neuen Kompositionsrevisionen.
- Synchrone Ableitung im UI-Thread ohne Ereignisschleife/Worker; vor
  Veröffentlichung erneute Revisionsprüfung. Überholte Erfolge und Fehler
  werden verworfen. Nur erfolgreiche aktuelle Paketkandidaten werden angehängt.
- Letztes gutes Ergebnis bleibt bei Fehlern sichtbar, erster Fehler lässt den
  Browser leer. Statuszeile kennzeichnet den veralteten/fehlgeschlagenen Stand;
  Output nennt Archiv und Ursprung. Ein erfolgreicher Folgebuild räumt den
  Fehlerstatus auf. Es gibt keine automatische Fehler-Neuversuchsschleife.
- Gültige Auswahl, Zoom und Leseposition bleiben bei gleichem Ziel möglichst
  erhalten. Refresh setzt keinen Fokus. Browser wird vor Freigabe des alten
  Dokuments abgehängt; Laden eines neuen Archivs verwirft die alte Ableitung.
- Normale CSS-Auflösung ohne Konfliktvalidator. Ignoriertes CSS ist kein harter
  Fehler. Qt 5 bietet hier keinen dokumentbezogenen CSS-Warnungskanal; ein
  globaler Message-Handler und vollständige Warnungsweiterleitung wurden nicht
  eingeführt. Eigene Kompositionsfehler laufen über die vorhandene Output-Verbindung.

**Ausgeführte Prüfung:**

- Neue `toylisp_multidocument_view_tests`: 18 bestanden, keine Skips. R01–R05,
  GUI-Anteile C01–C03 sowie E04 mit gezählten verzögerten Evaluator-/Makrojobs,
  Quellen-/Historienerhaltung, CSS-/Ressourcen-Undo, Main-Wechsel und Laden.
- Vollständige Builds in `build` und `cmake-build-debug` erfolgreich;
  vollständiges CTest in `build`: 18/18 bestanden. Der Lauf erfolgt außerhalb
  der Sandbox wegen vorhandener Socket-/Datei-/Einstellungstests.
- Qt-freies Sanskrit separat konfiguriert/gebaut und 1/1 CTest bestanden.
- `build/toylisp-multidocument-view-screenshot.png` und die schmale Variante
  erzeugt und gesichtet. Echte Anwendung im Offscreen-Backend; native Desktop-
  und Windows-Abnahme nicht behauptet.
- `git diff --check` ohne Befund. Bedienung, Grenzen und technische Lebensdauer:
  [Gesamtansicht](views.md).

Zum Abschluss von M10 blieb Linknavigation bis M12 deaktiviert; lokale Wiederherstellung nach
Schließen bleibt M13. M10 verändert weder ZIP-Format noch Quelltextausgabe.

### M11 — Bildansicht und Verwaltung sonstiger Ressourcen

**Voraussetzung:** M10.

**Änderung:** Spezialisierte Bildansicht zum Betrachten und Ersetzen ergänzen;
Audio/unbekannte Typen in der Dateiansicht verwalten. Bildansicht auf geänderte
Daten aktualisieren. Defekte Bilddaten verständlich melden.

**Abnahme:** Ersetzen/Undo aktualisiert Bildansicht und eingebettete Bilder.
Audio/unbekannte Bytes bleiben beim Speichern und Export vollständig erhalten.
Kein Audioplayer und keine neue Multimedia-Pflichtabhängigkeit.

**Tests:** B01–B03, U04, A01.

**Abgeschlossen am 29. November 2026:**

- Die Grundlage aus M06/M08/M10 bleibt erhalten; keine Umordnung von M12–M14.
  Spezialisierter ImageView mit Pfad, Format, Pixelmaßen und Originalgröße in
  einer Scrollansicht. Wiederverwendung pro Inhaltsversion; Ersetzen und
  Datei-Undo/Redo wechseln die passenden Ansichten. Umbenennen aktualisiert die
  Pfadanzeige; ein verworfener Redo-Zweig gibt Bildwidgets frei.
- Gemeinsamer widgetfreier ImageDecoder für Paketbilder und Einzelansicht.
  Die bisherigen SVG-Prüfungen und Pixelbudgets gelten einheitlich, bevor
  QtSvg externe Ressourcen einlesen könnte. Kein neuer Qt-Modulzwang.
- Defekte Bilder bleiben ausgewählt und zeigen eine inline Fehlermeldung in
  der Dateiansicht. Die ursprünglichen Bytes bleiben speicher-/exportierbar.
  Der Gesamt-View erhält bei Fehlern seinen letzten guten Kandidaten;
  Reparatur oder Datei-Undo stellt beide Darstellungen wieder her.
- Audio und unbekannte Binärtypen führen zur ausgewählten Zeile in der
  Dateiansicht. Vorhandene Dateiaktionen bleiben verfügbar, ohne Texteditor,
  Audioplayer, Ausführung oder Multimedia-Laufzeitabhängigkeit.

**Ausgeführte Prüfung:**

- Neue `toylisp_multidocument_media_tests`: 25 bestanden, keine Skips.
  B01–B03/U04/A01 mit echten Pixelvergleichen, Fehlererhalt und Archivierung
  defekter Bilder, SVG-/Format-/Budgetfällen, Bildwidget-/Scroll-Lebensdauer
  sowie bytegleichen Audio-/Binärarchiven und Exporten.
- Betroffene M06-/M08-/M10-Suiten zunächst gezielt bestanden; vollständiges
  CTest anschließend 19/19 bestanden. Archiv-/Socket-/Einstellungstests laufen
  außerhalb der Sandbox. Beide vollständigen Builds (`build`, `cmake-build-debug`)
  erfolgreich; Qt-freies Sanskrit separat konfiguriert/gebaut und 1/1 bestanden.
- `build/toylisp-multidocument-image-screenshot.png` erzeugt und gesichtet.
  Offscreen-Anwendung, keine Behauptung einer nativen Desktop-/Windows-Abnahme.
- `git diff --check` ohne Befund. Bedienung und Grenzen: [Medien](media.md).

M12 bleibt die nächste Etappe für Linknavigation/Zurück/Vorwärts; M13 bleibt
die lokale Wiederherstellung, M14 die zusammenhängende Abnahme. Bildbearbeitung,
Audiowiedergabe und generierte Grafiken werden weiterhin nicht vorgezogen.

### M12 — Linknavigation und globale Zurück-/Vorwärts-Actions

**Voraussetzung:** M11.

**Änderung:** Navigation zwischen Text/HTML, Ankern, Bildern und Dateiansicht
ergänzen. Je MultiDocument einen Verlauf mit Anzeigezustand führen.
Externe Webseiten über einen austauschbaren Öffnungsdienst bedienen.
Zurück/Vorwärts auf der Haupttoolbar, Zum Hauptdokument im lokalen Menü.

**Abnahme:** Hauptdokumentauswahl bleibt unverändert. Verläufe bleiben getrennt.
Refresh und Subeditorwechsel erzeugen keine Einträge. Die Actions sind in
einfachen Texttabs deaktiviert. Externe Links lassen sich ohne tatsächlichen
Browserstart testen.

**Tests:** N01–N05, G05.

**Abgeschlossen am 29. November 2026:**

- Globale Back-/Forward-Actions in Haupttoolbar und View-Menü. Der DocumentTab-
  Vertrag besitzt virtuelle Navigationsmethoden und ein Änderungssignal; einfache
  Texttabs verwenden deaktivierte Defaults. Keine neuen Tastaturbindungen.
- Eigener Verlauf je MultiDocument mit Ziel-ID, besuchtem Pfad, Anker und
  Anzeigezustand. Zurück/Vorwärts erhält Auswahl, Zoom und Leseposition;
  neue Links nach Zurück verwerfen den Vorwärtszweig. Refresh, normale
  Subeditor-/Dateiansichtswechsel und erneutes Anzeigen desselben Ziels erzeugen
  keine zusätzlichen Einträge.
- Wiederverwendete Inhaltsansichten für Text/HTML mit dem M10-Aktualisierungs-
  vertrag; Hauptdokument und direkte Links darauf teilen den Gesamtbrowser.
  Bilder öffnen ImageView, übrige Ressourcen die ausgewählte Dateizeile.
  Lokales Navigationsmenü: Zum Hauptdokument und separate Quelltextbearbeitung.
  Navigation verändert weder die Hauptmarkierung noch Quellen oder Historien.
- Linkziele verwenden die bereits komponierten PackageReferences mit ihrem
  Include-Ursprung. Objekt-ID/Pfad und Paket-UUID verhindern das Retargeten alter
  Links. URL-Fragmente werden beim kanonischen Einsetzen ausdrücklich als
  decodiert behandelt; ein zweites Interpretieren von Prozent-Escapes entfällt.
- Fehlende/umbenannte/andersartige Ziele, fehlende Anker und fehlerhafte
  Komposition/Bildprüfung erhalten Seite und Verlaufsindex. Reparatur/Datei-Undo
  ermöglicht erneuten Aufruf. HTTP/HTTPS/mailto gehen nur nach Klick an den
  injizierbaren ExternalUrlOpener; standardmäßig QDesktopServices::openUrl.
  QTextBrowser führt weiterhin keine automatische URL-Dateiöffnung aus.
- Erfolgreiches Archivladen leert Verlauf und Inhaltscache; ein Fehlschlag
  erhält sie. Vor der Cachefreigabe wird die Dateiseite aktiviert, damit Qt keine
  zwischenzeitlichen alten Inhaltsviews aufbaut. Keine lokale Persistierung vor M13.

**Ausgeführte Prüfung:**

- Neue `toylisp_multidocument_navigation_tests`: 27 bestanden, keine Skips.
  N01–N05/G05 und E04-Navigationsanteile mit realem Mausklick, Ankern, Medien,
  Unicode-/Prozent-/Include-URLs, getrennten Verläufen/Positionen, Fehlern und
  Undo-Reparatur, Fake-Öffnern und gezählten Evaluatoren ohne neue Aufrufe.
- Beide vollständigen Builds (`build`, `cmake-build-debug`) erfolgreich;
  vollständiges CTest 20/20 bestanden, außerhalb der Sandbox wegen vorhandener
  Socket-/Datei-/Einstellungstests. Qt-freies Sanskrit separat konfiguriert/gebaut
  und 1/1 bestanden.
- `build/toylisp-multidocument-navigation-screenshot.png` und schmale Variante
  erzeugt und gesichtet. Kein tatsächlicher externer Browserstart; native
  Desktop-/Windows-Abnahme nicht behauptet.
- `git diff --check` ohne Befund. Bedienung und Grenzen: [Navigation](navigation.md).

Zum Abschluss von M12 war M13 die nächste Etappe für lokale Wiederherstellung; M14 bleibt die
zusammenhängende Abnahme. Das ZIP-Format und die Auswertungssprache bleiben gleich.

### M13 — Lokalen Darstellungsstand wiederherstellen

**Voraussetzung:** M12.

**Änderung:** Lokale Zustandsspeicherung mit geeigneter Archiv-/Objektzuordnung
einführen. Aktives Ziel, Cursor/Auswahl, Scroll, Zoom und Wrap wiederherstellen.
Nicht mehr vorhandene Ziele und veraltete Einstellungen robust abfangen.
Speichern unter muss eine nachvollziehbare Zuordnung erhalten.

**Abnahme:** Close/Reopen stellt den verfügbaren Zustand möglichst wieder her.
Reine Ansichtsnutzung schreibt das ZIP nicht neu. Discard belebt keine
ungespeicherten Dateien wieder. Einfache Texttabs behalten ihr bisheriges
nicht persistiertes Zoom-/Wrap-Verhalten. Undo bleibt sitzungslokal.

**Tests:** S01–S04, G02–G03.

**Abschluss M13 — 29. November 2026:**

- `src/ui/multidocument/displaystate.h/.cpp` speichert ausschließlich versionierte,
  begrenzte lokale Anzeigemetadaten. Der Schlüssel verwendet den kanonischen
  Archivpfad und die Dokument-UUID; Seiten verwenden stabile Objekt-IDs plus Typ.
  Der [Wiederherstellungsvertrag](display-state.md) beschreibt Format und Zuordnung.
- `displaypersistence.cpp` restauriert aktive Text-/HTML-/CSS-Editoren, Gesamt- und
  Inhaltsansichten, Bilder oder die Dateiansicht. Verborgene Seiten werden erst
  bei Bedarf erzeugt und eingestellt. Cursor/Auswahl, sichtbare Textstelle,
  Scrollposition, fraktionaler Zoom und Editorumbruch bleiben verfügbar.
- `DocumentTab::saveDisplayState` ist für einfache Texttabs standardmäßig leer.
  MultiDocumentTab leitet an den Metaeditor weiter. MainWindow ruft den Hook
  nach akzeptiertem Tabclose beziehungsweise nach allen akzeptierten
  Anwendungsschließfragen auf. Destruktoren persistieren nichts. Cancel erhält
  das bisherige Profil; ein ausdrücklich erfolgreicher Save speichert sofort.
- Erfolgreiches Speichern unter übernimmt den Stand am neuen Archivpfad, ohne
  das alte Profil umzuschreiben. Fehler/Abbruch wechseln keine Zuordnung.
  Ein lokaler Settings-Fehler wird gemeldet und macht einen erfolgreichen
  Archivsave nicht nachträglich zum Fehler.
- Fehlende/andersartige Objekte, eine andere Hauptmarkierung und gescheiterte
  View-Komposition führen zur Dateiansicht. Beschädigte/alte Profile werden
  ignoriert; Positionen und Zoom begrenzt. Discard rekonstruiert weder Quelltext
  noch ungespeicherte neue Objekte. Quellen, ZIP-Bytes und Cleanstand bleiben
  durch reine Wiederherstellung unverändert.
- Umgebrochene Editoren verwenden die oberste Textstelle statt eines alten
  Scrollwerts aus Qt-Lazy-Layout. Eine verzögerte Layoutkorrektur prüft spätere
  Cursor-/Zoom-/Wrap-/Scroll-/Seitenänderungen und Quellrevisionen. Fokus wird
  an die aktive Seite weitergeleitet und nicht verzögert zurückgeholt.
- Text-/Datei-Undo, Linkverlauf und Jobs bleiben sitzungslokal. Reopen komponiert
  gegebenenfalls den View, startet aber keine Auswertungen/Makros oder externen
  Aufrufe. Einfache Texttabs öffnen weiterhin mit 12 Punkt und NoWrap.
- `tests/multidocumentdisplaytests.h/.cpp` deckt S01–S04 und G02–G03 ab.
  UI-Tests leiten jetzt auch NativeFormat in das temporäre Settings-Verzeichnis
  um; der Qt5-Organisations-/Anwendungskonstruktor ignoriert setDefaultFormat.
  Der M12-Ladetest berücksichtigt den restaurierten Startview bei frischem Verlauf.

**Ausgeführte Prüfung:** Beide vollständigen Builds (`build` und
`cmake-build-debug`) mit Qt 5.15.13 erfolgreich. CTest hat 21/21 Suiten bestanden,
darunter 36 Prüfungen der neuen Display-Suite ohne Skips. Die vorhandenen optionalen
Skips bleiben die Liveprobe und acht paketabhängige Makrofälle. Der separate
Qt-freie Sanskrit-Build und dessen Test (1/1) sind erfolgreich; `git diff --check`
ist sauber. UI-/Dialogtests verwenden Offscreen und temporäre Einstellungen;
native Desktop-/Windows-Abnahme und die zusammenhängenden Fälle X01–X02 bleiben M14.
M13 ändert weder ZIP-Format noch gespeicherte Quelltexte. Der Änderungssatz wird
hier nicht automatisch committed oder gepusht.

### M14 — Zusammenhängende Abnahme und Dokumentation

**Voraussetzung:** M01–M13.

**Änderung:** Den vollständigen Offline-Anwendungsfall ausführen, Dokumentation
mit dem tatsächlich implementierten Umfang abgleichen, Screenshots und
manuelle Desktop-Abnahme ergänzen. Nur jetzt abgeschlossene Fähigkeiten als
implementiert in README.md und AGENTS.md eintragen.

**Abnahme:** Alle Testgruppen im Testplan, alle vorhandenen CTest-Suiten und der
separate Qt-freie Sanskrit-Build sind grün. Native Dialoge, Schließen,
Toolbar-Überlauf und externe Navigation wurden manuell geprüft, soweit ein
Desktop verfügbar ist. Keine Behauptung einer Windows-Verifikation ohne Build.

**Tests:** X01–X02 und die vollständige Abnahmeliste.

**Abschluss M14 — 29. November 2026:**

- `tests/multidocumentacceptancetests.h/.cpp` führt X01/X02 mit einer Text- und
  einer vollständigen HTML-Hauptdatei aus. Beide Abläufe verbinden reale
  globale/lokale Actions, Dateidialoge, Konfliktersatz, Umbenennen in Unterpfade,
  Haupt-/CSS-Auswahl, verschachtelte Includes, vorhandene Versberichte und Medien.
- Ein einfacher Texttab und ein MultiDocument-Subeditor teilen die tatsächliche
  Arithmetik-Umgebung und den Python-Makrodienst. Der Test verwendet ein lokales
  Standardbibliothek-Makro als Auswahl- und Blockmakro und prüft Text-Undo/Redo.
- Der Ablauf verbindet Bild-Ersetzen/Datei-Undo/Redo, Löschen einer referenzierten
  Ressource, Erhalt des letzten guten Views, Output-Diagnose, Reparatur und Refresh.
  Text-/Anker-/Medienlinks und Back/Forward werden bis zum Schließen/Wiederöffnen
  benutzt. Ein Fake-Öffner zeichnet ausschließlich bewusst besuchte externe Links auf.
- Nach erneutem Öffnen stimmen alle Quellen/Bytes, IDs, Typen und Objektfolgen
  einschließlich leerer Dateien. Aktive Inhaltsansicht und verborgener CSS-Editor
  erhalten ihre lokalen Einstellungen, während Historien frisch beginnen.
  Native/INI-Settings werden vor jedem Schreiben auf ihren tatsächlichen
  temporären Pfad geprüft. Benutzerdateien werden nicht als Fixture verwendet.
- `tests/fixtures/multidocument/acceptance/` enthält die synthetischen Text-/HTML-/
  CSS-/SVG-Daten und das Makro. Die Herkunft ist in der Fixture-README beschrieben.
  Der Test erzeugt WAV/Binärdaten und zwei gewöhnliche Beispiel-ZIPs sowie
  Screenshots im Build-Verzeichnis; erzeugte Artefakte werden nicht eingecheckt.
- README.md, AGENTS.md, Spezifikation, Testplan und die kurze Anleitung toylisp.md
  beschreiben den tatsächlich implementierten Umfang. Das
  [Abnahmeprotokoll](acceptance.md) bündelt Befunde, Artefakte und Plattformgrenzen.
  Es sind keine Produktkorrekturen und keine Änderungen am Archivformat nötig.

**Ausgeführte Prüfung:** Dokumentierte CMake-Konfiguration und vollständiger
Build in `build`, vollständiger CLion-Build in `cmake-build-debug`, 22/22
CTest-Suiten bestanden. Die neue Abnahmesuite hat zwei Szenarien beziehungsweise
vier Qt-Testprüfungen einschließlich Setup/Abbau, ohne Skips. Der separate
Qt-freie Sanskrit-Build samt Test (1/1) ist erfolgreich. Beide Szenarien wurden
zusätzlich mit sichtbaren Qt-Fenstern auf dem X11-Desktop ausgeführt und bestanden
ohne Warnungen/Skips. Gesamt-/Vers-/Schmal-/Fehler-/Wiederöffnungsscreenshots wurden
gesichtet; beide Beispiel-ZIPs bestehen die unabhängige Python-zipfile-Prüfung.
clang-format und `git diff --check` sind sauber. Bekannte optionale Skips bleiben
eine Liveprobe und acht paketabhängige Makroproben.

**Manueller Desktopstand:** Native Dateidialoge sind vom Benutzer erfolgreich
geprüft und bestätigt. Ergänzung vom 30. November 2026: Auch der tatsächliche
externe Browserstart wurde vom Benutzer erfolgreich geprüft und bestätigt.
Übergabe/Fehlerbehandlung sind durch Fake-Dienste geprüft. Windows
bleibt ungetestet. Diese Grenzen werden nicht als ausgeführte Nachweise bezeichnet.
Der Änderungssatz wird nicht automatisch committed oder gepusht.

## Abhängigkeiten und Fortschritt

Die Reihenfolge M01 → M14 ist die bevorzugte Abarbeitung. Einzelne Tests und
Hilfsklassen können früher entstehen, solange keine Etappe späteren Erfolg
vorwegnimmt. Besonders M04, M06, M07 und M10 sollen jeweils eigene Reviews
erhalten: Tabvertrag, Objektlebensdauer, Sprachkontexte und Build-Veröffentlichung
sind voneinander verschiedene Fehlerquellen.

Für jede abgeschlossene Etappe werden später Datum, Commit/Änderungssatz,
tatsächlich ausgeführte Tests und verbleibende Einschränkungen ergänzt.
Die obigen M01–M14-Nachweise sind der aktuelle Umsetzungsstand. Die zusätzlichen
manuellen Benutzerbestätigungen und die nicht verifizierte Windows-Plattform stehen
ausdrücklich im [Abnahmeprotokoll](acceptance.md).
