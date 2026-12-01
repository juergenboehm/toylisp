# MultiDocument: Gesamtansicht und Aktualisierung

Seit [2.5](widgets.md) liegt OverallView im Namespace multidocument in der
Widgets-Bibliothek unter libs/multidocument/src/widgets/. Der folgende
Veröffentlichungs-/Aktualisierungsvertrag bleibt erhalten.

Stand: 1. Dezember 2026. M10 ist implementiert; 2.1 bindet die Views über den
[allgemeinen Renderer-Vertrag](renderer-contract.md) an.

## Ausprobieren

1. **File → New MultiDocument** öffnen und `main.txt` bearbeiten, zum Beispiel:

   ~~~html
   <h1>Mein Dokument</h1>

   Dieser Absatz wird automatisch umbrochen.

   वसुधैव कुटुम्बकम्

   <markdown>
   ## Ein Abschnitt
   - **Hervorgehobener** Text
   </markdown>
   ~~~

2. In der lokalen Toolbar **Overall view** wählen. Der Tooltip benennt das
   Symbol neben **Refresh view**. Bei schmalem Fenster sind beide
   Actions im Toolbarüberlauf erreichbar. Die Ansicht zeigt den aktuellen,
   auch noch ungespeicherten Stand des gewählten Hauptdokuments mit Includes,
   Paketbildern, CSS und gespeicherten Versberichten.
3. Über die Objektauswahl zu `main.txt` oder `style.css` wechseln und bearbeiten.
   Beim Zurückkehren aktualisiert sich die Gesamtansicht. Eine bereits sichtbare
   Ansicht aktualisiert sich auch bei einem verspäteten Editor-Ergebnis.
4. **Refresh view** erzwingt sofort einen Neubau. Das funktioniert auch
   bei sichtbarem Subeditor oder in der Dateiansicht, ohne dorthin zurückzuschalten.
5. Zum Prüfen eines Fehlers ein `<include href="fehlt.txt">` ergänzen und die
   Ansicht aufrufen. Die Statuszeile zeigt den Fehler; ein vorhandenes gutes
   Ergebnis bleibt darunter sichtbar. Im Output stehen Archiv, interner Pfad
   und Quellzeile. Nach Entfernen der fehlerhaften Referenz ist die nächste
   erfolgreiche Ansicht wieder aktuell.

Die Ansicht ist schreibgeschützt. Globale Text-/Makroaktionen greifen dort
nicht auf die versteckte Auswahl eines Subeditors zu. Dateiverwaltung und
Archivspeichern bleiben verfügbar. Ctrl+Mausrad verwendet den normalen
QTextBrowser-Zoom; Anzeigeänderungen erzeugen keinen Kompositionsauftrag.

## Zustand und Veröffentlichungsvertrag

`OverallView` unter `libs/multidocument/src/widgets/` besitzt einen wiederverwendeten
QTextBrowser und das letzte erfolgreiche RenderResult. Der Standardadapter hält
darin den bisherigen RenderCandidate samt Ressourcen. Es gehört zum
lokalen QStackedWidget, nicht zu den Quelldokumenten oder der Dateihistorie.
Das Widget entsteht erst beim ersten Aufruf der Gesamtansicht oder beim
ausdrücklichen Aktualisieren.

- Die Bestandsrevision stammt ausschließlich aus MultiDocumentSession.
  Text-, CSS-, Ressourcen-, Hauptdokument-/Stylesheet- und Strukturänderungen
  markieren die Ansicht als veraltet. Speichern, Cursor-/Auswahlwechsel,
  Scrollen, Zoom und reine Seiten-/Tabwechsel ändern diese Revision nicht.
- Sichtbare Ansichten bündeln Änderungen mit einem neu gestarteten
  Single-Shot-Timer von 150 ms. Verborgene Ansichten, auch in einem anderen
  äußeren Tab, bauen erst beim Anzeigen neu. Ein expliziter Refresh ist davon
  unabhängig. Nach einem Fehler gibt es keine automatische Endlosschleife:
  ein weiterer Änderungsimpuls, erneutes Anzeigen oder Refresh erlaubt den Versuch.
- Der Build liest einen konsistenten Wertsnapshot aus der Sitzung. Der injizierte
  synchrone Renderer läuft im UI-Thread ohne eigene Ereignisschleife oder
  Worker. Direkt vor Veröffentlichung muss die Bestandsrevision noch stimmen.
  Ergebnisse und Fehler überholter Builds werden verworfen; die nächste sichtbare
  Aktualisierung verwendet die neue Revision.
- Der Standardadapter verwendet nur die Snapshot-Überladung des Composers. Sie prüft Includes,
  Referenzen, Bilder und tatsächliche Qt-Dokumenterzeugung vor Veröffentlichung.
  Ressourcen bleiben am Kandidaten; der Browser lädt weder über setSource noch
  über seine automatische Linknavigation externe Inhalte nach.
- Ein Erfolg tauscht das Browser-Dokument aus und gibt den alten Kandidaten
  erst nach dem Abhängen frei. Ein Fehler lässt ihn unverändert. Beim ersten
  Fehler bleibt der Browser leer. Die Statuszeile unterscheidet aktuell,
  veraltet und fehlgeschlagen; eine erfolgreiche Reparatur entfernt den Fehler.

Bei gleichem Hauptdokument bleiben Browser-Auswahl, Zoom und Leseposition
möglichst erhalten. Die Leseposition verwendet eine sichtbare Textposition samt
Pixelabstand; nach größeren Änderungen wird auf gültige Positionen begrenzt.
Es ist keine semantische Verankerung über beliebige Textverschiebungen. Ein
Wechsel des Hauptdokuments beginnt oben. Refresh setzt keinen Fokus und öffnet
keinen anderen Subeditor. Erfolgreiches Laden eines anderen Archivs verwirft die
alte Ableitung; fehlgeschlagenes Laden behält sie.

Quelle, Text-/Datei-Undo, Auswahl im Quelleditor, Jobs, Revision und Speicherstatus
werden durch den Build nicht verändert. Komposition führt keine Auswertungen,
Makros, Providerabfragen oder Grafikerzeugung aus. Verspätete reguläre
Editor-Ergebnisse sind gewöhnliche Quellenänderungen und lösen nur den nächsten
View-Build aus.

## Fehler und CSS

Kompositionsfehler laufen über die bestehende Diagnoseverbindung des
MultiDocumentTab ins Output-Fenster. Sie nennen den Archivpfad (bei neuen
Beständen den ungespeicherten Zustand) und die vorhandene Ursprungslokalisierung.
Bei Ressourcen in Includes bleibt dies die Include-Datei, nicht das Hauptdokument.

Normale Qt-CSS-Auflösung bleibt erhalten: ausgewähltes CSS folgt eingebettetem
CSS; Spezifität und Inline-Styles entscheidet Qt. Ignorierte Eigenschaften und
unerwartetes Layout sind allein kein Buildfehler. Qt 5 stellt hier keinen
dokumentbezogenen CSS-Warnungskanal bereit. Es gibt deshalb keinen globalen
Qt-Message-Handler und keine vollständige Konflikt- oder Warnungsweiterleitung;
normale Qt-Logs bleiben unverändert. Eigene harte Fehler werden im Output
ausdrücklich als fehlgeschlagener View-Build gemeldet.

Seit 2.1 teilen Gesamtansicht und Inhaltsviews den im MultiDocumentEditor
konfigurierten Renderer. Ohne besondere Angabe ist dies ToyLispRenderer mit der
vorhandenen Sprach-/Sanskrit-Komposition. Ein anderer Renderer wird über den
Konstruktor angebunden; OverallView kennt keine Parser-/Composer-Klassen mehr.
Ein unvollständiges oder nicht paketvalidiertes Ergebnis wird vor Veröffentlichung
zurückgewiesen und erhält den letzten guten Stand. Ressourcen und Dokument werden
vom Ergebnis gehalten; der Browser besitzt sie nicht.

M12 ergänzt [Linknavigation und Zurück/Vorwärts](navigation.md). Automatische
QTextBrowser-Linköffnung bleibt ausgeschaltet; Klicks laufen durch den eigenen
Navigationsdienst. Lokale Wiederherstellung nach Schließen ist mit M13
[implementiert](display-state.md). Der View und seine gerenderten Dokumente
werden nicht ins ZIP geschrieben.

## Prüfung

`toylisp_multidocument_view_tests` prüft R01–R05 und die GUI-Anteile von C01–C03
mit 18 bestandenen Qt-Testprüfungen ohne Skips. Dazu gehören ungespeicherte
Quellen und unveränderte Historien, Wiederverwendung, sichtbare Bündelung,
verborgene Seiten/äußere Tabs, beide Fehlerzustände mit Reparatur, CSS- und
Datei-Undo, relative Include-Bilder und getrennte Kandidaten, verworfene
überholte Erfolge/Fehler, gezählte verzögerte Evaluator-/Makro-Ergebnisse,
Leseposition/Fokus sowie Hauptdokumentwechsel und Archivladen.

Die UI-Prüfung erzeugt `build/toylisp-multidocument-view-screenshot.png` und
`build/toylisp-multidocument-view-narrow-screenshot.png`. Die Bilder zeigen die
wirkliche Gesamtansicht in der Anwendung; native Desktop- und Windows-Prüfung
sind damit nicht behauptet.
2.1 ergänzt eine Prüfung für einen tatsächlich anderen injizierten Renderer in
Gesamt- und Inhaltsview, Ressourcen-/Rendererbesitz und Quell-/Undo-Erhalt; die
Suite besteht damit mit 19 Qt-Prüfungen.
