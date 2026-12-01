# MultiDocument: Testplan und Abnahme

Stand: 1. Dezember 2026. F01–F03 sind mit M01, A01–A06 auf Archivebene mit M02
implementiert und ausgeführt. M03 ergänzt U01–U06 und die Sitzungsteile von
A02–A05. M04 ergänzt die gemeinsame Tabebene von G01/G02/E01.
M05 ergänzt die reale Shell-Ebene von G01–G03/A01–A04. M06 ergänzt reale
Subeditoren, Dateiverwaltung, Job-Lebensdauer und Medien. M07 ergänzt den
Einzelquellen-Sprachkern und Qt-Kandidaten. M08 ergänzt Includes und
Paketressourcen. M09 ergänzt gespeicherte Auswertungen und Sanskrit-Versberichte.
M10 ergänzt die reale Gesamtansicht und ihren Aktualisierungs-/Fehlerzyklus.
M11 vervollständigt Bildansicht, gemeinsame Bildprüfung und Medienverwaltung.
M12 ergänzt Linknavigation, Verlaufszustände und globale Back-/Forward-Actions.
M13 ergänzt lokale Wiederherstellung einschließlich Schließ-/Abbruchregeln.
M14 ergänzt die zusammenhängende Gesamtabnahme X01/X02. Bibliotheksauslagerung
1.2 ergänzt eine Build-/Verbrauchermatrix, 1.3 Installation und getrennte
Paketverbraucher, 1.4 die vollständige Debug-/Release-Matrix mit Tests ON/OFF.
Seit 2.1 sind der allgemeine Renderer-Vertrag und die View-Anbindung ergänzt.
Alle 25 Root-CTest-Suiten und
die separate Qt-freie Sanskrit-Suite bestehen. Die drei unteren Testsuiten
liegen seit 1.2 unter `libs/multidocument/tests/`; ihre CTest-Namen bleiben gleich.
Der aktuelle Desktopstand
einschließlich bestätigter nativer Dateidialoge und Browserprobe steht im
[Abnahmeprotokoll](acceptance.md).

- Anforderungen: [Spezifikation MD-01 bis MD-16](README.md)
- Reihenfolge und Abschlusskriterien: [Etappen M01 bis M14](implementation-plan.md)
- Bibliotheksauslagerung und K01–K11: [Plan und aktueller Nachweis](library-extraction.md)
- Vollständige Bibliotheksmatrix 1.4: [Abnahme K01–K11](library-acceptance.md)
- Renderer-Vertrag 2.1: [API, Besitz und aktueller Nachweis](renderer-contract.md)

## 1. Testaufteilung

Modell-/Archivtests sollen ohne Widgets laufen. Kompositions- und Formatierungstests
prüfen sowohl die logische Ausgabe als auch ausgewählte tatsächliche
QTextDocument-Eigenschaften. Qt-Test-Integration prüft Actions, Fokus,
Objektlebensdauer, Jobs und Dialoge mit dem Offscreen-Backend.

Targetgruppen und aktueller Stand:

| Gruppe | Inhalt |
| --- | --- |
| `toylisp_multidocument_tests` | M01 implementiert: Modell, Manifest, Pfade und Grenzen. |
| `toylisp_multidocument_archive_tests` | M02 implementiert: ZIP-Roundtrip, transaktionales Laden, atomare Sicherung/Export, Fehler/Abbrüche und unabhängiger ZIP-Leser. |
| `toylisp_multidocument_session_tests` | M03 implementiert: Dateiaktionen, Konflikte, Inhaltssitzungen, beide Historien, gemeinsamer Speicherstatus und Archiv-/Exportschnittstelle; QtGui ohne Widgets. |
| `multidocument_build_configuration_tests` | 1.2 implementiert: unabhängige Build-Verbraucher für Core und aktivierte höhere Komponenten, C++17-Weitergabe, Abhängigkeitsgrenzen und ungültige Optionskombination. Keine Installationsprüfung. |
| `multidocument_installation_tests` | 1.3 implementiert: Installation/Prefix-Verschiebung, getrennte find_package-Verbraucher, einzelne öffentliche Header, Versionsvergleich, inkrementelle Suche, Abhängigkeitsgrenzen sowie fehlende Pflicht-/optionale und unbekannte Komponenten. Läuft auch im Shared-Build. |
| `multidocument_render_contract_tests` | 2.1 implementiert: neun Qt-Prüfungen für den unabhängigen Snapshot-/Ergebnisvertrag, Besitz nach Ende von Renderer/Snapshot und sechs Fehlerformen mit Erhalt der vorherigen Ausgabe. QtGui ohne Widgets/Archive/Sessions. |
| `toylisp_document_tab_tests` | M04 implementiert: gemeinsamer Tabvertrag, gemischte Testtabs, Dialoge, Zielauflösung, Statuszähler und Job-/Worker-Lebensdauer. |
| `toylisp_multidocument_render_tests` | M07 implementiert: Sprachkontexte, Absatzbildung, Markdown/HTML/lines, CSS, Quellzuordnung und reine Kandidatenerzeugung. Includes/Paketressourcen prüft die M08-Suite, Versberichte die M09-Suite. |
| `toylisp_multidocument_resource_tests` | M08 implementiert: Includes, Pfade/URLs, Paketbilder/-CSS, Referenzfehler und getrennte Ressourcenlebensdauer. GUI-Verträge prüfen die M10-/M11-Suiten. |
| `toylisp_multidocument_evaluation_tests` | M09 implementiert: gespeicherte Blockgrenzen, literale Daten, C++-/Python-Versberichte, Fallbacks und echte Qt-Darstellung. |
| `toylisp_multidocument_view_tests` | M10 implementiert: reale Gesamtansicht, Revisionen, Aktualisierung, Fehler/Reparatur, CSS/Ressourcen und Quellen-/Fokuserhaltung. |
| `toylisp_multidocument_media_tests` | M11 implementiert: gemeinsame Bildprüfung, Einzelbild-/Gesamtansicht mit Ersetzen/Undo, defekte Bilder, Medien-Dateiansicht und bytegleicher Archiv-/Export-Roundtrip. |
| `toylisp_multidocument_navigation_tests` | M12 implementiert: reale Linkklicks, Ziele/Anker, getrennte Verläufe/Anzeigezustände, globale Actions, URL-Ursprung, Fake-Öffner und Fehlererhalt. |
| `toylisp_multidocument_display_tests` | M13 implementiert: Close/Reopen aller Seiten, Position/Zoom/Wrap, lokale Identität und Save As, Discard/Cancel, defekte Settings/Ziele, Layoutkorrektur und Dateierhaltung. |
| `toylisp_multidocument_acceptance_tests` | M14 implementiert: zwei vollständige Text-/HTML-Arbeitsmappen mit parallelem Texttab, tatsächlichen Makros/Evaluatoren, Dateiaktionen, Rendering/Reparatur, Navigation, ZIP-Roundtrip und Wiederherstellung. |
| `toylisp_multidocument_ui_tests` | M05-Shell implementiert: gemischte reale Tabs, Archiv-I/O, Objektliste, Dialoge und Dateierhaltung. |
| `toylisp_multidocument_editor_tests` | M06 implementiert: reale Subeditoren, Dateiaktionen, Dialoge/Konflikte/Abbruch, Historien, Jobs, Bildbetrachter und Medienverwaltung. Navigation und lokale Zustände prüfen die M12-/M13-Suiten. |

Die endgültige Aufteilung darf den technischen Abhängigkeiten folgen. Entscheidend
sind überprüfbares Verhalten und die folgenden Fall-IDs, nicht ein Target je Klasse.
Zusätzliche Testklassen erhalten Deklarationen in .h und Methoden in .cpp gemäß
AGENTS.md.

Alle automatischen Tests sind offline. Externe Links verwenden einen
Aufzeichnungs-/Fake-Öffnungsdienst. Provider, Makros und Fehlerfälle verwenden
vorhandene Fixtures, lokale Server oder Fake-Dienste; keine echten API-Aufrufe.
QSettings, Archive und Exporte liegen in isolierten temporären Verzeichnissen.
Der Benutzerbestand und dessen Einstellungen werden nicht verändert.

Build und Tests der Erweiterung setzen Qt 5.15.13 voraus. Markdown-Prüfungen
verwenden dessen native Unterstützung; ein Testpfad für Qt 5.12 oder einen
alternativen Markdown-Parser ist nicht Teil des Plans.

**Nachweis 1.3:** Die eigenständige Bibliothek besteht mit statischen und mit
Shared-Bibliotheken jeweils 5/5 CTest-Suiten; Core-only 3/3, Core plus Archive
4/4. Die beiden vollständigen ToyLisp-Builds und alle 24 Root-Suiten sowie die
separate Qt-freie Sanskrit-Suite bestehen. Die neue Installationssuite installiert
ausschließlich im Build-Verzeichnis und prüft nach Umbenennen des Prefix die
tatsächlichen Link-/Laufzeitschnittstellen, einschließlich Datei-I/O und
QObject-Signalen. Core-Verbraucher deaktivieren die QtGui-/QuaZip-Suche auch bei
vollständiger Installation; Shared-Archive-Verbraucher deaktivieren QuaZip.
Eine zusätzliche Installation nur der Core-Komponente dient den Pflicht-/Optional-
Fehlerfällen. Der [Bibliotheksplan](library-extraction.md) beschreibt K05–K08/K11
und die damals noch ausstehende abschließende Etappe 1.4. Linux ist geprüft; Windows
und macOS sind nicht verifiziert.

**Nachweis 1.4:** [K01–K11 sind unter Linux abgenommen](library-acceptance.md).
Das explizite Skript `acceptance-matrix.cmake` baut 24 unabhängige Konfigurationen
aus Core/Archive/Sessions, Debug/Release, statisch/Shared und Tests ON/OFF. Die
zwölf Konfigurationen mit Tests bestehen insgesamt 48 CTest-Suiten; die zwölf
ohne Tests bauen mit deaktivierter Qt-Test-Suche. Der Bibliothekstyp wird jetzt
auch an Quellbaum-Verbraucher weitergereicht und samt statischen Exportdefinitionen
geprüft. Pakettests ergänzen Versionsgrenzen, fehlende Abhängigkeiten und erneute
Suche aus Unterverzeichnissen. Öffentliche Header und Bibliotheksimplementierungen
bleiben gegenüber 1.3 unverändert. Beide ToyLisp-Builds, alle 24 Root-Suiten und
die separate Qt-freie Suite bestehen ebenfalls. Das Matrixskript ist bewusst kein
CTest-Eintrag, damit es keine weitere Matrix rekursiv startet.

**Nachweis 2.1:** Der [Renderer-Vertrag](renderer-contract.md) besteht unabhängig
mit Core+Render statisch und Shared je 4/4 Suiten, ohne Archive/Sessions/QuaZip.
Quellbaum- und installierte Verbraucher leiten einen eigenen Renderer ab und
prüfen dessen transaktionalen Aufruf, öffentliche Header und Abhängigkeitsgrenzen.
Die UI-Suite prüft zusätzlich einen injizierten alternativen Renderer für Gesamt-
und Inhaltsview samt Lebensdauer, Fehler/Reparatur und Quell-/Undo-Erhalt. Die
Ressourcensuite vergleicht den echten Adapter mit dem bisherigen Composer und
verwendet dessen Bilder nach Ende von Snapshot und Renderer. Aktuell bestehen
19 View-, 55 Ressourcen- und neun Vertragsprüfungen. Beide ToyLisp-Builds und alle
25 Root-Suiten bestehen; Core-only bleibt ohne QtGui/QuaZip bei 3/3 Suiten.

## 2. Prüffälle

Die Tabellen beschreiben jeweils Setup und erwartetes beobachtbares Ergebnis.
Sie sind keine Aufforderung, Implementierungsdetails nachzubauen.

### Format und Modell — MD-01, MD-03, MD-04

**M01-Nachweis:** F01–F03 sind in `libs/multidocument/tests/multidocumenttests.h/.cpp` umgesetzt:
ursprünglich 92 bestandene Qt-Testprüfungen einschließlich datengetriebener Grenz-/Fehlerfälle.
Die Suite läuft mit QCoreApplication und verlinkt weder QtGui noch QtWidgets.
Der damalige QuaZip-Smoke-Test prüfte die installierte Qt5-Abhängigkeit ohne Archiv-I/O.
Der Konfigurationsfehler bei absichtlich deaktivierter QuaZip-Paketsuche wurde
zusätzlich geprüft.

Seit Auslagerung 1.2 gehört der Smoke-Test zur Archivsuite. Die Modellsuite
hat jetzt 91 bestandene Prüfungen und benötigt kein QuaZip. Der eigenständige
Core-only-Build samt Verbraucherprüfung besteht ohne QtGui/QuaZip (2/2 Suiten).

| ID | Prüffall |
| --- | --- |
| F01 | Neuer Bestand enthält main.txt/style.css und die korrekten Auswahlen. Identität bleibt beim Umbenennen erhalten; Auswahl eines Objekts verändert keinen Inhalt. |
| F02 | Formatkennung, Version, eindeutige IDs/Pfade und notwendige Felder prüfen. Ungültiges Manifest wird vor Bestandsübernahme zurückgewiesen. Ein noch unvollständiger bearbeitbarer Bestand bleibt speicherbar; Inhaltsreferenzfehler werden erst beim Build behandelt. |
| F03 | Unicode, Leerzeichen, Unterverzeichnisse und innerhalb des Archivs gültiges ../ funktionieren. Doppelte/mehrdeutige Archivpfade, absolute Ausbruchspfade und Verweise außerhalb des Bestands werden erklärt zurückgewiesen. |

### Archive und Erhaltung vorhandener Dateien — MD-03, MD-04

**M02-Nachweis:** `libs/multidocument/tests/multidocumentarchivetests.h/.cpp` enthält
ursprünglich 49, seit 1.2 mit der verlagerten QuaZip-Probe 50 bestandene
Qt-Testprüfungen. Die Suite benötigt nur QCoreApplication, QuaZip und Qt Test.
Gemischte Objektbestände, leere Dateien und reine Manifestarchive,
1024-Byte-Pfade und ein 64-MiB-Objekt überleben den Roundtrip.
Unicode, Leerzeichen, URL-Sonderzeichen, IDs, Objektfolge, Auswahlen und
CRLF-Bytes bleiben erhalten. Defekte CRCs, fehlende/zusätzliche Dateien,
doppelte/ungültige Pfade, Spezialdateien und Grenzüberschreitungen werden
zurückgewiesen, ohne das Zielmodell zu verändern.

Fehler bei Öffnen, Schreiben, ZIP-Abschluss und Commit werden injiziert;
Nullschreibvorgänge und Abbrüche sind enthalten. Echte QSaveFile-Stagingdateien
prüfen den Erhalt bestehender Ziele und das Ausbleiben partieller neuer Dateien.
Speichern unter, Export aktueller Modellbytes und konsistente Wert-Snapshots
werden separat geprüft. `libs/multidocument/tests/fixtures/zipinterop.py` vergleicht alle geschriebenen Bytes mit
Python-stdlib zipfile und erzeugt ein rücklesbares ZIP mit anderer Reihenfolge,
expliziten Elternverzeichnissen und ZIP64-Headern. Python war verfügbar; der
Test lief ohne Skip.

M03 prüft zusätzlich Archivpfad, gemeinsamen Dirty-Status und den Erhalt von
Text-/Datei-Historien bei Laden, Speichern und Export. UI-Dialoge und die
vorhandenen Editor-Widgets bleiben ihren folgenden Etappen vorbehalten.

| ID | Prüffall |
| --- | --- |
| A01 | Roundtrip mit UTF-8-Text, CRLF-Text, HTML, CSS, PNG, Audio und unbekannten Binärdaten. Inhalte, relevante Metadaten, Pfade und Auswahlen bleiben erhalten; unbearbeitete Binärdaten bytegenau. |
| A02 | Nicht-ZIP, ZIP ohne Manifest, beschädigtes/trunkiertes ZIP, defekte Einträge und unbekannte Version melden. Ein zuvor geöffneter Bestand und seine Undo-Historien bleiben unverändert. |
| A03 | Fehler bei temporärem Schreiben, ZIP-Abschluss und atomarem Commit gezielt injizieren. Die vorhandene Zieldatei bleibt bytegleich, Bearbeitungen bleiben verfügbar, der Speicherstatus wird nicht fälschlich sauber. Kein direkter Schreib-Fallback. |
| A04 | Speichern unter erfolgreich/abgebrochen/fehlgeschlagen. Erst Erfolg ändert den gültigen Archivpfad; ursprüngliche Datei und Bestandsinhalt werden nicht versehentlich überschrieben oder neu geladen. |
| A05 | Export verwendet aktuellen, gegebenenfalls ungespeicherten Inhalt. Erfolg ändert den Archiv-Dirty-Zustand nicht; ein Exportfehler erhält eine bestehende Zieldatei. |
| A06 | Mit QuaZip geschriebene Datei zusätzlich mit einem unabhängigen ZIP-Leser öffnen und Einträge vergleichen, etwa Python-stdlib zipfile, wenn verfügbar. Normale ZIP-Dateien erzeugen keine proprietären äußeren Container. |

Schreibfehler werden über einen testbaren I/O-Vertrag erzeugt, nicht allein über
chmod-Annahmen, die unter anderen Benutzerrechten unzuverlässig sind.
Die in M01 festgelegten [Größenlimits](format-v1.md) werden an den Grenzen
geprüft; keine unbemerkte Inhaltskürzung. M02 prüft zusätzlich beim tatsächlichen
Archivlesen die Manifest-, Einzel-/Gesamtbyte-, Pfad-, Objekt- und
Verzeichniseintragsgrenzen.

### Dateiaktionshistorie und Speicherstatus — MD-04, MD-14

**M03-Nachweis:** `libs/multidocument/tests/multidocumentsessiontests.h/.cpp` implementiert die
Sitzungsebene von U01–U06 und A02–A05 mit 48 bestandenen Qt-Testprüfungen.
Die Suite läuft mit QGuiApplication/offscreen, ohne QtWidgets oder UI-/Evaluator-
Verknüpfung. Text-Undo/-Redo wird am wirklichen QTextDocument ausgeführt.

- Anlegen der drei Texttypen, unabhängiger Mehrfach-Dateiimport, atomare
  Konfliktentscheidungen mit anderem Namen, Ersetzen oder Abbrechen.
  Auch ein später Abbruch nach einer bereits vorbereiteten Ersetzung erhält
  Bestand, Ausgabe-IDs, Revision, Historien und aktive Inhaltsgeneration.
- Umbenennen erhält Textdokument und Auswahl; Quellverweise bleiben unverändert.
  Umbenennen auf ein vorhandenes Ziel und Rücknahme erhalten beide Identitäten.
- Löschen und Ersetzen erhalten ungespeicherten Text, Text-Undo und Text-Redo.
  Dateiredos verwenden die jeweils zuletzt bearbeitete Inhaltsversion.
  Ein neuer Dateischritt verwirft nur Datei-Redo und gibt nicht mehr benötigte
  Versionen frei. Wirkungslose und fehlerhafte Aktionen erhalten den Vorwärtszweig.
- Hauptdokument-/CSS-Auswahl sowie deren Leerung nach Löschen/Typwechsel sind
  reversibel. Ungültige Auswahlen und übergroße Importdaten werden zurückgewiesen.
- Gemeinsamer Dirty-Status bei verschachteltem Text-/Datei-Undo, Speichern
  entfernter Objekte und Wiederherstellung anders gesicherter Versionen.
  Commitfehler, Abbruch und Öffnungsfehler erhalten Archivpfad und Cleanstand.
  Export nutzt aktuelle Entwürfe ohne die Sitzung sauber zu markieren.
- Auftragstoken werden durch Deaktivierung dauerhaft ungültig, auch nach
  Datei-Undo. Die tatsächliche Editor-Job-Cancellation wird später mit E03 geprüft.
- Byteerhaltung beim Textöffnen, UTF-8-Fehler einschließlich unvollständiger
  Sequenzen, CRLF/LF, BOM, gemischte Zeilenenden und reine Anzeigeänderungen.
  Eine Änderung während des Speicherns wird nicht irrtümlich sauber markiert.

| ID | Prüffall |
| --- | --- |
| U01 | Neue Datei und Mehrfachimport mit Undo/Redo. Namenskonflikte: anderer Name, Ersetzen, Abbrechen. Abbruch verändert weder Bestand noch Historie; ein neuer Schritt verwirft nur den Datei-Redo-Zweig. |
| U02 | Umbenennen eines offenen Objekts, auch des Hauptdokuments. Editor und Identität bleiben erhalten, Quellverweise bleiben unverändert. Undo stellt Namen und vorherige Erreichbarkeit wieder her. |
| U03 | Ungespeicherten Text mit vorhandener Text-Undo-/Redo-Historie löschen, Datei-Undo und Datei-Redo ausführen. Wiederhergestellter Inhalt und Text-Historie bleiben benutzbar; keine Wiederbelebung alter Jobs. |
| U04 | Bild und Text ersetzen, auch bei ungespeichertem Text. Datei-Undo/Redo stellt den passenden vorherigen/nachfolgenden Inhalt samt Objektsitzung wieder her. Andere Objekte bleiben unverändert. |
| U05 | Hauptdokument-/CSS-Auswahl ändern und rückgängig machen. Löschen eines ausgewählten Objekts und Wiederherstellen erhalten die passende Auswahl beziehungsweise einen erklärten fehlenden Einstieg. |
| U06 | Struktur- und Textänderungen in mehreren Objekten mit Speichern, Text-Undo und Datei-Undo verschachteln. Gemeinsamer Dirty-Zustand stimmt mit dem gesicherten Bestand überein; Speichern löscht keine Historie. |

### Subeditoren und verzögerte Jobs — MD-05, MD-06

| ID | Prüffall |
| --- | --- |
| E01 | Einfache Tabs und Subeditoren teilen Evaluatorumgebungen und denselben MacroService. Interpreterwechsel, Restart und Aktivitätszählung erfassen auch verborgene Subeditoren. Vorhandene Queue-Limits bleiben wirksam. |
| E02 | Globale Makro-, Clipboard-, Suchen/Ersetzen-, Zoom-, Wrap- und Text-Undo-Actions treffen nur den sichtbaren aktiven Texteditor. Ein View bearbeitet nie die Auswahl des zuletzt sichtbaren Subeditors. |
| E03 | Verzögertes Ergebnis nach Wechsel zu anderem Objekt/View/äußerem Tab, nach Umbenennen sowie nach Löschen, Ersetzen und Schließen prüfen. Nur der weiterhin gültige Ursprungsbereich erhält ein Ergebnis; abgebrochene Jobs werden durch Undo nicht erneut ausgeführt. |
| E04 | Öffnen, Komponieren, Refresh, Navigation und Zustandswiederherstellung mit gezählten Fake-Evaluatoren/Provider-/Makroaufrufen prüfen. Alle Zähler bleiben dabei unverändert. |
| E05 | Subeditorwechsel erhält Text, Cursor/Auswahl, Zoom, Wrap, Modifiziert-Zustand und beide Text-Historien. Spätes Ergebnis bewegt den Benutzerfokus nicht zurück. Save-/Close-Dialoge werden nicht von alten Jobs nachträglich unterlaufen. |

### Fenster und Actions — MD-04, MD-05, MD-14

**M04-Nachweis:** `tests/documenttabtests.h/.cpp` enthält 21 bestandene
Qt-Testprüfungen ohne Skips. Der zusammengesetzte Host ist eine generische
Testfixture mit mehreren echten Editoren und einer Anzeige ohne aktiven Editor;
er ist kein MultiDocumentEditor. Die Suite prüft:

- Bestehender Editor als unverändertes äußeres Widget, korrekter Datei-/Dirty-
  Vertrag und Save-As-Pfadmeldungen auch bei bereits sauberem Text.
- Gemischte äußere Tabs, wechselnder aktiver Subeditor, gesperrte Textaktionen
  ohne Textziel beziehungsweise bei Read-only und korrektes Wrap-/Zoom-Ziel.
- Save As erfolgreich, abgebrochen und fehlgeschlagen; Speichern adressiert
  den ganzen äußeren Tab, auch nach einem Zielwechsel während des Dialogs.
- Bereits geöffneten kanonischen äußeren Dateipfad wieder auswählen.
  Save/Discard/Cancel und gescheitertes Speichern beim Schließen.
  Verschieben während modaler Fragen prüft/schließt jedes ursprüngliche
  Dokument genau einmal. Leere Tabcontainer und erneutes Anlegen funktionieren.
- Verborgene Evaluierungen mitzählen/abbrechen; keine späte Textänderung während
  einer Schließfrage. Beim Anwendungsschluss werden vor der ersten Frage alle
  betroffenen Tab-Jobs abgebrochen.
- Dynamisch ergänzte Editoren beobachten, Meldungen dem äußeren Tab zuordnen
  und doppelte Verbindungen vermeiden. Editor- und Fensterabbau erhalten
  gültige Benachrichtigungs-/Dienstlebensdauer.
- Echte Python-Auswahlmakros aus verborgenem Test-Subeditor und einfachem Tab
  über den gemeinsamen Dienst; Neustart und Interpreterwechsel stoppen beide.
  Ein neuer Auftrag bestätigt den frischen Workerzustand.

Die bisherigen Fenster-/Datei-, Undo-, Wrap-/Zoom-, Block- und Makroregressionen
laufen unverändert weiter. Reale MultiDocument-Tabs sind seit M05 vorhanden;
Subeditoren seit M06, die Back-/Forward-Aspekte von G02 prüft seit M12 die Navigation.
Dieser automatisierte Nachweis prüft keine nativen Dateidialoge. Der aktuelle
manuelle Desktopstand ist im M14-Abnahmeprotokoll festgehalten.

**M05-Nachweis:** `tests/multidocumentuitests.h/.cpp` ergänzt 27 bestandene
Qt-Testprüfungen ohne Skips für die tatsächliche MultiDocument-Shell:

- New-MultiDocument-Action, eigene Toolbar, Dateiliste/Objektwahl und klar
  deaktivierte Gesamtansicht. Ein vorhandener Texttab und seine Auswahl bleiben
  erhalten; globale Textactions sind in der Shell deaktiviert.
- Neu speichern, Standardendung .zip, explizit andere Endung, schließen und
  wieder öffnen. ZIP-Signatur und .ZIP-Namen werden erkannt; Textdateien und
  ihr bisheriges Speicherverhalten bleiben erhalten.
- Gemischter Roundtrip mit Unicode-Pfaden, UTF-8-/CRLF-Text, HTML, CSS, PNG,
  Audio und unbekannten Bytes. Sitzungsänderungen werden über die globalen
  Datei-Actions gesichert; Text- und Datei-Historien bleiben erhalten.
- Save As erfolgreich, abgebrochen und mit injiziertem atomarem Commitfehler.
  Ursprüngliche Archive, vorhandene Ziele und der aktuelle Pfad bleiben bei
  Fehlschlag erhalten. Schließen prüft Save/Discard/Cancel, Commitfehler und
  Abbruch des Dateinamendialogs auch bei einem neuen Bestand.
- Gewöhnliches ZIP ohne Manifest, falsche Version, fehlende Payload, trunkiertes
  ZIP, Nicht-ZIP mit .zip-Endung und ungültige Textdatei melden Fehler.
  Kein fehlerhafter Kandidat wird als Tab veröffentlicht; vorheriger Tab,
  Entwürfe und Objektauswahl bleiben unverändert.
- Leerer Manifestbestand, Duplikatöffnung, keine automatische Auswertung und
  gemeinsames Anwendungsschließen mit einem Texttab.
- Screenshots bei normaler und schmalerer Fensterbreite erzeugt und gesichtet.

Die Textentwürfe/Dateiänderungen dieser Shell-Tests werden gezielt über die
Sitzungs-API erzeugt. Reale GUI-Bearbeitung und Jobs mehrerer Subeditoren sowie
Export per UI (A05) sind mit M06 ergänzt. Die A05-Archiv-/Sitzungstests
laufen in der vollständigen Suite weiter.

**M06-Nachweis:** `tests/multidocumenteditortests.h/.cpp` ergänzt 34 bestandene
Qt-Testprüfungen ohne Skips:

- Direktes Anbinden eines bereits bearbeiteten QTextDocuments erhält Text und
  Undo. Widgets werden vor ihrem Quelldokument zerstört, auch bei extern
  gehaltener Objektsitzung und beim Abschneiden des Datei-Redo-Zweigs.
- Quelltexteditoren für Text/HTML/CSS, aktive globale Clipboard-/Undo-/Zoom-/
  Wrap-Actions, kein Textziel in Dateiansicht. Wechsel und Datei-Undo erhalten
  Auswahl, Cursor, beide Scrollpositionen und Text-Historien. Textänderungen
  aktualisieren Größe/Stern, ohne Tabellenzeilen neu anzulegen.
- Echte Anlege-, Import-, Export-, Umbenennungs-, Ersatz- und Konfliktdialoge.
  Mehrfachimport mit Ersetzen/anderem Namen/Abbruch; externe Änderungen nach
  Import wirken nicht auf den Bestand. Dialogabbrüche erhalten Entwürfe und
  Historien. Hauptdokument-/CSS-Auswahl, Löschen und Datei-Undo/Redo.
- Keine Datei-Shortcuts; Ctrl+Z ändert nur Text. Dieselben QAction-Instanzen
  stehen im Kontextmenü; schmale Toolbar bietet Redo im Überlauf an.
- Export aktueller Entwürfe ohne Cleanmarker-Veränderung; globales Speichern
  erhält Text-Undo und dessen anschließende Dirty-/Clean-Übergänge.
- Verzögerte Evaluierung nach Umbenennen bleibt gültig und bearbeitet nur den
  Ursprung. Löschen/Ersetzen plus Undo verwirft alte Jobs dauerhaft; neue Jobs
  auf der wiederhergestellten Version funktionieren.
- Geteilte Arithmetikumgebung sowie echter gemeinsamer Python-Worker für einfache
  Tabs, mehrere Subeditoren und `==macro`. Verborgene Aufträge, Statuszähler,
  Queue-Reihenfolge, Restart und Interpreterwechsel. Soft-Abbruch erhält den
  Workerzustand, expliziter Reset beginnt frisch. Schließabbruch erhält das
  Dokument, nachdem verborgene Jobs bereits vor der Nachfrage gestoppt wurden.
- Bildanzeige, Ersetzen und Undo mit geprüften Pixeln; Audio/opaque Bytes ohne
  Veränderung und binärer Export. Ungültiges UTF-8/Bild meldet Fehler ohne
  Inhaltsänderung; UI-Diagnose nennt den internen Pfad im Output.
- Screenshots für Subeditor, Dateiansicht und schmale Oberfläche erzeugt und
  gesichtet. Native Desktopdialoge bleiben manuell zu prüfen.

Die bestehenden Makro-/Blocktests prüfen zusätzlich unverändert Spannenänderung,
Überlappungsabbruch, Queue-Limits, Fehler, Timeout und Interpreterzustand. E04s
Composer-/Refresh-/Navigationsanteile sowie persistierte Anzeigezustände sind
noch keine ausgeführten M06-Nachweise.

| ID | Prüffall |
| --- | --- |
| G01 | Mehrere einfache und zusammengesetzte Tabs öffnen, wechseln und schließen. Globale Datei-Actions, Titel, Dirty-Markierung, Dateipfad und Zähler beziehen sich auf das richtige äußere Dokument. |
| G02 | Vorhandene einfache Texttabs behalten Datei-, Undo-, Wrap-, Zoom- und Schließverhalten. In ihnen sind neue Back-/Forward-Actions deaktiviert. Keine zusätzliche gespeicherte Zoom-/Wrap-Präferenz. |
| G03 | Gesamtes MultiDocument mit Save/Discard/Cancel schließen, einschließlich mehrerer geänderter Objekte und laufender Jobs. Cancel erhält das Dokument; gescheitertes Speichern verhindert dessen Schließen. |
| G04 | Datei-Undo-/Redo-Buttons sind lokal, tragen die vereinbarten Namen/Tooltips und korrekten Enabled-Zustände. Shortcutlisten sind leer. Ctrl+Z im Text verändert nur Text; Ctrl+Z in der Dateiansicht löst kein Datei-Undo aus. |
| G05 | Dateiliste, Objektwahl, Hauptdokumentmarkierung, Kontextmenü und Toolbar benutzen dieselben Ziele. Bei schmalem Fenster sind Aktionen über den Überlauf erreichbar; globale Navigation und lokales Datei-Undo sind unterscheidbar. |

### Textsprache und literale Bereiche — MD-07

**M07-Nachweis:** `tests/multidocumentrendertests.h/.cpp` enthält 59 bestandene
Qt-Testprüfungen ohne Skips mit QGuiApplication/offscreen und ohne Widgets:

- Text-/HTML-Modus, LF/CRLF/CR, Leerzeilen, Block-/Inline-HTML, Vergleiche und
  Entities. Unmarkiertes Markdown und mathematische LaTeX-Schreibweise bleiben Text.
  Kommentare allein erzeugen keine zusätzlichen Absätze.
- Devanagari-Klasse mit Virama, Vokallängen, neutralen Ziffern/Satzzeichen,
  Entities und Inline-Tags; keine Klassifizierung gemischter Schriften oder
  reiner Satzzeichen. Kein Umschreiben der Schreibweise.
- lines mit CSS-Farbe/Schrift, sichtbaren Leerzeilen und zusätzlichem Umbruch.
  Echte Layoutzeilen bei verschiedenen Breiten, auch für überlange Einzelwörter.
- Native Markdown-Überschriften, Fettdruck/Kursivschrift, Listen, Tabellen und
  Linkziele an tatsächlichen Dokumenteigenschaften geprüft.
- Literale Include-/Bereichsbeispiele in HTML-pre/code, Markdown-Inlinecode,
  Fences und eingerücktem Code, auch in Listen/Zitaten. Kommentare, Attribute,
  CSS und Entities lösen keine eigenen Konstruktionen aus. Auch ein fehlerhaftes
  Beispieltag im Code bleibt sichtbar statt einen Syntaxfehler auszulösen.
- Eigene Syntaxfehler mit Pfad/Zeile/Spalte, verschachtelte Bereiche,
  Include-href-Dekodierung, Quellenbereiche und Verschachtelungsgrenze.
  Fehlschlag erhält Parserausgabe beziehungsweise letzten Kandidaten.
- HTML-Tags/Attribute ohne Sanitizer, echte CSS-Priorität bei gleichen und
  spezifischeren Regeln sowie Inline-Styles. Ignoriertes CSS ist kein Fehler.
  Neubau nach CSS-Ersetzen und Datei-Undo verwendet den aktuellen Entwurf.
- Snapshot-Komposition erhält Text-/CSS-Bytes, Auswahl/Cursor, Undo-Schritte,
  Dirty-Status und Revision. Ungültiges Quell-/CSS-UTF-8 meldet den richtigen Pfad.
  Ein echtes Include wird bis zur M08-Auflösung ausdrücklich zurückgewiesen.
- Qt-Ressourcenanforderungen lesen keine gleichnamigen Host-Dateien; auch die
  direkte Bild-Fallback-Ladung wird verhindert. Temporäre Markdown-Anforderungen
  bleiben beim fertigen Kandidaten erhalten. Das ist keine M08-Existenzprüfung.
- Darstellungsprobe `build/toylisp-multidocument-language.png` erzeugt und
  gesichtet; sie zeigt einen Dokumentkandidaten, keine fertige GUI-Gesamtansicht.

Damit sind P01–P06 sowie M07-Anteile von C01–C03/R01 abgedeckt. Relative
Ressourcenherkunft gehört zu M08, Viewer-Wiederverwendung und sichtbarer
Aktualisierungszyklus zu M10. Die bestehende vollständige Regression läuft weiter.

| ID | Prüffall |
| --- | --- |
| P01 | Im Textmodus Leerzeilen zu Absätzen, einzelne LF zu Leerraum und langer Text zu visuellen Umbrüchen. In HTML keine zusätzliche Absatzautomatik; vorhandene Block-/Inline-Tags nicht doppelt einpacken. Quelle und Undo bleiben unverändert. |
| P02 | Devanagari-Absätze mit neutralen Satzzeichen/Ziffern erhalten die passende Klasse; gemischte Buchstaben und reine Satzzeichen nicht. Finale Virama und Vokallängen bleiben exakt erhalten. |
| P03 | lines erhält explizite LF, erlaubt zusätzlichen Umbruch überlanger Zeilen und verwendet die CSS-Schrift. Gleichartige gewöhnliche Absätze behalten ihren normalen Fließtextumbruch. |
| P04 | Nur markierte Markdown-Bereiche verarbeiten: Überschriften, Listen, Tabellen, Hervorhebung, Links und Code. Unmarkiertes Markdown sowie mathematische LaTeX-Schreibweise nicht still als neue Sprache interpretieren. |
| P05 | HTML mit Klassen, IDs, Bildern, Links, Tabellen und Inline-Styles durchreichen. Keine eigene Sanitizer-Whitelist. Tatsächliche unterstützte Qt-Formatierung anhand stabiler Dokumenteigenschaften prüfen. |
| P06 | Fehlende Endtags und Include-Pflichtattribute melden mit richtiger Ursprungszeile. Escapete Tags, Markdown-Inline-/Blockcode und HTML-pre/code bleiben literal; ihre scheinbaren Includes laden nichts. |

Umbruchprüfungen verwenden reale Dokumentbreiten und Layoutzeilen statt
plattformabhängiger Vollbild-Pixelgleichheit. Parserprüfungen allein beweisen
keinen korrekten QTextBrowser-Umbruch.

### Includes und Ressourcen — MD-08

**M08-Nachweis:** `tests/multidocumentresourcetests.h/.cpp` enthält 54 bestandene
Qt-Testprüfungen ohne Skips mit QGuiApplication/offscreen:

- Verschachtelte und mehrfach gleiche Includes mit Text-/HTML-Modi und realen
  Bildern/Linkformaten. Direkte/indirekte Include-Zyklen mit Dateikette; 64 aktive
  Dateien funktionieren, eine längere Kette meldet einen Fehler.
- Tatsächliche native Markdown-Bilder/Links und Referenzdefinitionen behalten
  ihren Ursprungsordner. Codebeispiele und literale Include-Tags aktivieren keine
  scheinbaren Ressourcen. Gewöhnliche Linkziele mit fehlerhaftem Eigeninhalt
  werden nicht komponiert; gegenseitige Links bleiben gültig.
- Fehlende Includes, Bilder, Links, verknüpftes/selektiertes CSS und CSS-URLs/-Importe
  sowie Inline-/eingebettete CSS-Referenzen melden die Quelle. Strukturell fehlende
  Manifestobjekte bleiben bereits Modell-/Archivfehler (M01/M02). Im M08-Test ist
  etwa ein fehlendes Importziel des ausgewählten Stylesheets der Referenzfehler.
- Host-/absolute/fremde Paket-URLs, Netzwerkressourcen, interne Queries,
  Ausbruchspfade einschließlich kodierter Varianten, Backslashes und ungültiges
  UTF-8 werden verworfen. Unicode, Leerzeichen, %, #, ?, & und genau einmalige
  Dekodierung funktionieren; interne und externe Linkfragmente bleiben erhalten.
- Verknüpftes, importiertes, eingebettetes und Inline-CSS behalten ihre Herkunft.
  CSS-Escapes funktionieren; Kommentare und content-Strings laden nichts.
  CSS-Importzyklen funktionieren mit Qt-URL-Deduplizierung. Vorhandene C03-
  Sprachprüfungen laufen weiter, ohne neuen globalen Message-Handler.
- Bilder/Kataloge bleiben nach Snapshot-/Builder-/Kandidatenabbau gültig und
  zwischen Beständen getrennt. Alter und neuer Kandidat desselben Bestands
  behalten nach Bildersatz ihren jeweiligen Pixelstand.
- Umbenennen/Löschen einer referenzierten Datei verursacht einen Buildfehler;
  Datei-Undo repariert ihn. Bildersatz und Undo erscheinen im nächsten Kandidaten.
  Komposition erhält Text, Auswahl/Cursor, Text-Undo, Dirty-Status und Revision.
- Defekte Bilder, nicht einschließbare Objekttypen, ungültiges UTF-8 und Syntax
  in Include-Dateien melden Fehler am richtigen Ort. Fehlgeschlagene Neubauten
  erhalten den letzten Kandidaten; der erste Fehlschlag veröffentlicht nichts.
- Selbstenthaltene SVG-Formen und Rasterdatenbilder funktionieren. Verknüpfte
  SVG-Bilder/XML-Stylesheets und verschachtelte SVG-Datenbilder werden vor dem
  Decoder abgefangen. Ein vorhandenes Hostbild wird nicht ersatzweise geladen.
- Die Paket-Darstellungsprobe wurde erzeugt und gesichtet. Keine zusätzliche
  sichtbare Gesamtansicht oder Windows-Verifikation wird damit behauptet.

I01–I05, Ressourcenherkunft von C02 und der Kandidatenanteil von R02 sind damit
ausgeführt. Die sichtbare Veraltet-/Reparaturanzeige prüft die separate M10-Suite.

| ID | Prüffall |
| --- | --- |
| I01 | Verschachtelte Includes aus Unterverzeichnissen; Text/HTML-Modi, Bilder, Links und CSS-URLs relativ zu ihren jeweiligen Ursprungsobjekten. Leerzeichen/Unicode/URL-Kodierung und Fragmente korrekt auflösen. |
| I02 | Direkter und indirekter Include-Zyklus mit nachvollziehbarer Kette; wiederholtes Include in unabhängigen Zweigen erlaubt. Gegenseitige normale Links führen zu keinem Include-Zyklus. |
| I03 | Fehlendes Include, Bild, ausgewähltes CSS, CSS-Ressource oder internes Dateilinkziel verhindern Veröffentlichung des Kandidaten und melden die Referenz. Kein Rückgriff auf gleichnamige Dateien im Host-Arbeitsverzeichnis. |
| I04 | Mehrere Bestände mit gleichen internen Namen gleichzeitig anzeigen. Ressourcen und CSS dürfen nicht zwischen Archiven verwechselt werden; Daten bleiben nach Kandidatenveröffentlichung gültig. |
| I05 | Referenziertes Objekt umbenennen/löschen: kein automatisches Umschreiben der Quelle, Buildfehler. Nach Korrektur der Quelle oder Datei-Undo funktioniert der nächste Build wieder. |

### Vorhandene Verse und Auswertungsblöcke — MD-09

**M09-Nachweis:** `tests/multidocumentevaluationtests.h/.cpp` enthält 26 bestandene
Qt-Testprüfungen ohne Skips mit QGuiApplication/offscreen:

- Vollständige Blockgrenzen, LF/CRLF/CR/Unicode-Zeilentrenner und Originaloffsets.
  Marker werden nur im Kandidaten ausgelassen. Nächster Input begrenzt die Suche,
  unvollständige Blöcke verlieren weder Ergebnis noch folgende Absätze.
- Codebeispiele in HTML-pre/code und Markdown-Fence-/Inline-/eingerücktem Code,
  Kommentare und Attribute bleiben ohne Auswertungsaktivierung.
- C++-/Python-MW-/PWG-Formatfixtures mit echten Qt-Tabellen, sichtbaren Bedeutungen,
  Semikolons, erhaltenen Ellipsen, wiederholten Wörtern und deduplizierten Einträgen.
  IAST-/Formzuordnung und Unspecified/ungewohnte/leere Merkmale bleiben erhalten.
- Hinweise, fehlende Stichwörter/Glossen, Teilfehler und ungewöhnliche Restzeilen
  bleiben sichtbar. Unbekannte Ergebnisse werden literal gezeigt, auch mit
  scheinbarem HTML/Include. Kein daraus abgeleitetes Ressourcenladen.
- Mehrfachblöcke in HTML, lange Bedeutungstexte ohne zusätzliche Kürzung,
  Auswahlmakro-Berichte ohne Marker innerhalb klarer Absatz-/Markupgrenzen.
  Bare-Reports in Code werden nicht als Versdarstellung aktiviert.
- Unabhängige Padapāṭha-/Grammatikabsätze mit tatsächlichen Layoutzeilen bei
  unterschiedlichen Breiten; vom Benutzer gesetzte CSS-Farben an echten Formaten.
- Included Auswertung behält Herkunft; Komposition erhält Quelltext, Auswahl,
  Undo-Schritte, Dirty-Status und Revision. Die bestehende Offline-C++-Verse-Suite
  komponiert zusätzlich ihre tatsächliche Ausgabe und prüft unveränderte Anzahl
  der Provideranfragen sowie Editorinhalt, Cursor und Undo (E04).
- Kandidaten-Darstellungsprobe erzeugt und gesichtet. Die vorhandenen Block-,
  Makro- und Sanskrit-Regressionen laufen weiter; GUI-Veröffentlichung prüft die M10-Suite.

| ID | Prüffall |
| --- | --- |
| V01 | Aufgezeichnete C++- und Python-Verse-Ausgaben mit Padapāṭha, Grammatik und MW/PWG: horizontale Wortfolgen, vollständige ausgegebene Bedeutungen in vertikaler Tabelle. Semikolons innerhalb einer Glosse nicht als neue Wörterbucheinträge missdeuten. |
| V02 | Wiederholte Wörter, deduplizierte Lemmata, Kompositateile und Unspecified/_ behalten Reihenfolge und vorhandene Zuordnung. Keine erfundenen Kurz-/Satzübersetzungen. Unterschiedliche Zeilenumbrüche beider horizontaler Absätze sind zulässig. |
| V03 | Teilergebnisse, fehlende Glossen, Hinweise und zusätzliche Diagnosen bleiben lesbar. Nicht vollständig strukturierbare Daten erhalten einen verständlichen Text-Fallback statt Inhaltsverlust. |
| V04 | Auswertungsmarker verbergen, Eingabe/Ergebnis erhalten und bestehende nächste-Input-Grenze respektieren. Marker in Codebeispielen bleiben sichtbar; unvollständige Blöcke vernichten keine nachfolgenden Absätze. |

### CSS und Qt-Diagnosen — MD-10

| ID | Prüffall |
| --- | --- |
| C01 | Gleichrangige Regeln aus style.css haben durch die Einbringungsreihenfolge Vorrang. Spezifischere/Inline-Angaben behandelt Qt; kein zusätzliches globales Erzwingen. An realen Zeichen-/Blockformaten prüfen. |
| C02 | CSS-Bearbeitung und Datei-Undo aktualisieren nach erneutem Build auch schon angezeigte Inhalte. Relative CSS-Ressourcen behalten ihre Herkunft. |
| C03 | Unerwartetes Layout/ignorierte CSS-Angaben sind allein kein harter Buildfehler. Vorhandene Qt-Warnungen können angezeigt werden; es wird kein vollständiges Konfliktprotokoll erwartet. Die Weiterleitung erzeugt keine rekursive Logschleife. |

### Aktualisierung und Fehlerzustände — MD-11

**M10-Nachweis:** `tests/multidocumentviewtests.h/.cpp` enthält 18 bestandene
Qt-Testprüfungen ohne Skips, ausgeführt mit Qt 5.15.13/Fusion/offscreen:

- R01: lazy angelegter wiederverwendeter Browser, aktueller ungespeicherter
  Text/CSS/Include-/Bildstand und unveränderte Quellbytes, Revision, Dirty-Status,
  Quelllayout, Auswahl und Text-/Dateihistorie. Expliziter Refresh verändert
  auch einen zuvor gespeicherten sauberen Bestand nicht.
- R02: erster Fehler mit leerem Browser und Fehler nach Erfolg mit demselben
  erhaltenen Dokument; Statuszeile und Output mit Archiv, Pfad und Quellzeile.
  Erfolgreiche Reparatur entfernt den Fehlerstatus. Fehlende Include-Bilder
  melden ihren ursprünglichen Dateipfad.
- R03: schnelle sichtbare Änderungen werden zu einem Build gebündelt;
  versteckte Dateien-/Subeditorseiten und andere äußere Tabs warten bis zum
  Anzeigen. Erneutes Anzeigen eines aktuellen Views verwendet ihn weiter.
  Expliziter Refresh baut auch verborgen, ohne zum View umzuschalten.
- R04: während eines Builds geänderte Revisionen verwerfen sowohl veraltete
  Erfolge als auch veraltete Fehler. Verzögerte reguläre Evaluator-/Makro-
  Ergebnisse erscheinen nach neuem Build; gezählte Fake-Aufträge bleiben bei
  einem Aufruf, auch nach Refresh und Ergebnis-Undo.
- R05: gleiches Ziel behält Auswahl, Leseposition und Zoom; Refresh und spätes
  Ergebnis behalten den Fokus. Hauptdokumentwechsel und Laden setzen das Ziel
  nachvollziehbar neu; fehlgeschlagenes Laden behält die bisherige Darstellung.
- C01–C03: gleiche CSS-Regeln, Inline-Spezifität, ignorierte Eigenschaft ohne
  harten Fehler, CSS-Text-Undo und CSS-Datei-Undo/Redo an tatsächlichen Qt-Formaten.
  Relative Ressourcen und Kandidaten verschiedener Bestände bleiben getrennt.
  Es gibt keinen dokumentbezogenen Qt-Warnungskanal oder globalen Message-Handler;
  keine vollständige Warnungs-/CSS-Konfliktweiterleitung wird behauptet.

Die Screenshot-Prüfung erzeugt die reale Gesamtansicht bei breitem und schmalem
Fenster. Native Desktop-/Windows-Prüfung ist nicht enthalten. Details:
[View-Vertrag](views.md). Navigation prüft die M12-Suite;
persistierte Anzeige prüft die M13-Suite.

| ID | Prüffall |
| --- | --- |
| R01 | Erstaufruf erzeugt einen View, Folgeaufruf verwendet ihn wieder. Ungespeicherte Text-/CSS-/Bildänderungen erscheinen, ohne Quellen, Auswahl, Undo oder Speicherstatus durch den Build zu verändern. |
| R02 | Fehler nach vorherigem Erfolg erhält das letzte gute Ergebnis mit Veraltet-Markierung. Fehler beim ersten Build zeigt einen brauchbaren Fehlerzustand. Erfolgreiche Reparatur entfernt den Fehlerzustand. |
| R03 | Verborgener View wartet; sichtbarer View bündelt schnelle Änderungen. Anzeigen eines veralteten Views und ausdrückliches Aktualisieren bauen neu. Zoom/Scroll und reine Subeditorwechsel verursachen keinen inhaltlichen Neuaufbau. |
| R04 | Veralteter Build-Kandidat nach neuer Bestandsrevision wird verworfen. Ein spät eintreffendes Editor-Ergebnis löst den passenden neuen Build aus, keinen Makro-/Provider-Neuaufruf. |
| R05 | Aktualisierung erhält möglichst Ansichtsziel/Leseposition und lenkt den Fokus nicht auf einen anderen Subeditor. Fehlerausgabe benennt den richtigen Bestand und, soweit bekannt, Objekt und Quellzeile. |

Asynchrone Assertions warten auf Signale/Zustände, nicht auf starre lange Sleeps.
Es gibt keine Timing-Pass/Fail-Schwellen für normale Maschinenlast.

### Medien und übrige Dateien — MD-13

**M11-Nachweis:** `tests/multidocumentmediatests.h/.cpp` enthält 25 bestandene
Qt-Testprüfungen ohne Skips mit Qt 5.15.13/Fusion/offscreen:

- B01/U04: tatsächliche Pixel von Einzelbild und eingebettetem Bild nach
  Ersetzen, Datei-Undo und Redo; erhaltene Objekt-ID/Pfad und Bildwidget-Historie.
  Metadatenanzeige bei Umbenennen, erhaltene Scrollposition bei Objektwechsel
  und Freigabe verworfener Redo-Widgets.
- B02: unbekannte, abgeschnittene, zu große und ungültige Bilddaten in beiden
  Ansichten. Gemeinsame PNG-/SVG-Prüfung einschließlich lokaler Fragmente,
  Rasterdaten, externer Verweise, CSS/DTD, verschachtelter SVGs und SVGZ.
  Kleine injizierte Pixelbudgets prüfen die Grenzen ohne große Allokationen;
  ein Fehler erhält den bisherigen Decoder-Ausgabewert.
- B02: fehlerhafter Bildersatz bleibt in der Dateiansicht ausgewählt und
  verständlich gemeldet. Der Gesamt-View behält sein letztes gutes Dokument.
  Speichern/Laden und Export erhalten auch defekte Bildbytes exakt; Undo
  repariert beide Anzeigen und stellt den zutreffenden Dirty-Status her.
- B03/A01: Audio und unbekannte Binärtypen mit Nullbytes, ungültigem UTF-8 und
  allen Bytewerten. Öffnen führt in die Dateiansicht ohne Textziel, Player oder
  Ausführung. Umbenennen/Ersetzen/Löschen/Undo, ZIP-Roundtrip, erneutes UI-Öffnen
  und Export bleiben bytegleich. Reines Betrachten ändert weder Revision noch ZIP.

`build/toylisp-multidocument-image-screenshot.png` wurde erzeugt und gesichtet.
Die bisherigen M06-, M08- und M10-Regressionen laufen weiter. Gesamtes CTest:
19/19 bestanden; separate Qt-freie Sanskrit-Suite: 1/1. Native Desktop- und
Windows-Abnahme werden nicht behauptet. Details: [Medienvertrag](media.md).

| ID | Prüffall |
| --- | --- |
| B01 | Bild aus der Dateiansicht und als eingebettete Ressource anzeigen. Ersetzen und Datei-Undo aktualisieren beide Darstellungen. |
| B02 | Defekte oder nicht darstellbare Bilddaten verständlich melden; der gespeicherte Objektinhalt bleibt erhalten und exportierbar. |
| B03 | Audio und unbekannte Typen verwalten/exportieren, ohne Abspielen oder neue Multimedia-Pflichtabhängigkeit. Binärinhalte bleiben bytegleich. |

### Navigation — MD-12

**M12-Nachweis:** `tests/multidocumentnavigationtests.h/.cpp` enthält 27 bestandene
Qt-Testprüfungen ohne Skips mit Qt 5.15.13/Fusion/offscreen:

- N01/G05: tatsächlicher Mausklick auf einen Textlink, aufbereitete Ansicht,
  separate Quelltextbearbeitung, Wiederverwendung der Hauptansicht und
  unveränderte Hauptmarkierung. Bilder öffnen ihren Betrachter, Audio/Binär/CSS
  die richtige Dateizeile. Haupttoolbar- und lokale Menü-Actions bleiben getrennt
  von Datei-Undo; das Menü ist im schmalen Toolbarüberlauf erreichbar.
- N02: unabhängige Archive mit gleichnamigen internen Pfaden, Vorwärtszweig nach
  Zurück, Auswahl/Zoom/Leseposition und Bildscroll; einfache Texttabs deaktivieren
  beide Actions. Refresh/Subeditor-/Dateiansichtswechsel behalten den Verlauf,
  gecachte Ziele erzeugen ohne Inhaltsänderung keine neuen Builds.
- N03/E04: HTTP/HTTPS/mailto gehen nur beim Klick an gezählte Fake-Öffner.
  Öffnungsfehler erhalten die Ansicht; unbekannte/fremde URLs werden abgewiesen.
  Gezählte Arithmetik-/Makro-/Sanskrit-Fakes bleiben bei null Aufrufen; Quellen,
  Archivbytes, Revision, Datei-Historie und sauberer Speicherstatus bleiben gleich.
- N04: Anker aus Includes bleiben im komponierten Dokument erreichbar; andere
  Ziele werden relativ zum Include-Ursprung aufgelöst. Unicode, Leerraum,
  Prozentzeichen, Hash/Fragezeichen und einmalige Fragment-Decodierung bleiben
  erhalten. Home verwendet die aktuelle Hauptmarkierung; alte Ziele bleiben
  ohne Änderung dieser Markierung über den Verlauf erreichbar.
- N05: gelöschte/umbenannte/andersartige Verlaufsziele ändern weder die aktuelle
  Seite noch den Verlaufsindex. Datei-Undo macht den Schritt wieder erreichbar.
  Stale Links dürfen einen neu importierten gleichen Pfad nicht retargeten.
  Fehlende Anker, defekte Bilder und fehlschlagende Zielkomposition bleiben
  transaktional. Erfolgreiches Laden leert Cache/Verlauf ohne Zwischen-Builds;
  fehlgeschlagenes Laden erhält sie.

Die Suite erzeugt und prüft Screenshots der echten Anwendung bei breitem und
schmalem Fenster. Externe Browserstarts und native Desktop-/Windows-Prüfung sind
nicht enthalten. Der separate Qt-freie Sanskrit-Test bleibt Bestandteil der
Regression. Details: [Navigationsvertrag](navigation.md).

| ID | Prüffall |
| --- | --- |
| N01 | Anker, anderes Text-/HTML-Objekt, Bild und Audio-/sonstiges Dateiziel erreichen die vereinbarten Ansichten. Objekt bearbeiten ist gesondert erreichbar; Hauptdokumentauswahl bleibt unverändert. |
| N02 | Zurück/Vorwärts erhält Ziel-/Scrollzustände und bleibt je MultiDocument getrennt. Neuer Link nach Zurück verwirft den Vorwärtszweig; Subeditorwechsel und Refresh erzeugen keine Einträge. |
| N03 | Externe Webseiten werden an den injizierten Browser-Öffnungsdienst übergeben. Rendering allein öffnet keine Webseite und führt keine externen Aufrufe aus. |
| N04 | Interne Links aus eingebundenen Dokumenten mit Unterpfad, Unicode und Fragment springen zum richtigen Ziel. Zum Hauptdokument verwendet die aktuelle Markierung statt des letzten Linkziels. |
| N05 | Zwischenzeitlich gelöschtes/umbenanntes Verlaufsziel verursacht eine verständliche Meldung, keinen Crash und keine fremde Ansicht. Reparatur/Undo macht das Ziel wieder erreichbar. |

### Lokaler Darstellungsstand — MD-15

| ID | Prüffall |
| --- | --- |
| S01 | Nach Save/Close/Reopen aktives Objekt/View, Auswahl, Cursor, Scroll, Zoom und Wrap wiederherstellen. Mehrere Archive und gleiche interne Namen bleiben getrennt. |
| S02 | Nur scrollen/zoomen/navigieren und schließen: Archiv-Hash unverändert, kein Dirty-Status und keine Speicheraufforderung allein deswegen. |
| S03 | Nach Discard, entfernten Objekten oder veralteten/defekten lokalen Daten brauchbare Rückfallansicht und gültige Positionen. Ungespeicherter Inhalt wird nicht aus dem Anzeigezustand rekonstruiert. |
| S04 | Speichern unter und späteres Öffnen verwenden eine nachvollziehbare lokale Zuordnung. Undo/Redo und Interpreter-/Jobzustände beginnen nach erneutem Öffnen frisch; einfache Texttabs behalten ihre bisherigen Defaults. |

**M13-Nachweis:** `tests/multidocumentdisplaytests.h/.cpp` enthält 36 bestandene
Prüfungen ohne Skips. S01 wird für Editor mit/ohne Wrap, Gesamt-/Inhaltsview,
Bild und Dateiansicht sowie einen verborgenen CSS-Editor und Anwendungsschluss
geprüft. S02 vergleicht die Archivbytes und prüft Cleanstand, leere Historien und
ausbleibende Jobs/externe Aufrufe. S03 deckt Discard bei Inhalt/neuem Objekt/
Umbenennen, entfernte/andersartige Ziele, geänderte Hauptmarkierung, verkürzten
Text, gescheiterten View-Build und beschädigte/überlange lokale Profile ab.
S04 prüft identische UUIDs an verschiedenen Pfaden, kanonische Pfade, Save As
mit Erfolg/Abbruch/Fehler, frischen Verlauf und normale Texttab-Defaults.
G02–G03 werden durch echte Schließ-Actions und Save/Discard/Cancel-Dialoge
einschließlich späterem Cancel beim Anwendungsschluss ergänzt.
Weitere Fälle prüfen Cursor/Zoom/Wrap/Scroll/Seitenwechsel vor der verzögerten
Layoutkorrektur sowie einen lokalen Settings-Schreibfehler nach erfolgreichem
Archivsave. Alle UI-Suiten leiten sowohl NativeFormat als auch IniFormat auf
temporäre Settings-Pfade um. Der [Vertrag](display-state.md) nennt die Grenzen
der Wiederherstellung bei geändertem Inhalt oder Layout.

### Zusammenhängende Abnahme — MD-01 bis MD-16

| ID | Prüffall |
| --- | --- |
| X01 | Neuen Bestand erzeugen; Texte, HTML, CSS, Bild, Audio importieren; Konflikt behandeln; Hauptdokument wählen; Include/Verse anzeigen; bearbeiten, ersetzen, löschen und Datei-Undo nutzen; Links besuchen; speichern, schließen und wieder öffnen. Inhalte und letzter verfügbarer Darstellungsstand stimmen. |
| X02 | Während dieser Abläufe parallele einfache Texttabs mit vorhandenen Makros/Evaluatoren verwenden. Anschließend vollständige bisherige Suite und Qt-freie Sanskrit-Suite ausführen. |

**M14-Nachweis:** `toylisp_multidocument_acceptance_tests` hat beide vollständigen
Szenarien bestanden, einmal mit Text- und einmal mit HTML-Hauptdokument. Vier
Qt-Testprüfungen einschließlich Setup/Abbau sind ohne Skips erfolgreich, sowohl
Offscreen als auch zusätzlich auf X11. X01 verwendet die normalen Datei-/
Navigations-Actions und Widgetdialoge, prüft Includes/Verse/CSS/Bilder und die
Reparatur nach fehlender Ressource, sämtliche gespeicherten Objektbytes sowie
die aktive Inhaltsansicht und den verborgenen CSS-Editor nach Reopen. X02 verwendet
einen parallelen einfachen Tab, die gemeinsame Arithmetik-Umgebung und einen
tatsächlichen Python-Worker mit einem paketfreien lokalen Auswahl-/Blockmakro.
Die vollständigen 22 CTest-Suiten und die separate Qt-freie Suite (1/1) bestehen.
Zwei Beispielarchive, die unabhängige ZIP-Prüfung, gesichtete Screenshots und der
genaue manuelle Desktopstand sind im [Abnahmeprotokoll](acceptance.md) dokumentiert.

## 3. Fixtures

Ort: `tests/fixtures/multidocument/`. Seit M02 sind dort der unabhängige
ZIP-Interop-Helfer und seine Herkunfts-/Zweckangaben vorhanden. Archivdaten werden
in temporären Verzeichnissen erzeugt, einschließlich gültiger, fehlender,
beschädigter und zukünftiger Manifeste sowie Größen-/Pfadgrenzfällen.
Die Inhaltsfixtures sind in den jeweiligen Qt-Testquellen als kleine generierte
Fälle und seit M09/M14 zusätzlich als versionierte Dateien vorhanden:

- Kleine gemischte Textdatei mit Prosa, Devanagari, zwei Verszeilen,
  explizitem Markdown, literalen Tags und einem vorhandenen Auswertungsblock.
- HTML-Hauptdokument mit Block-/Inline-Tags, Klassen, Anker und Links.
- Haupt-/Hilfsdateien in Unterordnern mit unterschiedlichen relativen Basen,
  wiederverwendetem Include und separaten Zyklus-/Fehlerfällen.
- Kurze MW-/PWG-Verse-Ergebnisse aus vorhandenen Offline-Daten; keine neuen
  Providerkontakte zur Fixture-Erzeugung.
- Zwei kleine Bilder mit deutlich unterschiedlichem Inhalt, Audio-/Binärbytes
  und CSS mit klar prüfbaren Formateigenschaften.

Die beiden privaten Anschauungsdateien aus der Spezifikation sind keine
Testabhängigkeiten. Falls eine manuelle Sichtprüfung mit ihnen erfolgt, werden
sie nur gelesen oder als Kopien in einen temporären Bestand importiert.
Fixtures brauchen Herkunfts-/Zweckangaben in ihrer eigenen README.md.

## 4. Vorhandene Build- und Testkommandos

Diese Kommandos existieren bereits. M01–M14 haben ihre Testtargets in CTest registriert.
Vor einer frischen
Konfiguration QuaZip nach [dependencies.md](dependencies.md) bereitstellen.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
cmake -S src/sanskrit -B build/sanskrit-core -DBUILD_TESTING=ON
cmake --build build/sanskrit-core
ctest --test-dir build/sanskrit-core --output-on-failure
git diff --check
```

Der Qt-Pfad ist Workstation-Setup, keine portable Projektabhängigkeit.
CTest setzt für UI-Tests das Offscreen-Backend. Falls die Sandbox lokale
TCP-Server oder atomare Saves/Settings blockiert, wird der betroffene Lauf
außerhalb der Sandbox wiederholt; die Produktsemantik wird nicht abgeschwächt.
Live-Providerproben gehören nicht zur Abnahme dieser Erweiterung.

## 5. Manuelle Desktop-Abnahme

- Einfache und MultiDocument-Tabs, Save/Discard/Cancel und native Dateidialoge.
- Lokale Actions bei breitem und schmalem Fenster; Überlauf, Tooltips, Icons und
  klarer Unterschied zwischen Datei-Undo und Navigation.
- Keine Datei-Undo-Shortcuts; Text-Undo und alle bisherigen Editoraktionen.
- Gesamtansicht mit Prosa, Devanagari, lines, Markdown, Bildern und Verse-Tabelle;
  Schrift, Abstände und Umbruch bei mehreren Fensterbreiten.
- Fehlerzustand mit letzter guter Darstellung und nachvollziehbarer Output-Meldung.
- Interne Text-/Bild-/Dateilinks sowie externer Browserstart nach bewusstem Klick.
- Close/Reopen mit tatsächlichen Scrollpositionen, Zoom und ausgewähltem Subeditor.
- Screenshots für die UI-Änderungen sichern. Pixelvergleiche ersetzen keine
  Inhalts-/Zustandstests; Windows erst nach tatsächlichem Windows-Build behaupten.

## 6. Nachweis je Etappe

Spätere Implementierungsänderungen nennen die abgearbeiteten Fall-IDs, konkret
ausgeführte Kommandos und Ergebnisse sowie nicht verfügbare manuelle Prüfungen.
Die Abschlüsse von M01–M14 sind im [Umsetzungsplan](implementation-plan.md)
protokolliert. Das [Abnahmeprotokoll](acceptance.md) trennt automatisierte
Nachweise, Sichtprüfungen, Benutzerbestätigungen und noch offene Desktoppunkte.
