# MultiDocument: Sitzungen und Dateiaktionen

Stand: 29. November 2026. Mit M03 implementiert. Dieser Vertrag beschreibt die
widget-unabhängige Sitzungsschicht. M04 ergänzt den [Tabvertrag](tabs.md),
M05 die [sichtbare Shell](shell.md). M06 ergänzt vollständige Dateiverwaltung,
gebundene Editor-Widgets und Bildansicht.

## Schichten und autoritativer Inhalt

- `toylisp_multidocument`: QtCore-Wertmodell, Manifest, Pfade und Budgets.
- `toylisp_multidocument_archive`: QtCore/QuaZip-Adapter für atomare Archive.
- `toylisp_multidocument_sessions`: zusätzliche QtGui-Schicht mit
  `MultiDocumentSession`, `ObjectSession` und QTextDocument; keine Widgets.

Die MultiDocumentSession verwaltet Objektmetadaten und je Inhaltsversion eine
geteilte ObjectSession. `manifest()` beschreibt den aktuellen Strukturstand;
`objectSession(id)` liefert ausschließlich eine derzeit vorhandene
Inhaltsversion. `snapshot()` erzeugt daraus ein vollständiges, validiertes
MultiDocument für Archiv, Export oder spätere Komposition. Es gibt keine zweite
veraltete Bytekopie, die einen geöffneten Text beim Speichern überschreibt.

Eine ObjectSession erzeugt ihr QTextDocument erst bei `textDocument(error)`.
Text, HTML und CSS werden sämtlich als **Quelltext** mit `setPlainText`
initialisiert. Danach wird dieses Dokument wiederverwendet. Weder Öffnen noch
Snapshot oder Datei-Undo interpretiert HTML, führt Makros aus oder startet einen
Evaluator. Binär-, Bild- und Audioobjekte bleiben Bytebestände.

`data()` serialisiert den aktuellen Text und hält einen bis zur nächsten
Textänderung gültigen Cache. Für einen unabhängigen Snapshot müssen die Bytes
kopiert werden; QByteArray übernimmt dabei zunächst implizite Datenteilung.
Originalbytes bleiben bei unverändertem normalisiertem Text bytegenau erhalten,
auch nach Text-Undo. Das gilt für CRLF, gemischte Zeilenenden, UTF-8-BOM und von
QTextDocument normalisierte Zeichen. Nach tatsächlicher Bearbeitung gilt wie im
bisherigen Editor: UTF-8, LF intern und CRLF-Ausgabe, wenn der Ursprung CRLF
enthielt. Ein vollständig auf den Ausgangstext zurückgeführter Text liefert
wieder dessen Originalbytes.

Ungültiges oder unvollständiges UTF-8 bleibt ohne Datenverlust verwaltbar und
exportierbar; das Öffnen als Text liefert einen Fehler. Die Archivschicht muss
solche Bytes deshalb nicht beim Laden verwerfen.

## Dateiaktionen und Konflikte

| API | Verhalten |
| --- | --- |
| `createObject` | Leeres Text-, HTML- oder CSS-Objekt mit neuer UUID anlegen. |
| `importObjects` | Vorbereitete Bytes, Typen und interne Zielpfade als einen Batch übernehmen. |
| `importFiles` | Externe Dateien begrenzt lesen und als unabhängige Kopien mit explizitem Typ/Zielpfad übernehmen. |
| `renameObject` | Pfad ändern, Identität und Inhaltsversion erhalten; keine Quellverweise umschreiben. |
| `removeObject` | Objekt entfernen; gegebenenfalls Hauptdokument-/CSS-Auswahl leeren. |
| `replaceObject` | Inhalt/Typ durch eine neue Inhaltsversion ersetzen, UUID und Pfad erhalten. |
| `setMainObjectId`, `setStyleSheetObjectId` | Auswahl reversibel ändern; Typ-/Existenzregeln weiter prüfen. |

Ein ConflictResolver erhält den anstehenden Import beziehungsweise Zielnamen
und die Metadaten des bestehenden Objekts. Er liefert `Cancel`, `Rename` mit
neuem internen Pfad oder `Replace`. Ohne Resolver ist ein Konflikt ein erklärter
Fehler. Ungültige Namen und wiederholte Auflösungszyklen werden zurückgewiesen.
Datei-/Verzeichnispräfixkonflikte werden nicht durch implizites Löschen ganzer
Teilbäume aufgelöst.

Beim Import-Ersetzen bleibt die UUID des vorhandenen Zielobjekts erhalten.
Beim Umbenennen mit Ersetzen bleibt dagegen die UUID des verschobenen Objekts
erhalten; das verdrängte Zielobjekt wird entfernt. Undo stellt jeweils beide
vorherigen Inhalte und Auswahlen wieder her. Wird durch einen Typwechsel eine
Auswahl unzulässig, wird sie geleert und durch Undo wiederherstellbar.

Alle Quellen und Entscheidungen eines Importbatches werden vor der
Veröffentlichung geprüft. Ein später Fehler oder Abbruch verwirft auch schon
vorbereitete Ersetzungen. Ein erfolgreicher Batch bildet genau einen
Dateiaktionsschritt. Fehler lassen Ergebnis-IDs, Bestand, laufende
Inhaltsversionen und Historien unverändert.

## Zwei unabhängige Historien

Die Datei-Historie hält Vorher-/Nachher-Metadaten und Referenzen auf die
zugehörigen ObjectSessions. Sie kopiert keinen Text über die aktuelle
QTextDocument-Historie. Deshalb gilt:

- Undo von Löschen oder Ersetzen stellt die passende Inhaltsversion mit
  bearbeitetem Text und ihrer eigenen Text-Undo-/Redo-Historie wieder her.
- Undo einer neuen/importierten Datei entfernt sie vorübergehend. Redo bringt
  die inzwischen bearbeitete Version zurück.
- Umbenennen erhält dieselbe ObjectSession und dasselbe QTextDocument.
- Ein neuer Dateiaktionsschritt verwirft nur den Datei-Redo-Zweig. Textänderungen,
  Speichern und wirkungslose Dateiaktionen verwerfen ihn nicht.
- Textbearbeitung erzeugt keine Dateiaktionsschritte.

`canUndoFileAction`/`canRedoFileAction` und die zugehörigen Schritttexte sind
für die späteren lokalen Buttons vorgesehen. M03 erzeugt keine QActions oder
Tastaturbindungen. Die Historien sind nicht Teil des ZIP-Formats.

Strukturschritte und deren Undo/Redo prüfen den resultierenden Bestand gegen die
Format-/Bytebudgets. Wenn zwischenzeitliche Textänderungen einen wiederherzustellenden
Bestand über das Budget bringen, scheitert die Dateiaktion mit Fehler und behält
ihren bisherigen Historienstand. Textänderungen selbst werden nicht still gekürzt.

## Auftragssicherheit und Lebensdauer

Entfernen, Ersetzen, Undo einer Anlage oder Austausch beim Laden deaktivieren die
betroffene Inhaltsversion. Dabei erhöht sich deren `generation()` und
`invalidated()` wird synchron emittiert. Die spätere Editor-Anbindung muss daran
die bestehende Job-Cancellation anschließen. Umbenennen eines erhaltenen Objekts
deaktiviert es nicht.

Ein Auftrag muss **Inhaltsinstanz und Generation** festhalten, beispielsweise
als weak_ptr auf die ObjectSession und ihren Generationstoken. Eine UUID mit
Generation allein genügt nicht, da Ersetzen eine neue Inhaltsinstanz unter
derselben UUID anlegt. Vor einer Übernahme ist am ursprünglich erfassten Objekt
`acceptsResult(token)` zu prüfen. Nach Deaktivierung bleibt ein alter Token auch
bei Datei-Undo ungültig. Diese Prüfung ersetzt nicht die bestehende
Bereichs-/Textvalidierung des Editors.

Die Sitzung hält derzeitige Objekte, die Datei-Historie zusätzlich die für
Undo/Redo benötigten Versionen. Externe Besitzer dürfen ObjectSessions ebenfalls
halten. Nach Verwerfen des letzten Besitzers werden Sitzung und Textdokument
freigegeben. Das Schließen der Gesamtsitzung invalidiert alle aktiven Versionen.
Inaktive Versionen werden von der UI schreibgeschützt und ihre Jobs abgebrochen.

Die APIs und QTextDocument-Zugriffe gehören in denselben Thread. Während einer
Dateiaktion, Konfliktentscheidung oder Archivoperation werden verschachtelte
Sitzungsmutationen erklärt zurückgewiesen. Anzeigezustände und Editor-Widgets
gehören der UI-Schicht; sie dürfen das Sitzungsdokument
beim Umschalten nicht mit `setPlainText` neu initialisieren oder dessen
Lebensdauer übernehmen. M06 setzt beim ersten Anbinden das öffentliche
QPlainTextDocumentLayout, ohne Text oder Undo neu anzulegen.

Die QtGui-Sitzungsbibliothek bleibt ohne QtWidgets-Abhängigkeit.
ObjectSession zerstört optionale QObject-Anhänge vor seinem QTextDocument.
Der UI-Anhang ObjectView besitzt das Editor-/Medienwidget und hält nur eine
schwache Referenz auf die Inkarnation. Datei-Historien halten damit auch den
Bearbeitungszustand, ohne einen Besitzzyklus zu erzeugen. Verwerfen des letzten
Historienbesitzers gibt Widget und Dokument frei. Das Meta-Widget entfernt seine
Anhänge beim Schließen ausdrücklich vor dem Abbau der eigenen Sitzungsdaten.

## Speicherstatus und Archivoperationen

Neue Sitzungen sind zunächst ungespeichert. Erfolgreiches Laden setzt einen
sauberen Vergleichsstand und leert die alten Historien; fehlgeschlagenes Laden
erhält Pfad, Bestand, Sitzungen und Historien.

`save(path, store, ...)` erfasst einen vollständigen Snapshot. Erst nach
erfolgreichem atomarem Commit werden Archivpfad und Vergleichsstand aktualisiert.
Speichern unter nutzt denselben Vertrag mit einem anderen Pfad. Das bisherige
Archiv wird dabei nicht neu geladen. Fehler und Abbruch erhalten den alten
Pfad, den alten Vergleichsstand und sämtliche Bearbeitungen.

Der gemeinsame Änderungsstatus vergleicht aktuelle Metadaten, Objektfolge,
Identitäten, Hauptdokument-/CSS-Auswahl und aktuelle Objektbytes mit dem
tatsächlich gesicherten Snapshot. Er hängt nicht allein vom Datei-Historienindex
oder einem einzelnen QTextDocument-`isModified` ab. Deshalb stimmen Text-Undo,
Datei-Undo und das Wiederherstellen inzwischen anders gespeicherter Versionen
auch zusammen. `isObjectModified` liefert den entsprechenden Vergleich für
ein derzeit vorhandenes Objekt.

Wird ein Text während des synchronen I/O-Aufrufs durch einen Callback geändert,
bleibt diese Änderung erhalten. Der gespeicherte Snapshot wird Vergleichsstand;
die spätere Änderung bleibt dirty. QTextDocument-Cleanmarker werden nur für
weiterhin passende Textstände gesetzt, ohne ihre Undo-Historien zu löschen.
Export liest ebenfalls die aktuellen Sitzungsbytes und verändert weder
Archivpfad noch Cleanmarker oder Datei-Historie.

`contentsChanged` und `revision()` melden Inhalts-/Strukturänderungen;
`storageStateChanged` erlaubt die erneute Abfrage von Speicherstatus/Pfad.
`fileHistoryChanged` meldet verfügbare Schritte und ihre Texte. Öffnen eines
Textdokuments, Export und reine Anzeigeänderungen setzen keinen
Archiv-Änderungsstatus.

Implementierte Regressionen und Abnahme stehen im [Testplan](test-plan.md);
die abgeschlossenen UI-Etappen im [Umsetzungsplan](implementation-plan.md).

## Anfangsbestand aus einer Vorlage (2.3)

Der zusätzliche Konstruktor `MultiDocumentSession(initialDocument, parent)` startet
mit einem bereits validierten Wertsnapshot. Dokument-/Objekt-UUIDs, Reihenfolge
und Bytes werden übernommen. Quellen bleiben lazy, die Datei- und Texthistorien
beginnen leer. Die Session hat keinen Archivpfad und keinen gespeicherten
Vergleichsstand. Der bisherige Konstruktor ohne Snapshot verwendet das neutrale
MultiDocument. Vorlagenerzeugung und das ToyLisp-/Sanskrit-Profil sind in
[profiles.md](profiles.md) beschrieben; Archivladen wendet keine Vorlage an.
