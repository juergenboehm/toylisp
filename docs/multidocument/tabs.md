# Dokumenttabs: Vertrag zwischen Hauptfenster und Tab

Stand: 29. November 2026. M04 ist implementiert. Die bisherigen einfachen
Texteditoren verwenden den Vertrag bereits. Der MultiDocumentEditor samt
Bedienelementen folgt ab M05; zusammengesetzte Tabs sind bislang Testfixtures.

## Adapter und Eigentum

`src/ui/documenttab.h/.cpp` definiert einen QObject-Adapter für genau ein
äußeres Tab-Widget. Der Adapter ist ein Kind dieses Widgets.
`MainWindow::addDocumentTab` registriert beide und übernimmt das Widget in
seinen QTabWidget. Das Hauptfenster führt die Zuordnung explizit mit QPointer
auf den Adapter. Es setzt nicht voraus, dass das Widget selbst ein Editor ist.

`TextDocumentTab` adaptiert den bestehenden Editor ohne zusätzliches
Wrapper-Widget. Sein äußeres Tab-Widget bleibt derselbe Editor. Textdokument,
EvaluatorRegistry, Makrodienst, Undo, Zoom und Umbruch werden nicht neu angelegt.
Die spätere Anbindung an die M03-Objektsitzungen bleibt M06 vorbehalten.

Beim Fensterabbau werden zunächst alle Jobs abgebrochen, dann ausgehende
Benachrichtigungen an das Hauptfenster getrennt und die zentralen Widgets
zerstört. Registry, Dienste und Verwaltungsdaten sind dabei noch gültig.
Adapter dürfen ihre äußeren Widgets nicht zusätzlich selbst löschen.

## Vertrag

| Methode | Bedeutung |
| --- | --- |
| `widget()` | Zugeordnetes äußeres Widget, unabhängig vom sichtbaren Inhalt. |
| `documentPath()`, `displayName()` | Pfad und Anzeigename des ganzen äußeren Dokuments. |
| `isModified()` | Gemeinsamer Speicherstatus des äußeren Dokuments. |
| `load`, `save` | Datei-I/O des gesamten Dokuments; Pfad/Cleanstand erst nach Erfolg ändern. |
| `saveDialogTitle()`, `fileDialogFilter()` | Zum Dokumenttyp passende Speicherabfrage. |
| `activeEditor()` | Tatsächlich aktiver Texteditor oder nullptr bei reiner Anzeige/Dateiansicht. |
| `textEditors()` | Alle lebenden zugehörigen Editoren genau einmal, einschließlich verborgener. |
| `activeEvaluationCount()`, `activeMacroCount()` | Über alle zugehörigen Editoren aggregierte Aktivität. |
| `cancelPendingWork()`, `cancelMacros()` | Abbruch im gesamten Tab, einschließlich verborgener Editoren. |

Bei einem einfachen Texttab leitet TextDocumentTab Datei-I/O und Speicherstatus
an den bisherigen Editor weiter. Nach Erfolg meldet er auch einen Pfadwechsel
bei zuvor schon sauberem Text. Ein späterer MultiDocument-Adapter muss dafür
die [Sitzung](sessions.md) verwenden; den Speicherstatus nur vom gerade
sichtbaren Subeditor abzuleiten wäre falsch.

Konkrete Adapter melden Zustandswechsel über folgende Signale:

- `documentStateChanged`: Titel, Dirty-Markierung oder Pfad erneut abfragen.
- `activeEditorChanged`: sichtbares Bearbeitungsziel erneut abfragen.
- `textActionsChanged`: etwa nach einer Auswahländerung Textaktionen prüfen.
- `activityChanged`: Makro-/Evaluierungszähler und Run Macro aktualisieren.
- `diagnostic`: Meldung mit dem Namen des richtigen äußeren Tabs ausgeben.

`observeEditor` verbindet Diagnose-, Aktivitäts- und Auswahlmeldungen eines
Editors einmalig. Es ist auch für später hinzugefügte Editoren aufzurufen.
Dokumentspezifische Zustandsmeldungen bleiben Sache des konkreten Adapters.
Die Methoden und Widget-/Editorzugriffe gehören in denselben UI-Thread.

## Routing und Dialoge

Globale Dateiaktionen bedienen den aktuellen Dokumenttab. Speichern bleibt
auch dann verfügbar, wenn dieser gerade keine bearbeitbare Textansicht zeigt.
Textaktionen lösen ihren Empfänger über `activeEditor()` auf. Ohne aktiven
Texteditor sind sie deaktiviert und verwenden keine verborgene Auswahl.
Schreibaktionen sind bei schreibgeschütztem Text deaktiviert; Suchen bleibt
möglich, während die Ersetzungsbuttons gesperrt sind.

Die bestehenden Makro-/Evaluatorinstanzen bleiben anwendungsweit. Der Adapter
startet keinen weiteren Worker. Statuszähler, Interpreterwechsel, expliziter
Makro-Neustart, Escape und Anwendungsschluss laufen über alle betroffenen
Tab-Editoren. Sichtbarkeit bestimmt deren Lebensdauer oder Aktivität nicht.

Vor einer Schließfrage oder einem Speichern-Dateinamen-Dialog werden die Jobs
des betroffenen Tabs abgebrochen. Beim Anwendungsschluss geschieht dies für
alle Tabs; der gemeinsame Makro-Worker wird vor der ersten Nachfrage gestoppt.
Cancel erhält Widgets und Bearbeitungen, startet aber abgebrochene Jobs nicht neu.
Fehlgeschlagenes Speichern verhindert das Schließen.

Modale Dateioperationen halten ihren ursprünglichen Empfänger als QPointer.
Ein Wechsel des aktiven Tabs während der Abfrage lenkt das Speichern nicht um.
Nach einer Schließfrage wird das Widget erneut im Tabcontainer gesucht.
Der Anwendungsschluss hält die zu prüfenden Dokumentidentitäten fest, damit
Verschieben während einer Nachfrage kein Dokument überspringt oder doppelt prüft.

Die Öffnen-Action prüft vorhandene kanonische **äußere** Dateipfade über den
Vertrag und wählt ein bereits geöffnetes Dokument wieder aus. Neue Dateien
werden in M04 weiterhin ausschließlich als einfache Texttabs geöffnet.
Archiv-Erkennung und MultiDocument-Shell folgen in M05.

## Nachweise und nächste Schritte

`toylisp_document_tab_tests` prüft echte Editor-Widgets und einen generischen
zusammengesetzten Testtab mit mehreren Editoren und einer Anzeige ohne Editor.
Er ist keine ausgelieferte MultiDocument-Oberfläche. Geprüft werden globale
Datei-/Textaktionen, Dialogentscheidungen, Pfad-/Titelzuordnung, verschobene Tabs,
verborgene Evaluationen sowie echte Python-Makros beim Neustart/Interpreterwechsel.
Die bisherigen Editor-, Datei-, Wrap-/Zoom-, Block- und Makrotests laufen weiter.

Details und verbleibende UI-Anteile stehen im [Testplan](test-plan.md) und
[Umsetzungsplan](implementation-plan.md). MultiDocument-Dateiaktionen und
Job-Token werden in M05/M06 mit der Oberfläche verbunden. Back-/Forward-Actions
bleiben ihrer Navigationsetappe vorbehalten.
