# MultiDocument: erste sichtbare Oberfläche

Stand: 29. November 2026. Mit M05 implementiert.

## Ausprobieren

1. ToyLisp starten und **File → New MultiDocument** wählen. Dasselbe erledigt
   das neue Symbol mit dem Dokumentenstapel neben dem bisherigen New-Button.
   Der bisherige New-Button beziehungsweise Ctrl+N öffnet weiter einen Texttab.
2. Der neue Tab enthält `main.txt` und `style.css`. Seine eigene Bedienleiste
   zeigt **Files**, die ausklappbare **Objects**-Auswahl und die noch deaktivierte
   **Overall view**. Die Dateiansicht zeigt Pfad, Typ, Rolle und Byteanzahl.
   Objektwahl und markierte Tabellenzeile beziehen sich auf dieselbe Objekt-ID.
3. Über das normale **Save** oder **Save As** das ganze Dokument sichern.
   Die vorgeschlagene Dateiendung ist `.zip`; bei einem Namen ohne Endung
   ergänzt der Speicherdialog sie. Explizit angegebene andere Endungen bleiben
   möglich. Einfache Textdateien erhalten keine neue automatische Endung.
4. Den Tab schließen und über **Open** wieder öffnen. Ein bereits geöffnetes
   Dokument wird wieder ausgewählt. Texttabs und MultiDocument-Tabs können
   gleichzeitig offen sein.

Die Dateiansicht ist in M05 lesend. Einzeldateien bearbeiten, importieren,
exportieren, anlegen, umbenennen, löschen oder ersetzen und Datei-Undo über
Buttons bedienen folgt in M06. Die Gesamtansicht ist noch nicht gebaut und wird
weder als leeres erfolgreiches Ergebnis noch als fertiger Viewer angeboten.
Dies steht auch in der Oberfläche. Objektwahl verändert keine Archivbytes.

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
Speicherstatus und Pfad kommen aus der Sitzung. M05 besitzt noch keine
Editor-Widgets innerhalb des MultiDocuments; `activeEditor()` liefert daher
nullptr und `textEditors()` eine leere Liste. Globale Text-/Makroaktionen
bedienen keine verborgene Textauswahl. Die bestehenden einfachen Texttabs
verwenden weiter dieselbe Registry und denselben Makrodienst.

`MainWindow::openDocument` erzeugt, lädt und validiert einen Kandidaten vor
seiner Registrierung im Tabcontainer. Der Dateidialog ist davon getrennt.
Die typabhängige Standardendung ergänzt den M04-Vertrag über `defaultSuffix()`;
für normale Texttabs bleibt sie leer.

Die UI-Tests erzeugen Screenshots in `build/toylisp-multidocument-screenshot.png`
und `build/toylisp-multidocument-narrow-screenshot.png`. Beide wurden bei M05
gesichtet. Die Dialogtests verwenden das Offscreen-Backend; native Desktop-
Dialoge und Windows wurden nicht manuell geprüft.

Weitere Etappen und Nachweise stehen im [Umsetzungsplan](implementation-plan.md)
und [Testplan](test-plan.md).
