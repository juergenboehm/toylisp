# MultiDocument: Links und Navigation

Seit [2.5](widgets.md) gehört die Navigation zur Widgets-Bibliothek; nur
DocumentTab-/MainWindow-Routing bleibt ToyLisp-Integration.

Stand: 30. November 2026. M12 und die lokale Wiederherstellung aus M13 sind
implementiert. M14 ergänzt die [zusammenhängende Abnahme](acceptance.md);
der tatsächliche externe Browserstart wurde am 30. November vom Benutzer bestätigt.

## Bedienung

1. In der Gesamtansicht einen Link anklicken. Text-/HTML-Ziele öffnen eine
   aufbereitete Inhaltsansicht; Bilder öffnen den Bildbetrachter. Audio, CSS und
   sonstige Dateien werden zur Verwaltung in der Dateiansicht ausgewählt.
2. **Back** und **Forward** in der Haupttoolbar bedienen den Verlauf des aktiven
   MultiDocuments. Dieselben Actions stehen im View-Menü. In einfachen Texttabs
   und an den jeweiligen Verlaufsgrenzen sind sie deaktiviert.
3. Das lokale Menü **Navigation** enthält **Zum Hauptdokument** und
   **Objekt bearbeiten**. Ersteres verwendet die aktuelle Hauptmarkierung;
   Letzteres öffnet das angezeigte Text-/HTML-Objekt im vollständigen Quelleditor.
   Die Objektauswahl öffnet weiterhin die üblichen Subeditoren.
4. **Refresh view** aktualisiert die gerade sichtbare Inhaltsansicht. Aus einem
   Subeditor oder der Dateiansicht aktualisiert es wie bisher die Gesamtansicht
   im Hintergrund. Ein Refresh erzeugt keinen Verlaufseintrag.

Navigation ändert die Hauptmarkierung nicht. Zu einer früher als Hauptdokument
besuchten Datei kann man auch nach einer neuen Hauptmarkierung zurückkehren;
diese Datei wird dann als Inhaltsansicht geöffnet. Zum Hauptdokument verwendet
immer die jetzt markierte Datei. Gesamtansicht und direkte Links zum aktuellen
Hauptdokument verwenden denselben Browser.

Die gebogenen Datei-Undo-/Redo-Pfeile bleiben in der lokalen Toolbar und
bedienen ausschließlich Dateiaktionen. Die geraden Navigationspfeile stehen in
der Haupttoolbar. Für die neue Navigation werden keine Tastaturbindungen
eingeführt. Im schmalen Fenster bleibt das lokale Navigationsmenü über den
Toolbarüberlauf erreichbar.

## Verlauf und Anzeigezustand

Jedes MultiDocument führt einen eigenen sitzungslokalen Verlauf. Er enthält
Zielart, Objekt-ID, besuchten Pfad und gegebenenfalls einen Anker. Einträge
behalten die zugehörige Auswahl, Zoom und Leseposition; für Bilder und die
Dateiansicht werden Scrollpositionen erfasst. Gültige Positionen werden beim
Zurück-/Vorwärtsschritt wiederhergestellt und nach Textänderungen begrenzt.

Neue Linkbesuche nach Zurück verwerfen den Vorwärtszweig. Reine Subeditor- und
Dateiansichtswechsel erzeugen keine Einträge und entfernen diesen Zweig nicht.
Der Verlauf bleibt auch beim Bearbeiten eines Subeditors über die Haupttoolbar
bedienbar. Eine Rückkehr zur schon aktuellen Gesamtansicht behält den Verlauf.

Inhaltsansichten werden pro Text-/HTML-Objekt wiederverwendet. Sie besitzen
jeweils ihren eigenen Browser und abgetrennten Kandidaten mit Paketressourcen.
Für sie gilt derselbe Aktualisierungsvertrag wie für die Gesamtansicht:
aktuelle ungespeicherte Sitzungssnapshots, gebündelte sichtbare Änderungen,
verzögerte verborgene Builds und Erhalt des letzten guten Ergebnisses bei Fehlern.
Navigation zu einem unveränderten bereits aufgebauten Ziel komponiert nicht neu.

Ein Wechsel des Archivs leert Verlauf und Inhaltsansichten erst nach erfolgreichem
Laden. Ein fehlgeschlagener Ladevorgang erhält sie. Der Verlauf wird weder ins
ZIP noch in lokale Einstellungen geschrieben. M13 stellt die aktive Seite und
ihre [Anzeigemetadaten](display-state.md) mit einem frischen Verlauf wieder her.

## URLs, Includes und Anker

Die Navigation verwendet die beim Komponieren erzeugten PackageReference-Daten.
Relative URLs werden weiterhin an ihrer ursprünglichen Datei aufgelöst, bevor
Includes zusammengefügt werden. Paketlinks tragen die Dokument-UUID und den
kanonischen internen Pfad; Pfade und Fragmente werden genau einmal decodiert.
Beim Erzeugen eines Paket-URL-Fragments wird QUrl::DecodedMode verwendet, damit
ein literales Prozentzeichen nicht erneut als Escape interpretiert wird.

Ein vorhandener Anker im aktuellen Dokument springt innerhalb desselben Browsers.
Das gilt auch für Anker einer darin eingebundenen Quelldatei. Andere Textziele
werden als eigene Inhaltsansicht aufgebaut und springen zum angegebenen Anker.
Anker müssen in der tatsächlichen Qt-Darstellung vorhanden sein; fehlende Anker
werden erklärt gemeldet. Bei doppelten HTML-Ankern gilt Qt-Verhalten.

QTextBrowser bleibt auf automatische Link- und externe Dateiöffnung gesperrt.
Es wird kein setSource auf Benutzer-URLs ausgeführt. Nur ein Link des tatsächlich
angezeigten Kandidaten kann den internen Navigationsdienst erreichen. Sowohl
Paket-UUID als auch Objekt-ID und besuchter Pfad müssen noch passen. Alte Links
dürfen nach Löschen und Neuimport unter demselben Pfad nicht ein anderes Objekt
öffnen; ein erfolgreicher neuer View-Build liefert dessen neue Linkzuordnung.

## Fehler und externe Ziele

Navigation prüft ein Ziel vor dem Seitenwechsel. Fehlt es, wurde es umbenannt,
hat es einen unpassenden Typ oder scheitert seine Komposition/Bildprüfung,
bleiben die aktuelle Seite und der Verlaufsindex erhalten. Die Meldung erscheint
im Output mit dem richtigen Archiv und Zielpfad. Kompositionsfehler ergänzen
ihre ursprüngliche Quelldatei und Zeile.
Nach Reparatur oder Datei-Undo lässt sich derselbe Schritt erneut ausführen.
Umbenennen schreibt weder Quellverweise noch alte besuchte Pfade automatisch um.

HTTP-/HTTPS- und mailto-Links gehen erst nach dem bewussten Klick an einen
austauschbaren ExternalUrlOpener. Standard ist QDesktopServices::openUrl mit der
üblichen Desktop-Anwendung. Ein Öffnungsfehler wird gemeldet; die interne Ansicht
bleibt erhalten. Externe Links erzeugen keinen internen Verlaufsschritt.

Die öffentliche setExternalUrlOpener-Schnittstelle erlaubt einen Fake-Dienst
für Offline-Tests. Rendering, Refresh und interne Navigation rufen ihn nicht auf.
Es werden auch keine Evaluator-, Makro- oder Provideraufträge gestartet und keine
Quellbytes, Text-/Dateihistorien, Revisionen oder Speicherzustände verändert.

## Prüfung

`toylisp_multidocument_navigation_tests` hat 27 Prüfungen ohne Skips bestanden.
Die Suite prüft N01–N05, G05 und die Navigationsanteile von E04. Enthalten sind
echte Mausklicks, Text-/Anker-/Medienziele, getrennte Verläufe und Zweige,
Auswahl/Zoom/Leseposition, Subeditorwechsel und Refresh ohne Einträge, Includes
mit Unicode-/Prozentpfaden, externe Fake-Aufrufe, fehlende/umbenannte/andersartige
Ziele mit Undo-Reparatur, Schutz vor veralteten Linkzuordnungen und unveränderte
Quellen/Archive mit gezählten Fake-Evaluatoren.

Die UI-Prüfung erzeugt `build/toylisp-multidocument-navigation-screenshot.png`
und die entsprechende schmale Variante. Die Ansichten werden im Offscreen-Backend
geprüft; ein echter Browserstart oder eine Windows-/native Desktop-Abnahme ist
damit nicht behauptet.
