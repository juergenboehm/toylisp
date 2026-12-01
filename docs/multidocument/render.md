# MultiDocument: Sprachkern und Qt-Kandidat

Seit [2.5](widgets.md) gehört die allgemeine Implementierung zu
MultiDocument::Render in libs/multidocument/src/render/. Der unten dokumentierte
Sprachvertrag bleibt erhalten; ToyLisp-Ausgaben werden über das Anwendungsprofil
eingeschaltet.

Stand: 29. November 2026. Sprachkern, Paketauflösung und M09-Auswertungsdarstellung
sind implementiert. M10 ergänzt die [Gesamtansicht in der Oberfläche](views.md).
Seit 2.1 delegiert ToyLispRenderer diesen Bestand über den
[allgemeinen Renderer-Vertrag](renderer-contract.md) an die Views. Seit
[2.2](source-extensions.md) liegen der neutrale SourceParser, allgemeine Knoten
und Quellerweiterungen in MultiDocument::Render. Die konkrete Komposition bleibt
vorerst im Anwendungs-Build; der ToyLispRenderer schaltet die bisherige
Block-/Berichtserkennung ausdrücklich zu. Seit [2.3](profiles.md) sind diese
Sanskrit-Regeln ein eigenes Profil; HtmlRenderer/Composer sind ohne Profil neutral.

## Sprache

Der explizite Objekttyp bestimmt den Modus. Text verwendet Absatzautomatik,
HTML wird ohne zusätzliche Absätze verarbeitet. Die Dateiverwaltung ordnet beim
Import .html/.htm dem HTML-Typ zu. CSS ist kein Hauptdokument.

Im Textmodus trennen Leerzeilen Absätze. Einzelne LF, CRLF und CR werden für die
Darstellung zu Leerraum; die Quelle bleibt unverändert. Bekannte HTML-Blockelemente
werden unverpackt weitergereicht, Inline-HTML darf im normalen Absatz stehen.
Auch unbekannte HTML-Tags werden weitergereicht: Die Block-/Inline-Unterscheidung
ist keine Sanitizer-Whitelist. Gewöhnliche HTML-Fehler behandelt Qt.

Im ToyLisp-/Sanskrit-Profil erhalten automatisch erzeugte Absätze mit mindestens
einem Devanagari-Buchstaben und ohne
Buchstaben anderer Schriften die CSS-Klasse devanagari. Ziffern und
Satzzeichen sind neutral. Entscheidend ist der sichtbare Text, einschließlich
Entities; Attribute zählen nicht mit. Schriftzeichen werden nicht korrigiert.

~~~html
Ein Absatz über
zwei Quellzeilen.

वसुधैव कुटुम्बकम्।

<lines class="verse">
Erste Verszeile
Zweite Verszeile
</lines>

<markdown>
## Explizites Markdown

- Eintrag mit **Hervorhebung**
- [Ein Link](kapitel.html)
</markdown>
~~~

lines erzeugt einen normalen Absatz mit der Klasse lines, zusätzlich zu
gegebenen Benutzerklassen. Explizite Zeilenumbrüche bleiben erhalten; überlange
Zeilen dürfen zusätzlich umbrechen. Es wird keine feste Schrift gesetzt. Ein
Zeilenumbruch direkt hinter dem Starttag beziehungsweise vor dem Endtag dient
der lesbaren Schreibweise des Bereichs und erzeugt keine zusätzliche Randzeile.
Innere Leerzeilen bleiben sichtbar.

markdown verwendet die native GitHub-Dialekt-Unterstützung von Qt 5.15.13:
Überschriften, Listen, Tabellen, Hervorhebung, Links und Codebereiche. Unmarkierte
Markdown-Schreibweise und mathematische LaTeX-Ausdrücke bleiben Text. Die eigenen
Bereiche dürfen verschachtelt werden. CSS-Attribute wie class, id und style
werden an die erzeugten Bereichselemente weitergereicht.

Die eigenen Tag-/Attributnamen sind wie HTML ohne Beachtung der Großschreibung
erkennbar. Eigene Attribute brauchen eindeutige Namen und mit einfachen oder
doppelten Anführungszeichen begrenzte Werte. markdown und lines brauchen ein
passendes Endtag. include braucht ein nicht leeres href und kein Endtag;
die selbstschließende Schreibweise ist ebenfalls lesbar.

Entities wie &lt; und &gt; stellen Tags wörtlich dar. Eigene Tags in
Markdown-Inlinecode, eingerückten Codeblöcken, Backtick-/Tilden-Fences und
HTML-pre/code bleiben literal. Dazu gehören Codebeispiele in Listen und Zitaten.
Kommentare, Attribute und HTML-Rohtextbereiche wie style werden nicht nach
scheinbaren eigenen Elementen durchsucht.

## Schnittstellen und Quellenbezug

Die separate Bibliothek MultiDocument::Render unter
libs/multidocument/src/render/ hängt von QtGui und dem QtCore-Modell ab, nicht von
Widgets, Archiv-I/O, Editor-Widgets, Evaluatoren oder Makrodiensten. Der neutrale
Parser stammt seit 2.2 aus MultiDocument::Render. Nur die Anwendungserweiterung
toylisp_multidocument_syntax verwendet die gemeinsame widgetfreie
QtGui-Blockerkennung aus toylisp_editor_blocks. Seit 2.3 enthält das separate
Target toylisp_multidocument_profile die Sanskrit-Regeln. Der allgemeine Composer
verwendet RenderProfile/ParagraphClassifier und hängt nicht mehr von der
ToyLisp-Erweiterung ab.

- SourceParser erzeugt kontextbewusste Markup-Knoten aus SourceInput.
  Fehlende Endtags und fehlerhafte eigene Attribute erhalten Pfad, Zeile und
  Spalte; gewöhnliches HTML wird nicht zusätzlich validiert.
- SourceSpan enthält UTF-16-Offset/Länge und einbasierte Zeile/Spalte.
  CRLF zählt als ein Zeilenende. ParsedSource behält die originale Quelle.
- Composer erzeugt HTML und einen abgetrennten CandidateDocument. Der Einstieg
  mit einem MultiDocument-Wertsnapshot verwendet das gewählte Hauptdokument und
  Stylesheet; ein anderes Text-/HTML-Objekt kann ausdrücklich angegeben werden.
  UTF-8-Fehler in Quelltext oder CSS werden erklärt zurückgewiesen.
- RenderCandidate enthält HTML, Quellenbereiche und das neue QTextDocument.
  Die Zuordnung ist knotenweise: umgewandeltes Markdown verweist auf seinen
  Quellbereich, nicht auf eine erfundene zeichenexakte Umkehrabbildung.
  HTML-Tags und eigene Konstruktionen behalten ihre ursprünglichen Positionen.
- Parser und Composer ersetzen ihre Ausgabe erst bei Erfolg. Ein Fehler erhält
  einen zuvor übergebenen Kandidaten. Anzeige-Veraltet-Zustand und Wiederverwendung
  des tatsächlichen Viewer-Widgets übernimmt seit M10 OverallView.

Die Komposition liest ausschließlich den übergebenen Snapshot. Sie verändert
weder Quelltext, Auswahl/Cursor, Undo, Dirty-Status noch Sitzungsrevision und
startet keine Evaluierung, Makros oder Providerabfragen.
ToyLispSourceExtension erkennt die aus M09 stammenden gespeicherten Auswertungen;
das Sanskrit-Profil ergänzt die [Versberichte](evaluations.md). Ohne Erweiterungen
erkennt Composer keine ToyLisp-Syntax.
Ihre literalen Daten werden vor der allgemeinen Markup-Verarbeitung aufgenommen.

## CSS und Qt-Anpassungen

Qt wendet Styles beim Importieren an. Ein nach dem Inhalt angehängter Style-Block
wirkt nicht zuverlässig auf den vorherigen Inhalt; mehrere getrennte Style-Blöcke
liefern ebenfalls nicht die benötigte Reihenfolge für gleichrangige Selektoren.
Darum sammelt der Composer echte eingebettete Style-Blöcke in Quellreihenfolge
und stellt ihre Regeln zusammen mit dem zuletzt folgenden ausgewählten CSS in
einen gemeinsamen Style-Block vor dem Inhalt. Ein optionales Basis-CSS bleibt
das Qt-Default-Stylesheet mit geringerer Priorität.

Spezifischere Regeln, Inline-Styles und nicht unterstützte CSS-Eigenschaften
behandelt Qt. Es gibt keinen eigenen CSS-Validator oder Konfliktlöser und keinen
globalen Qt-Message-Handler. Unerwartetes Layout ist allein kein Buildfehler.

Markdown wird in einem separaten Qt-Dokument umgewandelt. Dessen generierte
äußere HTML-/Body-Hülle mit temporärer Standardschrift wird entfernt; die
eigentliche Formatierung bleibt erhalten. HTML-Leerelemente wie br und img
werden nur für den Qt-Markdown-Importer selbstschließend geschrieben, damit
dessen Tagzähler nachfolgenden Text nicht verschluckt. Der gespeicherte Quelltext
wird auch hierbei nicht verändert.

## Paketauflösung und folgende Etappen

Die Snapshot-Überladung des Composers löst seit M08 Includes und Ressourcen auf,
prüft deren Existenz/Typen und erzeugt den Kandidaten erst nach erfolgreicher
Qt-Dokumenterzeugung. Details zu URL-Ursprung, Ressourcenbesitz, Budgets und
Bildformatgrenzen stehen unter [Includes und Paketressourcen](resources.md).
Die Vorschauüberladung mit einer einzelnen SourceInput bleibt ohne Paketauflösung
und ohne packageValidated-Kennzeichnung; dort werden wirkliche Includes weiterhin
erklärt zurückgewiesen und ausstehende Ressourcenanforderungen protokolliert.

CandidateDocument lädt weder Host-Dateien noch Netzwerkressourcen. Ein
nicht nullwertiges Ersatzbild verhindert bei fehlgeschlagenen Anforderungen auch
Qt-internes direktes Nachladen. Die Veröffentlichung/Wiederverwendung des
Viewer-Widgets und dessen Aktualisierungs-/Veraltet-Zustand übernimmt M10.

Die eigene Syntax ist auf 64 Verschachtelungsebenen und 250.000 Knoten begrenzt.
Die direkte Quelltextschnittstelle und erzeugtes HTML sind auf jeweils
64 Mi UTF-16-Codeeinheiten begrenzt; Snapshots unterliegen zusätzlich den
bestehenden Objekt-Bytegrenzen. Überschreitung führt zum Fehler statt Kürzung.
Das ZIP-Format und die Formatversion werden nicht geändert.

## Nachweise

toylisp_multidocument_render_tests verwendet QGuiApplication/offscreen und
echte Dokumentformate, Tabellen, Linkziele und Layoutzeilen bei verschiedenen
Breiten. Die Suite prüft die M07-Anteile von P01–P06, C01–C03 und R01, ergänzt
um transaktionale Fehler, Quellzuordnung und blockierten Host-Dateizugriff.
Relative Ressourcenauflösung ist mit M08 in einer eigenen Ressourcensuite
geprüft. Die M10-View-Suite prüft Viewer-Wiederverwendung und Aktualisierungszustände.

Die Suite erzeugt build/toylisp-multidocument-language.png als gesichtete
Darstellungsprobe. Sie ist kein Screenshot einer bereits freigeschalteten
Gesamtansicht. Vollständige Nachweise stehen im [Umsetzungsplan](implementation-plan.md)
und [Testplan](test-plan.md).

Grundlagen: [Qt Rich Text HTML/CSS](https://doc.qt.io/archives/qt-5.15/richtext-html-subset.html)
und [QTextDocument::setMarkdown](https://doc.qt.io/archives/qt-5.15/qtextdocument.html#setMarkdown).
