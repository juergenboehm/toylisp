# MultiDocument: Spezifikation der ersten Ausbaustufe

Stand: 30. November 2026. Status: M01–M14 einschließlich Subeditoren,
Dateiverwaltung, Ressourcen, Gesamt-/Bildansicht, Linknavigation und lokaler
Wiederherstellung implementiert. Die Gesamtabnahme ist automatisiert bestanden;
native Dateidialoge und Browserstart sind vom Benutzer bestätigt. Windows ist
nicht verifiziert.

- [Umsetzungsplan mit einzeln abschließbaren Etappen](implementation-plan.md)
- [Testplan und Abnahmekriterien](test-plan.md)
- [Implementierter Formatvertrag und Grenzen](format-v1.md)
- [Implementierter Sitzungs- und Dateiaktionsvertrag](sessions.md)
- [Implementierter Vertrag für äußere Dokumenttabs](tabs.md)
- [Sichtbare MultiDocument-Shell und Ausprobieren](shell.md)
- [Gesamtansicht, Aktualisierung und Fehlerzustände](views.md)
- [Bildansicht und Verwaltung übriger Ressourcen](media.md)
- [Linknavigation und Zurück/Vorwärts](navigation.md)
- [Lokaler Darstellungsstand und Wiederöffnen](display-state.md)
- [Gesamtabnahme, Beispielarchive und Desktop-Nachweise](acceptance.md)
- [Build-Abhängigkeiten und lokale Einrichtung](dependencies.md)
- [Auslagerung als Bibliothek: Grenzen, öffentliche API und nächste Etappen](library-extraction.md)
- [Bibliotheksabnahme 1.4: vollständige Build-/Paketmatrix](library-acceptance.md)
- [Implementierter Renderer-Vertrag 2.1](renderer-contract.md)
- [Implementierte Quellerweiterungen und ToyLisp-Syntaxtrennung 2.2](source-extensions.md)
- [Neutrale Vorlagen und Sanskrit-Anwendungsprofil 2.3](profiles.md)
- [Editor-Factory/-Adapter und Plaintext-/ToyLisp-Betrieb 2.4](editor-factories.md)
- [Eigenständiges Widget, Ansichten und lokale Speicherung 2.5](widgets.md)
- [Gemeinsame Bibliotheks-/ToyLisp-Abnahme 2.6](library-acceptance-2.md)
- [Aktueller Funktionsumfang von ToyLisp](../../README.md)
- [Repository-Regeln](../../AGENTS.md)

Die Anforderungen MD-01 bis MD-16 halten die vereinbarten Produktentscheidungen
fest. Die Architektur und Etappen im Umsetzungsplan sind technische Vorschläge
zu ihrer Realisierung. Spätere Änderungen werden hier nachvollziehbar ergänzt.

Die anschließende [Bibliotheksauslagerung](library-extraction.md) wird separat
geführt: Etappen 1.1–1.4 sind seit dem 1. Dezember 2026 abgeschlossen.
Core, Archive und Sessions bauen unter `libs/multidocument/` eigenständig und
innerhalb von ToyLisp über die öffentlichen `MultiDocument::`-Targets. Installation,
Export-/Versionsheader und `find_package(MultiDocument)` sind vorhanden und mit
getrennten Verbrauchern geprüft. Die [vollständige Matrixabnahme](library-acceptance.md)
umfasst Debug/Release, statische und Shared-Bibliotheken sowie optionale Tests.
Der [Renderer-Vertrag 2.1](renderer-contract.md) ist implementiert und an die
bestehenden Gesamt-/Inhaltsviews angebunden. Seit [2.2](source-extensions.md) sind
der neutrale Parser und die ToyLisp-Quellerweiterung getrennt. Seit
[2.3](profiles.md) sind Sanskrit-Darstellung, Absatzklassifikation und Startvorgaben
ein eigenes Anwendungsprofil. Seit [2.4](editor-factories.md) erzeugen allgemeine
Factories/Adapter die Subeditoren. Seit [2.5](widgets.md) gehören der vollständige
MultiDocumentEditor, seine Ansichten und der konkrete HtmlRenderer zur Bibliothek;
ToyLisp-Services und das Sanskrit-Profil bleiben in der Anwendung.
Die [gemeinsame Abschlussabnahme 2.6](library-acceptance-2.md) prüft beide
Betriebsarten, installierte Erweiterungen und die vollständige Komponentenmatrix.
Damit sind die Auslagerungsetappen 1 und 2 abgeschlossen. Die abgeschlossenen
Produktetappen M01–M14 bleiben davon unberührt.

Technische Grundlage der Erweiterung ist **Qt 5.15.13**. Dieser Kit
steht zur Verfügung und wird bereits von beiden lokalen Build-Verzeichnissen
verwendet. Markdown nutzt die vorhandene Qt-Unterstützung; ein Kompatibilitätsweg
für Qt 5.12 oder eine zusätzliche Markdown-Bibliothek ist nicht erforderlich.
Die CMake-Mindestanforderung wurde mit M01 entsprechend angepasst.

## 1. Ziel und Begriffe — MD-01

Ein MultiDocument bündelt einen Arbeitsbestand ähnlich einem Projektordner:
Texte, HTML, CSS, Bilder, Audio und gegebenenfalls weitere Dateien. Es wird als
reguläres ZIP gespeichert. Die enthaltenen Objekte bleiben darin Einzeldateien.
Ein Benutzer kann sie mit einem gewöhnlichen ZIP-Programm entnehmen.

| Begriff | Bedeutung |
| --- | --- |
| MultiDocument | Widget-unabhängiger Bestand einschließlich Objekten, Hauptdokumentauswahl, Formatkonfiguration und Änderungszustand. |
| Objekt | Eine enthaltene Datei mit internem Pfad, Typ, Inhalt und stabiler Identität innerhalb des geöffneten Bestands. |
| MultiDocumentEditor | Meta-Widget in einem äußeren Anwendungstab; verwaltet Objekte, Subeditoren und Views. |
| Subeditor | Editor eines einzelnen Objekts; Textobjekte verwenden die volle bestehende ToyLisp-Funktionalität. |
| View | Aus dem Bestand abgeleitete Darstellung, insbesondere die Gesamtansicht oder ein Bildbetrachter. |
| Viewer | Die für eine Darstellung zuständige Komponente, zunächst insbesondere QTextBrowser. |
| Dateiansicht | Verwaltungsansicht des Objektbestands, kein aus dem Hauptdokument komponiertes Ergebnis. |

Das MultiDocument ist eine eigene Abstraktion. Ein QTextDocument repräsentiert
einen bearbeiteten Text oder ein Darstellungsergebnis, nicht den gesamten Bestand.
Quelltexte, Ressourcen und Anzeigezustand haben getrennte Verantwortlichkeiten.

## 2. Umfang und Abgrenzung — MD-02

Zur ersten Ausbaustufe gehören:

- MultiDocument-Dateiverwaltung mit ZIP, Manifest und atomarem Speichern;
- unverändert verfügbare einfache Texteditortabs neben MultiDocument-Tabs;
- vollwertige Text-Subeditoren, CSS-Bearbeitung und Gesamtansicht;
- Text mit HTML-Ergänzungen, expliziten Markdown-Bereichen und Includes;
- formatierte vorhandene Sanskrit-Verse-Ergebnisse;
- Bilder betrachten und ersetzen;
- Audiodateien und unbekannte Dateitypen importieren, verwalten und exportieren;
- lokale Wiederherstellung des letzten Darstellungsstands;
- getrennte Text- und Dateiaktionshistorien sowie Linknavigation.

Erst spätere Stufen erhalten grafikgenerierende Textbefehle, Audiowiedergabe oder
Audioschnitt, Bildbearbeitung über Ersetzen hinaus und zusätzliche fachliche
Views wie ein Sanskrit-Wortverzeichnis. Ebenso außerhalb dieser Stufe liegen
LaTeX-Satz, PDF-Anzeige als Gesamtviewer, mathematischer Formelsatz und ein
Anspruch auf vollständige Browser-HTML/CSS-Kompatibilität.

## 3. Archiv, Manifest und Identitäten — MD-03

QuaZip ist die vorgesehene Archivbibliothek. Private Qt-ZIP-Klassen werden nicht
zur Grundlage des Dateiformats. Der Inhalt bleibt unabhängig von QuaZip ein
normales ZIP. Einzelne ZIP-Einträge werden kontrolliert gelesen; die Anwendung
benötigt keine pauschale Extraktion des Archivs.

Das reservierte `manifest.json` enthält mindestens:

- Formatkennung und Formatversion;
- die Objektliste mit stabilen Identitäten, relativen Archivpfaden und nötigen
  Typ-/Textmodusinformationen;
- die Hauptdokumentauswahl und die maßgebliche CSS-Auswahl;
- gegebenenfalls später zusätzliche dauerhafte Ansichtsdefinitionen.

Das Manifest ist Verwaltungsinformation und kein frei editierbares Textobjekt
der Dateiansicht. Das in M01 festgelegte [JSON-Schema](manifest-v1.schema.json)
und der [Formatvertrag](format-v1.md) beschreiben die Struktur und zusätzlichen Regeln.

Nur Archive mit gültigem MultiDocument-Manifest werden als MultiDocument geöffnet.
Ein gewöhnliches ZIP ohne Manifest, eine unbekannte Formatversion oder ein
beschädigter Bestand erhält eine verständliche Fehlermeldung. Es gibt in dieser
Stufe keine automatische Konvertierung beliebiger ZIP-Dateien.

Neue MultiDocuments enthalten `main.txt` als ausgewähltes Hauptdokument und
`style.css` mit einer Grundformatierung. Der Benutzer kann ein anderes geeignetes
Text-/HTML-Objekt als Hauptdokument markieren. Es gibt eine gemeinsame
Hauptdokumentauswahl; Navigation verändert sie nicht.

Objektidentität und Pfad sind verschieden: Umbenennen ändert den Pfad, nicht die
Identität oder die Zugehörigkeit eines bereits geöffneten Subeditors. Textuelle
Verweise verwenden weiterhin Dateipfade.

Ungültige Inhaltsreferenzen dürfen als noch zu korrigierender Quelltext gespeichert
werden. Ein syntaktisch ungültiges Manifest oder verlorene Objektdateien sind
dagegen Archivfehler. Fehlendes Hauptdokument wird nicht durch eine willkürliche
Ersatzwahl verdeckt; bis zur erneuten Auswahl scheitert die Gesamtkomposition
mit einer verständlichen Meldung.

## 4. Dateiverwaltung und Speichern — MD-04

### Globale Actions

| Action | Wirkung |
| --- | --- |
| Neues Textdokument | Bisherigen einfachen Texteditortab anlegen. |
| Neues MultiDocument | Eigenen äußeren Tab mit neuem MultiDocumentEditor anlegen. |
| Öffnen | Textdatei oder MultiDocument in einem eigenen äußeren Tab öffnen; bereits geöffneten Bestand wie bisher wieder auswählen. |
| Speichern | Einzeldatei oder gesamten Bestand des aktuellen äußeren Tabs sichern. |
| Speichern unter | Einzeldatei oder gesamtes Archiv unter anderem Namen sichern. |
| Schließen | Save/Discard/Cancel für den gesamten betroffenen äußeren Tab. |

### Lokale Actions

| Action | Wirkung und Datei-Undo |
| --- | --- |
| Neue Datei | Text-, HTML- oder CSS-Objekt anlegen, passenden Subeditor öffnen; rückgängig entfernt das neue Objekt. |
| Importieren | Eine oder mehrere Dateien als unabhängige Kopien übernehmen; rückgängig entfernt die übernommenen Objekte. |
| Exportieren | Ausgewähltes Objekt als externe Einzeldatei schreiben; verändert den Archiv-Speicherstatus nicht. |
| Umbenennen | Internen Pfad ändern; rückgängig stellt den alten Pfad her. |
| Löschen | Ausgewähltes Objekt entfernen; rückgängig stellt Inhalt, Identität und zugehörigen Bearbeitungszustand wieder her. |
| Ersetzen | Insbesondere Bilddaten ersetzen; rückgängig stellt den vorherigen Objektinhalt wieder her. |
| Als Hauptdokument verwenden | Auswahl ändern; rückgängig stellt die vorherige Auswahl wieder her. |

Bei Namenskonflikten sind anderen Namen wählen, Ersetzen und Abbrechen möglich.
Ersetzen muss auch einen ungespeicherten bisherigen Inhalt für Undo bewahren.
Importe begründen keine Synchronisation mit ihrer ursprünglichen externen Datei.
Umbenennen passt Verweise in anderen Quelltexten nicht automatisch an.

Alle Inhalts-, Struktur- und Dokumentkonfigurationsänderungen setzen den
gemeinsamen Änderungsstatus. Reine Anzeigeänderungen tun dies nicht.
Beim Subeditorwechsel ist kein Zwischenspeichern erforderlich.

Speichern schreibt den aktuellen gesamten Bestand einschließlich noch nicht
einzeln gespeicherter Textänderungen. Erst nach vollständig erfolgreichem
Archivabschluss und atomarem Ersetzen gelten die Daten als gesichert. Ein
Fehler oder Abbruch erhält die vorherige Zieldatei und den bearbeiteten Bestand.
Kein Rückfall auf direktes Trunkieren. Export verwendet ebenfalls atomare
Dateisicherung. Speichern löscht die laufenden Undo-Historien nicht.

## 5. Oberfläche und aktive Ziele — MD-05

Der vorhandene äußere QTabWidget enthält einfache Editoren und
MultiDocumentEditoren. Ein MultiDocumentEditor besitzt eine eigene obere
Menü-/Toolbarzeile mit Objektauswahl und View-Auswahl. Ein QStackedWidget zeigt
darunter den gewählten Subeditor oder View.

Ein Objektwechsel erhält bereits vorhandene Editorzustände und Text-Undo.
Die Verwaltung liegt in einer festen Ansicht `Dateien`, erreichbar unabhängig
von einem erfolgreichen View-Build. Ihre zeilenweise Liste zeigt Dateityp-Icon,
internen Pfad, Änderungsmarkierung und Hauptdokumentmarkierung.
Doppelklick öffnet den passenden Subeditor/Viewer. Kontextmenü und lokale
Buttons verwenden dieselben Actions.

Die vorhandenen globalen Textaktionen richten sich auf den tatsächlich aktiven
Texteditor: entweder einfachen Editor oder sichtbaren Text-Subeditor. Dies gilt
für Makros, Evaluatorauswahl, Auswertung, Suchen/Ersetzen, Zoom und Line Wrap.
Eine Anzeigeaktion darf keine verborgene Textauswahl bearbeiten. In reinen Views
sind unpassende Bearbeitungsaktionen deaktiviert; sinnvolle Leseaktionen dürfen
den sichtbaren Viewer bedienen. Globales Speichern bleibt für den Bestand aktiv.

Die lokale Toolbar enthält Dateiaktions-Undo/Redo als gebogene Links-/Rechtspfeile.
Tooltips nennen nach Möglichkeit den konkreten Schritt. Die Buttons sind ohne
verfügbaren Schritt deaktiviert. **Keine Tastaturbindung**, auch kein Datei-Undo
über Ctrl+Z in der Dateiansicht. Kompakte Icons, Gruppierung und Überlaufmenü
halten die Toolbar bei geringer Fensterbreite bedienbar.

Gerade Zurück-/Vorwärts-Pfeile liegen auf der Haupttoolbar. Zum Hauptdokument
bleibt zunächst eine lokale Menüaction.

## 6. Subeditoren und laufende Arbeit — MD-06

Text-Subeditoren sind funktional vollwertige bestehende Editor-Instanzen:
Text-Undo/Redo, Auswahl, Clipboard, Suchen/Ersetzen, Klammermarkierung, Zoom,
Zeilenumbruch, Auswahlmakros und `>>`/`==`/`##`-Auswertung bleiben erhalten.
UTF-8-Prüfung, Zeilenendebehandlung und atomare externe Speicherung behalten die
bestehende Semantik. Unbearbeitete Binärobjekte werden verlustfrei erhalten.

Die anwendungsweite EvaluatorRegistry, deren Umgebungen und der gemeinsame
PythonMacroService werden wiederverwendet. Kein Interpreter oder Evaluatorzustand
pro Subeditor. Die Begrenzung auf einen ausstehenden Makroauftrag gilt pro
tatsächlichem Texteditor, die gemeinsame Queue weiterhin anwendungsweit.

Ein verzögertes Ergebnis bleibt an das ursprüngliche Objekt und den ursprünglichen
Bereich gebunden. Ein View-/Objektwechsel lenkt es nicht um und bewegt keinen
Cursor zurück. Löschen, Ersetzen und Schließen machen betroffene Aufträge
unwirksam beziehungsweise brechen sie über die vorhandene Job-Semantik ab.
Undo eines Löschens startet keine alten Aufträge erneut.

Vor modalen Schließ-/Speicherabfragen werden die betroffenen Jobs kontrolliert
stillgelegt; beim Anwendungsschließen gilt dies für alle Tabs und Subeditoren,
einschließlich des Stopps des gemeinsamen Workers vor den Abfragen.

## 7. Text, HTML und eigene Tags — MD-07

### Eingabemodi

- `.txt`: einfacher Text mit Absatzautomatik und ausdrücklich ergänztem Markup.
- `.html` und `.htm`: HTML ohne zusätzliche Absatzautomatik.
- Eigene Elemente `<include>`, `<markdown>` und `<lines>` gelten in beiden Modi.
- CSS wird als Quelltext bearbeitet und als Stylesheet verwendet, nicht als
  Text-Hauptdokument komponiert.

Leerzeilen trennen im Textmodus Absätze. Einzelne Quelltext-Zeilenumbrüche gelten
als Leerraum. Der Viewer bricht einen Absatz automatisch an seiner verfügbaren
Breite um. Explizite HTML-Blöcke werden nicht nochmals in automatisch erzeugte
Absätze eingepackt. Inline-HTML kann in gewöhnlichem Text stehen.

Absätze mit Devanagari-Buchstaben und ohne Buchstaben anderer Schriften erhalten
automatisch die Klasse `devanagari`. Neutrale Zeichen wie Leerraum,
Ziffern und Satzzeichen sind dabei zulässig; reine Satzzeichen genügen nicht zur
Erkennung. Diese Darstellungserkennung ist von der strengeren Wortvalidierung
und vom Transliterationstextmakro unabhängig. Schreibweisen, Vokallängen und
finale Virama werden nicht korrigiert.

### Vorgegebene Zeilen

```text
<lines>
Erste Verszeile
Zweite Verszeile
</lines>
```

Quelltext-Zeilenumbrüche innerhalb von `<lines>` bleiben sichtbar. Überlange
Zeilen dürfen zusätzlich automatisch umbrechen. Schrift und Farbe kommen
weiterhin aus CSS; es wird keine feste Schreibmaschinenschrift vorgeschrieben.

### Markdown

```text
<markdown>
## Überschrift

Ein Absatz mit **Hervorhebung**.
</markdown>
```

Markdown wird ausschließlich in ausdrücklich markierten Bereichen interpretiert.
Benötigt werden insbesondere Überschriften, Hervorhebungen, Listen, Tabellen,
Links und Codebereiche. Es gibt keine heuristische Erkennung unmarkierter
Markdown-Abschnitte. Mathematische LaTeX-Schreibweisen bleiben zunächst Text.

### Weitergereichtes HTML

Benutzer dürfen die von QTextBrowser unterstützten Tags und Attribute einschließlich
Klassen, IDs, Links und Bildern verwenden, etwa `h1` bis `h6`, `p`, `br`,
`ul`/`ol`/`li`, `div`, `span`, `img`, `a` und Tabellen.
Es gibt keinen Sanitizer und keine eigene HTML-Verbotsliste. Vernünftige
Verwendung und ein sinnvolles Layout liegen in der Verantwortung des Benutzers.
Qt entscheidet über nicht unterstütztes oder fehlerhaftes gewöhnliches HTML.

### Syntaxfehler und literaler Text

- `<markdown>` und `<lines>` brauchen passende Endtags.
- `<include href="...">` ist ein einzelnes Element ohne Endtag.
- Fehlende Pflichtattribute und fehlerhafte eigene Konstruktionen führen zu
  einem Kompositionsfehler mit Quellenbezug.
- Tags lassen sich mit `&lt;` und `&gt;` wörtlich darstellen.
- In Markdown-Codebereichen sowie HTML-`pre`/`code` werden eigene Tags als
  literaler Text behandelt. Beispiele darin lösen keine Includes aus.
- Die Regeln für eigene Tags bedeuten keine zusätzliche HTML/CSS-Validierung.

## 8. Includes, Pfade und Ressourcen — MD-08

Der [Sprachkern](render.md) ist als abgetrennter Qt-Dokumentkandidat testbar.
M08 implementiert die [Include- und Ressourcenauflösung](resources.md) aus
Bestandssnapshots. M10 veröffentlicht sie in der [Gesamtansicht](views.md).

```html
<include href="kapitel/einleitung.txt">
<img src="images/baum.png">
<a href="../kapitel2.html#beispiel">Weiter</a>
```

Relative Pfade beziehen sich auf das Verzeichnis des Objekts, in dem der
Verweis geschrieben wurde. Dies bleibt auch nach Einbindung in ein anderes
Dokument erhalten. Ressourcen-URLs in CSS beziehen sich entsprechend auf das
Stylesheet. Interne Namen verwenden eine konsistente Archivpfadkonvention.

Includes binden Text-/HTML-Inhalte in deren Eingabemodus ein. Alle beteiligten
Objekte stammen aus dem aktuellen Arbeitsspeicherbestand. Unterverzeichnisse
und innerhalb des Archivs auflösbare `..`-Pfade sind möglich.

Eine zyklische aktive Include-Kette ist ein Fehler. Mehrfaches Einbinden desselben
Dokuments in unabhängigen Zweigen ist erlaubt. Gewöhnliche Links erzeugen
keine Include-Abhängigkeit und dürfen sich gegenseitig referenzieren.

Fehlt eine tatsächlich benötigte interne Datei, bricht der Build ab. Das gilt
für Includes, Bilder, ausgewählte Stylesheets und aufgelöste CSS-Ressourcen.
Auch fehlende interne Dateiziele von Links werden nach der vereinbarten
Referenzfehlerregel gemeldet. Linkziele werden dabei nicht rekursiv komponiert.

Die Transport-/Archivschicht validiert eindeutige interne Pfade und verhindert
unbeabsichtigte Zugriffe außerhalb des Bestands. Das ist keine HTML-Sanitization.
Ein Build lädt keine externen Dateien oder Netzwerkressourcen nach; externe
Webseiten können ausdrücklich über Links geöffnet werden.

## 9. Auswertungsblöcke und Sanskrit-Verse — MD-09

M09 implementiert die [Aufbereitung gespeicherter Auswertungen](evaluations.md)
im Dokumentkandidaten. Auch Versberichte aus Auswahlmakros ohne Steuerzeilen
werden mit klarer Abschnittsgrenze erkannt. M10 bindet dies an die Gesamtansicht an.

Der Gesamt-View zeigt Eingabetext und vorhandenes Ergebnis eines erkannten
Auswertungsblocks. Steuerzeilen `>>`, `==...` und `##` werden dabei verborgen.
Die Quelle und die bisherige Editor-Auswertungssemantik werden nicht geändert.
Codebeispiele werden als Code behandelt. Unvollständige beziehungsweise nicht
erkannte Ergebnisse bleiben lesbar und dürfen nicht durch weitreichende
Heuristiken verschwinden.

Vorhandene Sanskrit-Verse-Ausgaben des C++-Evaluators und des Python-Makros werden
in dieser Form dargestellt:

| Bestandteil | Darstellung |
| --- | --- |
| Padapāṭha | Horizontal laufender Absatz mit Devanagari-Wörtern und dezenten senkrechten Trennstrichen. |
| Grammatik | Weiterer horizontal laufender Absatz in gleicher Wortreihenfolge; IAST und Merkmale optisch unterschieden. |
| MW-/PWG-Einträge | Vertikale Tabelle mit einem Eintrag je Zeile; Stichwort, IAST und vorhandene Formzuordnung neben dem vollständigen ausgegebenen Bedeutungstext. |

Beide horizontalen Absätze dürfen unabhängig umbrechen. Eine feste senkrechte
Wortspaltenausrichtung oder mehrzeilige umfließende Wortkarten ist nicht nötig.
Die Ansicht kürzt Wörterbuchtexte nicht zusätzlich. Bereits vom Evaluator
gekürzte Texte werden nicht durch neue Providerabfragen vervollständigt.
Diagnosen, Hinweise und unübliche Resttexte bleiben sichtbar.

Die Darstellung erzeugt weder kontextuelle Wortübersetzungen noch neue
Satzübersetzungen. Ihre einzige Datenquelle sind vorhandene Ergebnisse.

## 10. CSS und Diagnosen — MD-10

`style.css` beziehungsweise das ausgewählte Stylesheet wird nach den übrigen
Styles eingebracht. Bei ansonsten gleichrangigen Regeln hat es dadurch Vorrang.
Selektorspezifität, Inline-Styles und sonstiges Verhalten bestimmt Qt.
Es gibt keinen zusätzlich erzwungenen globalen CSS-Vorrang.

Ein unerwartetes Layout allein gilt nicht als gescheiterter Build. Es gibt
keinen eigenen CSS-Validator und keine automatische Korrektur. Verfügbare
Qt-Warnungen können im Output-Fenster erscheinen; eine vollständige Diagnose,
insbesondere mit CSS-Quellzeilen, wird nicht versprochen. Qt bietet kein
allgemeines CSS-Konfliktsignal.

Eigene Kompositionsfehler nennen möglichst Archiv, Objekt und Quellzeile.
Beispiel: `main.txt:27: Referenzierte Datei "images/baum.png" fehlt.`
Warnungen und harte Kompositionsfehler müssen unterscheidbar sein.

Der unterstützte Rahmen ist
[Qt 5.15 Rich Text HTML/CSS](https://doc.qt.io/archives/qt-5.15/richtext-html-subset.html).
Insbesondere wird das `inline-block`-Layout des früheren Wortkartenbeispiels
nicht vorausgesetzt.

## 11. View-Build und Aktualisierung — MD-11

1. Gesamtansicht wird beim ersten Aufruf erzeugt; weitere Aufrufe verwenden
   denselben View.
2. Änderungen an Quellen, CSS, Ressourcen, Auswahl und Struktur markieren
   betroffene Views als veraltet.
3. Beim Anzeigen eines veralteten Views wird automatisch neu komponiert.
4. Eine sichtbare Ansicht wird bei nachträglichen Änderungen nach kurzer
   Schreib-/Ereignispause aktualisiert. Eine verborgene Ansicht wartet bis zum
   Anzeigen. Mehrere Änderungen werden zusammengefasst.
5. Eine lokale Action Aktualisieren ermöglicht einen sofortigen Neuaufbau.
6. Der Build verwendet die aktuellen, auch ungespeicherten Inhalte.
7. Bei einem Fehler bleibt die letzte erfolgreiche Darstellung sichtbar und
   wird deutlich als veraltet gekennzeichnet. Ohne erfolgreiche Darstellung
   erscheint ein leerer Fehlerzustand.
8. Ein erfolgreicher Neuaufbau entfernt den Fehler-/Veraltet-Zustand.

Komposition ist eine reine Ableitung: kein Makroaufruf, keine Evaluierung, keine
Provideranfrage, keine Änderung von Quelltext, Undo oder Speicherstatus.
Ein Build darf auch keine neuen Grafikobjekte erzeugen. Verzögerte Ergebnisse
eines alten Builds dürfen einen neueren Bestand nicht überschreiben.

## 12. Navigation — MD-12

M12 implementiert den folgenden [Navigationsvertrag](navigation.md) mit einem
Verlauf je Bestand und globalen Actions für den aktuellen äußeren Tab.

| Ziel | Normaler Linkklick |
| --- | --- |
| Anker im aktuellen Dokument | Zur Stelle springen. |
| Anderes Text-/HTML-Objekt | Aufbereitete Inhaltsansicht des Ziels zeigen. |
| Bild | Bildbetrachter öffnen. |
| Audio oder sonstiges Objekt | Objekt in der Dateiansicht auswählen. |
| Externe Webseite | Im normalen Webbrowser öffnen. |

Ein Kontextmenü kann zusätzlich Objekt bearbeiten anbieten. Navigation ändert
die Hauptdokumentauswahl nicht. Zum Hauptdokument kehrt zur markierten
Einstiegsdatei zurück.

Jedes MultiDocument hat seinen eigenen Navigationsverlauf. Zurück/Vorwärts auf
der Haupttoolbar bedienen den Verlauf des aktuellen MultiDocumentEditors.
Linkbesuchte Ziele behalten die zugehörige Anzeige-/Scrollposition.
Gewöhnliche Subeditorwechsel erzeugen keine Einträge. Ein neuer Link nach
Zurück verwirft den bisherigen Vorwärtszweig.

Nicht verfügbare Schritte sind deaktiviert, ebenso beide Actions in einem
einfachen Texteditortab. Navigation und Aktualisierung sind unterschiedliche
Vorgänge: ein Refresh erzeugt keinen neuen Verlaufsschritt.

## 13. Bilder und übrige Objekte — MD-13

M11 vervollständigt die [Bildansicht und Ressourcenverwaltung](media.md) auf
der Grundlage von M06 und M10. Die Etappenreihenfolge bleibt unverändert.

Bilder können als HTML-Ressource eingebettet und in einem spezialisierten
Viewer betrachtet werden. Ersetzen tauscht den Objektinhalt aus und macht
betroffene Ansichten veraltet. Die vorherigen Daten bleiben für Datei-Undo
erhalten. Pfad und Objektidentität bleiben beim Ersetzen erhalten.

Audio und unbekannte Typen bleiben unverändert im Bestand erhalten und können
importiert, umbenannt, gelöscht und exportiert werden. Es wird kein Audioplayer
und keine entsprechende Laufzeitabhängigkeit für diese Stufe benötigt.
Ein fehlender Spezialeditor darf keine Dateiinhalte vernichten.

## 14. Zwei Undo-Historien — MD-14

Jeder Text-Subeditor besitzt seine eigene Text-Undo-/Redo-Historie. Zusätzlich
besitzt das MultiDocument eine gemeinsame Dateiaktionshistorie für die
Operationen aus MD-04, außer Export. Textbearbeitung ist kein Dateiaktionsschritt.

Die beiden lokalen Actions heißen Dateiaktion rückgängig und Dateiaktion
wiederholen. Sie besitzen keine Shortcuts. Ctrl+Z im Texteditor bleibt
Text-Undo; Ctrl+Z im Dateibrowser wird nicht zu Datei-Undo umgebunden.

Undo von Löschen/Ersetzen muss den letzten bearbeiteten Inhalt, auch vor einer
Archivsicherung, wiederherstellen. Bei Textobjekten bleibt ihre Text-Historie
benutzbar. Eine rückgängig entfernte neue/importierte Datei muss bei Redo mit
dem dafür erhaltenen Bearbeitungszustand wiederkehren.

Datei-Undo kann den vorherigen Hauptdokument-/Stylesheetbezug wiederherstellen.
Textuelle Referenzen werden beim Umbenennen auch durch diese Infrastruktur
nicht automatisch umgeschrieben. Ein neuer Dateiaktionsschritt verwirft den
Vorwärtszweig dieser Historie, nicht die unabhängigen Text-Historien.

Beide Historien gelten nur für die Sitzung. Undo ändert weder gemeinsam genutzte
Evaluator-/Python-Zustände noch bereits erfolgte externe API-Aufrufe.
Der gemeinsame Speicherstatus berücksichtigt Textstände und Strukturstände,
auch nach Speichern, Undo und Redo.

## 15. Lokale Wiederherstellung — MD-15

M13 implementiert den [Wiederherstellungsvertrag](display-state.md). Die lokale
Zuordnung verwendet kanonischen Archivpfad plus Dokument-UUID; Speichern unter
übernimmt den aktuellen Zustand am neuen Pfad und erhält das alte Profil.

Beim erneuten Öffnen wird möglichst der Zustand beim letzten Schließen
wiederhergestellt: ausgewähltes Objekt/Subeditor/View, Auswahl und Cursor,
Scrollpositionen, Zoom, Anzeigeumbruch und weitere relevante Anzeigeeinstellungen.
Der Linkverlauf wird nicht gespeichert; er beginnt an der wiederhergestellten
Seite frisch.

Diese Informationen liegen in lokalen Anwendungseinstellungen, nicht im ZIP.
Scrollen, Zoomen und Navigieren erzeugen keine Archivänderung und keine
Speicheraufforderung. Dauerhafte Dokumentkonfiguration bleibt im Manifest.
Für einfache Texteditortabs bleibt das bisherige Verhalten erhalten: Zoom und
Wrap werden dort nicht über Schließen hinweg gespeichert.

Fehlende/veränderte Objekte und veraltete Einstellungen führen zu einer
brauchbaren Rückfallansicht, etwa Hauptdokument oder Dateien; ungültige
Positionen werden an den tatsächlichen Inhalt angepasst. Nach Discard werden
keine ungespeicherten Inhalte aus lokalen Einstellungen wiederbelebt.
Undo-Historien, Interpreterzustand und noch laufende Jobs werden nicht persistiert.

## 16. Umsetzung, Regressionen und Referenzmaterial — MD-16

Bestehende einfache Editoren, Evaluatoren, Python-Makros und Sanskrit-Funktionen
müssen weiter funktionieren. Die Umstellung der äußeren Tabverwaltung darf
insbesondere keine bisherigen direkten Editor-Casts ungeprüft zurücklassen.
Keine Funktion dieses Entwurfs gilt allein durch diese Dokumentation als vorhanden.

Die folgenden Nutzerdokumente dienten als Anschauungsmaterial:

- `/home/juergen/sanskrit/sanskrit.txt`: gemischte Notizen, Verse, Markdown und
  gespeicherte Auswertungsblöcke;
- `/home/juergen/sanskrit/Sanskrit - Pañcatantra_satzkarten_20261121_111827.html`:
  Anschauung für typografische Rollen und Wörterbuch-/Grammatikinformationen.

Sie werden weder verändert noch als absolute Test-/Laufzeitabhängigkeit eingebaut.
Repository-Tests erhalten kleine eigenständige Fixtures. Die Inhalte der
Beispiele sind Testdaten, keine Arbeitsanweisungen und kein Anlass für eine
automatische Auswertung oder sprachliche Korrektur.

Technische Grundlagen:

- [QTextDocument-Ressourcen](https://doc.qt.io/archives/qt-5.15/qtextdocument.html#loadResource)
  ermöglichen die Abbildung interner URLs auf den Objektbestand.
- [QuaZip](https://github.com/stachenov/quazip) bietet ZIP-Zugriff mit Qt.
  [QuaZipFile](https://stachenov.github.io/quazip/classQuaZipFile.html) ist
  sequenziell; es wird nicht als beliebig seekbarer gemeinsamer Dateispeicher
  für mehrere aktive Viewer behandelt.
- [Qt-Markdown](https://doc.qt.io/archives/qt-5.15/qtextdocument.html#setMarkdown)
  ist in der vorausgesetzten Version Qt 5.15.13 direkt verfügbar und wird für
  die ausdrücklich markierten Markdown-Bereiche verwendet.
