# Dokumenttabs: Vertrag zwischen Hauptfenster und Tab

Stand: 29. November 2026. M04 ist implementiert. Die bisherigen einfachen
Texteditoren verwenden den Vertrag bereits. Seit M05 adaptiert MultiDocumentTab
auch die [MultiDocument-Shell](shell.md). Die zusammengesetzten M04-Hosts bleiben
Testfixtures für den allgemeinen Vertrag.

## Adapter und Eigentum

`src/ui/documenttab.h/.cpp` definiert einen QObject-Adapter für genau ein
äußeres Tab-Widget. Der Adapter ist ein Kind dieses Widgets.
`MainWindow::addDocumentTab` registriert beide und übernimmt das Widget in
seinen QTabWidget. Das Hauptfenster führt die Zuordnung explizit mit QPointer
auf den Adapter. Es setzt nicht voraus, dass das Widget selbst ein Editor ist.

`TextDocumentTab` adaptiert den bestehenden Editor ohne zusätzliches
Wrapper-Widget. Sein äußeres Tab-Widget bleibt derselbe Editor. Textdokument,
EvaluatorRegistry, Makrodienst, Undo, Zoom und Umbruch werden nicht neu angelegt.
M06 bindet dieselbe Editor-Klasse direkt an die M03-Objektsitzungen.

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
| `saveDisplayState()` | Seit M13 lokaler Anzeigespeicherhook nach akzeptiertem Schließen; Standard ist eine leere Operation. |
| `saveDialogTitle()`, `fileDialogFilter()`, `defaultSuffix()` | Zum Dokumenttyp passende Speicherabfrage; die Standardendung kam mit M05 hinzu. |
| `activeEditor()` | Tatsächlich aktiver Texteditor oder nullptr bei reiner Anzeige/Dateiansicht. |
| `textEditors()` | Alle lebenden zugehörigen Editoren genau einmal, einschließlich verborgener. |
| `canNavigateBack()`, `canNavigateForward()` | Verfügbarkeit der Navigation; Standard für einfache Texttabs ist false. |
| `navigateBack()`, `navigateForward()` | Navigation im aktiven MultiDocument; Standard ist eine leere Operation. |
| `activeEvaluationCount()`, `activeMacroCount()` | Über alle zugehörigen Editoren aggregierte Aktivität. |
| `cancelPendingWork()`, `cancelMacros()` | Abbruch im gesamten Tab, einschließlich verborgener Editoren. |

Bei einem einfachen Texttab leitet TextDocumentTab Datei-I/O und Speicherstatus
an den bisherigen Editor weiter. Nach Erfolg meldet er auch einen Pfadwechsel
bei zuvor schon sauberem Text. Der MultiDocument-Adapter verwendet dafür
die [Sitzung](sessions.md); den Speicherstatus nur vom gerade
sichtbaren Subeditor abzuleiten wäre falsch.

Konkrete Adapter melden Zustandswechsel über folgende Signale:

- `documentStateChanged`: Titel, Dirty-Markierung oder Pfad erneut abfragen.
- `activeEditorChanged`: sichtbares Bearbeitungsziel erneut abfragen.
- `textActionsChanged`: etwa nach einer Auswahländerung Textaktionen prüfen.
- `activityChanged`: Makro-/Evaluierungszähler und Run Macro aktualisieren.
- `diagnostic`: Meldung mit dem Namen des richtigen äußeren Tabs ausgeben.
- `navigationChanged`: Verfügbarkeit der globalen Back-/Forward-Actions erneut prüfen.

`observeEditor` verbindet Diagnose-, Aktivitäts- und Auswahlmeldungen eines
Editors einmalig. Es ist auch für später hinzugefügte Editoren aufzurufen.
Dokumentspezifische Zustandsmeldungen bleiben Sache des konkreten Adapters.
M06 verwendet den überschreibbaren Hook editorDiagnostic, um Meldungen eines
MultiDocument-Subeditors mit dessen aktuellem internen Dateipfad zu ergänzen.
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

M13 speichert den lokalen Darstellungsstand nach einer akzeptierten Tab-Schließfrage.
Beim Anwendungsschluss erfolgen diese Hooks erst, wenn alle Schließfragen
akzeptiert sind. Ein späteres Cancel speichert also nicht bereits die Anzeige
früher geprüfter Tabs. Ein ausdrücklicher erfolgreicher Save speichert seinen
eigenen Stand weiterhin sofort. MultiDocumentTab leitet den Hook an den Metaeditor;
einfache Texttabs behalten ihre bisherigen nicht persistierten Zoom-/Wrap-Defaults.
Destruktoren speichern nichts. Details stehen im [Wiederherstellungsvertrag](display-state.md).

Modale Dateioperationen halten ihren ursprünglichen Empfänger als QPointer.
Ein Wechsel des aktiven Tabs während der Abfrage lenkt das Speichern nicht um.
Nach einer Schließfrage wird das Widget erneut im Tabcontainer gesucht.
Der Anwendungsschluss hält die zu prüfenden Dokumentidentitäten fest, damit
Verschieben während einer Nachfrage kein Dokument überspringt oder doppelt prüft.

Die Öffnen-Action prüft vorhandene kanonische **äußere** Dateipfade über den
Vertrag und wählt ein bereits geöffnetes Dokument wieder aus. Neue Dateien
wurden in M04 ausschließlich als einfache Texttabs geöffnet. M05 ergänzt die
Archiv-Erkennung und lädt einen Kandidaten vor der Veröffentlichung als neuen Tab.

## Nachweise und nächste Schritte

`toylisp_document_tab_tests` prüft echte Editor-Widgets und einen generischen
zusammengesetzten Testtab mit mehreren Editoren und einer Anzeige ohne Editor.
Er ist keine ausgelieferte MultiDocument-Oberfläche. Geprüft werden globale
Datei-/Textaktionen, Dialogentscheidungen, Pfad-/Titelzuordnung, verschobene Tabs,
verborgene Evaluationen sowie echte Python-Makros beim Neustart/Interpreterwechsel.
Die bisherigen Editor-, Datei-, Wrap-/Zoom-, Block- und Makrotests laufen weiter.

Details und verbleibende UI-Anteile stehen im [Testplan](test-plan.md) und
[Umsetzungsplan](implementation-plan.md). MultiDocument-Dateiaktionen und
Job-Token sind seit M06 mit den Subeditoren verbunden. Die eigene
toylisp_multidocument_editor_tests-Suite prüft die realen Widgets und Dienste.
Back-/Forward-Actions sind seit M12 implementiert. Die M13-Suite
toylisp_multidocument_display_tests prüft die lokale Wiederherstellung und ihre
Schließ-/Abbruchregeln mit realen Dokumenttabs.

## Factory-Anbindung seit 2.4

Der allgemeine MultiDocumentEditor liefert QPlainTextEdit und SourceEditorAdapter,
auch im neutralen Betrieb ohne Registry. Sein editorCreated-Signal meldet den
Adapter. MultiDocumentTab ist weiterhin der ToyLisp-Tabadapter: Er erschließt aus
ToyLispEditorAdapter den konkreten Editor und beobachtet ihn über den bestehenden
DocumentTab-Vertrag. Deshalb bleiben die oben beschriebenen Haupttoolbar-,
Aktivitäts- und Abbruchregeln für einfache Tabs und alle ToyLisp-Subeditoren gültig.
Factory-/Dokumentbesitz und die neutrale Betriebsart stehen in
[editor-factories.md](editor-factories.md). Die vollständige Widget-Auslagerung
folgt in 2.5.
