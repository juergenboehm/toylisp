# MultiDocument: Quellerweiterungen 2.2

Stand: 1. Dezember 2026. **Etappe 2.2 ist implementiert.** Der kontextbewusste
Quellparser gehört jetzt zu `MultiDocument::Render`. Die ToyLisp-Blocksyntax ist
eine ausdrücklich zugeschaltete Anwendungserweiterung. Gesamt- und Inhaltsviews
verwenden weiterhin den ToyLispRenderer mit dem bisherigen Darstellungsverhalten.
Seit [2.3](profiles.md) werden Erweiterungen über RenderProfile konfiguriert;
Sanskrit-Berichte und neutrale ToyLisp-Blöcke sind zusätzlich getrennt.

## Grenze zwischen Bibliothek und Anwendung

Die optionale QtGui-Komponente Render enthält neben dem
[Renderer-Vertrag](renderer-contract.md) nun `SourceInput`, `MarkupNode`,
`ParsedSource`, `SourceParser` und die Erweiterungsschnittstelle. Ihre öffentlichen
Header heißen `source.h`, `sourceparser.h` und `sourceextension.h`, jeweils unter
`multidocument/`. `SourceLocations` in `renderdata.h` berechnet Quellpositionen.
Alle Typen liegen im Namespace `multidocument::render` und sind auch aus einer
Shared-Bibliothek exportiert.

Der Scanner kennt die allgemeinen Konstruktionen `<lines>`, `<markdown>` und
`<include href="…">`, gewöhnliches HTML und geschützte Codebereiche. Er kennt
keine Auswertungsmarker, Evaluatornamen, Sanskrit-Berichte oder Editor-Hilfen.
Ohne Erweiterungen bleiben `>>`, `==`, `##` und unmarkierte Berichte normaler
Quelltext. Erweiterungen verändern weder die allgemeine Sprache noch das
Archivformat.

Seit [2.5](widgets.md) gehören konkrete Komposition und Paketauflösung ebenfalls
zu Render, das vollständige Meta-Widget zur optionalen Widgets-Komponente. `MultiDocument::Render` benötigt weiterhin ausschließlich Core
und QtGui, weder Archive/Sessions/QuaZip noch Editor, Sanskrit, Widgets oder
Network. `MULTIDOCUMENT_BUILD_RENDER` bleibt standardmäßig OFF; ToyLisp aktiviert
es. Zum Abschluss von 2.2 umfasste die Installation mit allen Komponenten
19 öffentliche Header, mit Core+Render 13; 2.3 ergänzt jeweils renderprofile.h. Die Bibliotheksversion bleibt 0.1.0, das Archivformat Version 1.

## Lebensdauer und Aufruf

Eine Erweiterung implementiert drei schmale Schnittstellen:

| Typ / Methode | Aufgabe |
| --- | --- |
| `SourceExtension::prepare(source, error)` | Für einen Parserlauf einmal pro Quelle einen schreibgeschützten Reader vorbereiten, beispielsweise einen Index. |
| `SourceExtensionReader::match(context, match, error)` | An einer freigegebenen Textposition keinen Treffer, einen vollständigen Bereich oder einen Fehler melden. |
| `SourceExtensionContent::render(html, error)` | Die eigenen, bereits erkannten Daten als HTML ausgeben. |
| `SourceExtension::styleSheet()` | Optional allgemeine CSS-Vorgaben für die eigenen HTML-Klassen liefern. |

Die Anwendung stellt eine geordnete `SourceExtensions`-Liste aus
`shared_ptr<const SourceExtension>` zusammen:

```cpp
ParsedSource parsed;
Diagnostic error;
SourceExtensions extensions{myExtension};
const bool ok = SourceParser::parse(source, parsed, error, extensions);
```

Ohne viertes Argument wird keine Anwendungssyntax aktiviert. Die Reihenfolge
entscheidet: Der erste passende Reader erhält den Bereich. Reader werden pro
Parserlauf vorbereitet, nicht pro Zeichen oder Treffer. Bei Includes verwendet
der Paketresolver dieselbe Liste; bereits geparste Objekte dürfen wiederverwendet
werden. Deshalb müssen Reader und erkannte Inhalte ohne Seiteneffekte verwendbar
sein. Ein mehrfach eingeschlossenes Objekt darf keine Aufträge auslösen.

`prepare()` erhält die Quelle für den synchronen Parseraufruf geliehen. Ein
Reader darf erforderliche Daten kopieren oder während dieses Aufrufs lesen.
Ein erkanntes `SourceExtensionContent` muss alle später benötigten Daten selbst
besitzen: Es kann Provider, Reader und ursprünglichen Aufruf überleben und wird
über `shared_ptr<const …>` im kopierbaren Knoten gehalten. Keine Sitzung,
Quell-QTextDocuments oder Widgets gehören in diese Schnittstellen. Rendern führt
keine Evaluation, Makros oder Provideraufrufe aus.

`styleSheet()` liefert Vorgaben ohne eigenen Dateipfad. Deren URLs und Imports
werden bei der Snapshot-Komposition relativ zum gewählten Einstiegsobjekt geprüft
und umgeschrieben. Referenzen im erzeugten HTML verwenden dagegen den Quellpfad
des jeweiligen Treffers. Erweiterungs-CSS kommt in konfigurierter Reihenfolge vor
den bisherigen Basisvorgaben; eingebettete und ausgewählte Benutzerstile folgen.
Qt entscheidet weiterhin nach Spezifität, Reihenfolge und Inline-Stilen.

## Kontext, Bereiche und Fehler

Der Scanner fragt Reader nur an normalen Textpositionen ab, vor deren Interpretation
als allgemeiner Text. HTML-Tags selbst, Attribute, Kommentare, Deklarationen,
`pre`/`code`, Rohtext in `style`/`script`/`title`/`textarea` und Markdown-Code
aktivieren keine Erweiterung. Dazu gehören Inlinecode, eingerückte Blöcke sowie
Fences, auch in Listen und Zitaten. Normaler Text in HTML, `<lines>` und
`<markdown>` bleibt erweiterbar. Es gibt keine globale Ersetzung durch Regex.

`SourceExtensionContext::offset` ist ein absoluter UTF-16-Offset in der Quelle.
`enclosingTag` benennt den umschließenden eigenen Bereich (`lines` oder
`markdown`), andernfalls ist es leer. Es ist kein allgemeiner HTML-Elementstapel.
Ein Reader muss an anderen Positionen schnell `NoMatch` liefern können.

Ein `Matched` liefert ein exklusives absolutes `end` und einen nicht leeren
Inhalt. Es muss `offset < end <= source.text.size()` gelten. Der gesamte Bereich
wird zu einem opaken `Extension`-Knoten; darin wird keine weitere Quellsyntax
gesucht. Eine Erweiterung verantwortet die Grenzen ihres Konstrukts, einschließlich
eines gegebenenfalls nötigen Stopps vor einem schließenden eigenen Tag.

Null-Provider, fehlende Reader, fehlerhafte Bereiche, fehlende Inhalte oder ein
Erweiterungsfehler brechen den Parserlauf ab. Eine Diagnose mit nicht leerer
Meldung gilt auch dann als Fehler, wenn gleichzeitig ein Erfolg gemeldet wird.
Fehlt eine eigene Ortsangabe, ergänzt der Parser den aktuellen Quellort; bei der
Vorbereitung den Quellanfang. Ein Fehler erhält das bisherige `ParsedSource`.
Erst ein erfolgreicher vollständiger Lauf ersetzt es.

Ein Fehler beim Rendern erhält ebenso den bisherigen Kompositionskandidaten.
Pfad, Zeile und Spalte stammen dann nötigenfalls vom Erweiterungsknoten.
`SourceLocations` verwendet UTF-16-Einheiten, zählt CRLF als ein Zeilenende und
begrenzt relative Positionen auf den übergebenen Text. Bestehende Quell-, Knoten-,
Include-, HTML- und Bildlimits gelten weiter.

## Erzeugtes HTML und Ressourcen

Erweiterungsinhalt liefert fertiges HTML, keine erneut zu interpretierende
Dokumentsprache. Der Komponierer verwendet für die Paketprüfung
`SourceParser::parseHtmlFragment()`: Eigene Tags und Quellerweiterungen sind dort
ausgeschaltet. Ein erzeugtes `<include>` lädt deshalb kein weiteres Dokument,
und Text wie `@@demo` startet keinen zweiten Erweiterungsdurchlauf. Derselbe
Fragmentpfad wird für das tatsächliche Ergebnis des Qt-Markdown-Importers benutzt.

Gewöhnliche HTML-Bild-, Link- und CSS-Referenzen im erzeugten Fragment werden
weiterhin geprüft und umgeschrieben. Ihr Ursprung ist der ursprüngliche Treffer,
auch wenn dieser aus einer eingeschlossenen Datei stammt. Fehlende Ressourcen
und Host-Zugriffe verhindern die Veröffentlichung. CandidateDocument behält die
bisherigen Nachladegrenzen und den eigenen Ressourcenkatalog. Das ist keine
Sanitizer- oder HTML/CSS-Validierung.

Die Einzelquellen-Composer-Vorschau ohne Paket bleibt eine unvalidierte Vorschau.
Nur die Snapshot-Komposition kann ein paketvalidiertes Ergebnis veröffentlichen.

## ToyLisp-Anbindung und nächster Schritt

`ToyLispSourceExtension` und ihre privaten Reader/Inhalte liegen unter
`src/multidocument/render/`. Sie verwenden StoredEvaluationIndex mit `locateBlock`
und eine literale Standarddarstellung. StoredEvaluation bleibt ein Anwendungstyp.
Nur das Target `toylisp_multidocument_syntax` benötigt den Editor-Blockhelfer.

Seit [2.3](profiles.md) nimmt Composer ein RenderProfile mit der Erweiterungsliste
entgegen; ohne Profil kennt er keine ToyLisp-Blöcke. Parser-Aufrufe erhalten nach
wie vor direkt SourceExtensions. `toyLispSourceExtensions()` liefert jetzt nur die
neutrale ToyLisp-Blocksyntax. SanskritProfile::rendering() ergänzt einen Formatter
für deren gespeicherte Ausgabe und eine separate Erweiterung für unmarkierte
Berichte. HtmlRenderer arbeitet neutral, ToyLispRenderer wählt das gesamte
Sanskrit-Profil. Main- und Include-Quellen verwenden dieselbe Konfiguration.

Die folgenden Nachweise halten den Abschlussstand von 2.2 fest. Die anschließende
Profiltrennung und deren eigene Prüfungen sind in [profiles.md](profiles.md)
dokumentiert. Auch die [Editor-Factory/-Adapter 2.4](editor-factories.md) sind
umgesetzt; die vollständige [Widget-Auslagerung 2.5](widgets.md) ist abgeschlossen.

## Nachweis für 2.2

Unter Linux, Qt 5.15.13, CMake 3.28.3 und GCC 13.3 geprüft:

- Neue `multidocument_source_extension_tests`: 37 Qt-Prüfungen für neutrale
  Defaults, aktive/geschützte Kontexte, Reihenfolge, Lebensdauer, Fehlererhalt,
  ungültige Bereiche, opake HTML-Fragmente und UTF-16-/CRLF-Orte.
- Ressourcensuite: 58 Qt-Prüfungen einschließlich einer unabhängigen
  Quellerweiterung in Includes, CSS-Vorgaben, relativen Bild-/Linkzielen,
  CSS-Ressourcen, fehlenden/Host-Ressourcen, Renderfehlern und neutraler versus ToyLisp-Syntax.
- Die bestehenden 26 Prüfungen der Auswertungssuite bleiben erfolgreich,
  einschließlich gespeicherter echter Berichtsformate, literaler Nutzdaten,
  Includes, Umbruch und Erhalt von Quellen/Undo/Sitzungszustand.
- Eigenständige Core+Render-Builds statisch und Shared: jeweils 5/5 CTest-Suiten,
  ohne Archive/Sessions/QuaZip. Externe Unterklassen werden sowohl aus dem
  Quellbaum als auch nach Installation und Prefix-Verschiebung gebaut und benutzt;
  jeder öffentliche Header wird einzeln kompiliert.
- Core-only ohne QtGui-/QuaZip-Suche: 3/3 Suiten. Beide vollständigen
  ToyLisp-Builds einschließlich CLion und alle 26 Root-CTest-Suiten bestanden.

Die 1.4-Matrix bleibt der historische Kernel-Nachweis mit Render OFF. Windows,
macOS und Qt 6 sind weiterhin nicht geprüft; diese Etappe ergänzt keine manuelle
Desktop-Abnahme.
