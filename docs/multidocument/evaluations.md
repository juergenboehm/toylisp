# MultiDocument: gespeicherte Auswertungen und Versberichte

Stand: 29. November 2026. M09 ist implementiert. Die Aufbereitung ist Teil des
Qt-Dokumentkandidaten; M10 veröffentlicht sie in der [sichtbaren Gesamtansicht](views.md).
Seit [2.2](source-extensions.md) ist die Erkennung die anwendungsseitige
ToyLispSourceExtension. ToyLispRenderer aktiviert sie ausdrücklich; der neutrale
Bibliotheksparser und Composer ohne Erweiterungen kennen diese Syntax nicht.
Seit [2.3](profiles.md) liefert SanskritProfile den separaten SanskritReportRenderer
für gespeicherte Ergebnisse und SanskritSourceExtension für unmarkierte Berichte.
ToyLispSourceExtension allein zeigt Ausgaben literal.

## Vollständige gespeicherte Blöcke

~~~text
>>
Eingabe
==evaluator
vorhandenes Ergebnis
##
~~~

Der Composer zeigt Eingabe und vorhandenes Ergebnis, lässt aber die drei
Steuerzeilen weg. Er ruft keinen Evaluator auf, startet keinen Makroauftrag und
fragt keine Wörterbücher oder anderen Provider ab.

Die Erkennung verwendet die vorhandene locateBlock-Funktion. Sie liegt jetzt
zusammen mit ihrem bisherigen Vertrag in der widgetfreien QtGui-Bibliothek
toylisp_editor_blocks. Der Editor nutzt weiterhin dieselbe Implementierung;
zusätzliche Positions-/Endmarker-Metadaten dienen nur der Darstellung.

Der schreibgeschützte Quellenindex traversiert QTextBlocks und akzeptiert nur
vollständige Blöcke mit Endmarker vor dem nächsten Eingabestart. Unvollständige
Blöcke bleiben im normalen Quellmodus sichtbar; es wird kein Ende weit hinter
dem nächsten Eingabeblock gesucht. Mehrere vollständige Blöcke funktionieren
unabhängig voneinander.

Der Kontextparser aktiviert diese Erkennung außerhalb literaler Bereiche.
Beispiele in HTML-pre/code, Markdown-Codebereichen, Kommentaren und Attributen
werden dadurch nicht zu Auswertungen. Ein erkannter vollständiger Block nimmt
seine Eingabe und sein Ergebnis als literale Daten auf, bevor die allgemeine
Markup-Verarbeitung dort eingreift. HTML-ähnliche Wörterbuchtexte oder
Include-Beispiele darin erzeugen deshalb weder Ressourcenladungen noch
Dokumentbefehle.

LF, CRLF, CR und Unicode-Zeilentrenner werden für die Anzeige berücksichtigt.
Quellbereiche behalten ihre ursprünglichen UTF-16-Offsets; CRLF wird über eine
Offsetszuordnung zurückgeführt. Text-/CSS-Quellen, Auswahl, Undo, Dirty-Status,
Dateihistorie und Sitzungsrevision bleiben unverändert.

## Sanskrit-Verse

Die bestehende C++-Verse-Ausgabe und die Python-Ausgabe für MW/PWG verwenden
dieselben Grundzeilen:

~~~text
Padapāṭha: रामः | रामम् | एव
Grammatik: rāmaḥ (Nom.Sg.m) | rāmam (Acc.Sg.m) | eva (Unspecified)
MW-Einträge:
  राम (rāma → rāmaḥ): erste ausgegebene Bedeutung; zweite Bedeutung …
~~~

Die Erkennung richtet sich nach dem gespeicherten Inhalt, nicht nach dem
momentan gewählten Evaluator oder Makro. Das funktioniert daher auch bei einem
gespeicherten ==macro-Block mit mittlerweile anderer Makroauswahl.

Padapāṭha und Grammatik werden als zwei unabhängige horizontale Absätze
dargestellt. Wortreihenfolge, Wiederholungen und Trennstriche bleiben erhalten.
Bei Grammatik werden die IAST-Form und die mitgelieferten Merkmale unterschieden.
Beide Absätze können selbständig umbrechen; es gibt keine fixen Wortspalten oder
mehrzeilig umfließenden Wortkästchen.

MW-/PWG-Einträge erhalten eine vertikale Tabelle mit Stichwort, gespeicherter
IAST-/Formzuordnung und vollständigem ausgegebenem Bedeutungstext. Ein Semikolon
innerhalb einer Bedeutung erzeugt keine neue Tabellenzeile. Eine bereits vom
Produzenten ausgegebene Ellipse bleibt sichtbar; der Composer kürzt nichts
zusätzlich und lädt keine weiteren Bedeutungen nach.

Dictionary-Zeilen werden nur mit ihrer vorhandenen Struktur aufgeteilt.
Wiederholte Wörter im Padapāṭha erzeugen keine zusätzlichen Wörterbuchzeilen.
Die bereits deduplizierten Lemmata und ihre gespeicherte erste Formzuordnung
bleiben so erhalten, wie sie ausgegeben wurden. Unspecified, _, leere oder
ungewohnte Merkmale werden nicht neu gedeutet oder ergänzt.

Dharmamitra-Hinweise, fehlende Stichwörter, fehlende Glossen, Lookup-Fehler und
sonstige Restzeilen bleiben an ihrer Stelle lesbar. Unbekannte Grammatikteile
werden unverändert gezeigt; nicht sicher zerlegbare Wörterbuchzeilen erhalten
eine Textdarstellung außerhalb der Tabelle. Ein Bericht ohne sicher erkennbare
Versstruktur bleibt vollständig als gewöhnliches Ergebnis sichtbar.

## Auswahlmakros ohne Blockmarkierungen

Ein Auswahlmakro ersetzt seinen Eingangstext unmittelbar durch den Versbericht.
Solche Berichte haben keine Steuerzeilen und werden ebenfalls aufbereitet.
Die Erkennung verlangt hierfür eine direkt aufeinanderfolgende Padapāṭha- und
Grammatik-Zeile sowie einen MW-/PWG-Abschnitt im selben Quellabsatz.

Der Bereich endet an einer Leerzeile, dem nächsten Eingabestart/Steuermarker,
einem neuen Verskopf oder einer Markup-/Codegrenze. Der folgende Absatz oder
schließende Bereichstag wird nicht mitgenommen. Hinweise/Restzeilen innerhalb
dieses Bereichs bleiben sichtbar. Eine fehlende ursprüngliche Eingabe wird nicht
erfunden. Auch diese Erkennung bleibt in literalen Codebereichen aus.

## Gestaltung und Grenzen

Die Vorgaben liegen im Qt-Default-Stylesheet, unterhalb des eingebetteten und
ausgewählten CSS. Unter anderem stehen diese Klassen zur Verfügung:

- evaluation, evaluation-input, evaluation-output;
- verse-result, verse-padapatha, verse-word, verse-separator;
- verse-grammar, verse-iast, verse-grammar-tags, verse-grammar-unparsed;
- verse-dictionary, verse-dictionary-header, verse-headword, verse-entry-label;
- verse-meaning, verse-dictionary-heading, verse-remainder.

Literaler Text bewahrt seine sichtbaren Zeilenumbrüche und Einrückungen über
white-space: pre-wrap. Die Regeln erzwingen weder eine zusätzliche CSS-Priorität
noch eine Schreibmaschinenschrift. Der Benutzer kann Schrift, Farbe und Abstände
im vorhandenen Stylesheet anpassen.

Die Eingabe wird nicht sprachlich korrigiert. Es entstehen keine Stammformen,
Grammatikangaben, kontextuellen Wortübersetzungen oder Satzübersetzungen. Die
einzige Datengrundlage ist die vorhandene Ausgabe. Ein unvollständiger oder
anders formatierter Bericht wird bewusst nicht mittels weitreichender
Heuristiken rekonstruiert.

## Nachweise

toylisp_multidocument_evaluation_tests prüft die M09-Anteile von V01–V04 und E04
mit 26 bestandenen Prüfungen ohne Skips: gespeicherte Grenzen und nächste Eingabe,
Zeilenenden/Quellpositionen, Codekontexte, beide Ausgabeformate mit MW/PWG,
Teilberichte und Fehler, lange Bedeutungen, Mehrfachblöcke, Bare-Reports,
Includes, CSS-Anpassung, unabhängiger echter Qt-Umbruch und Quellzustandserhalt.

Der bestehende Offline-C++-Vers-Test komponiert zusätzlich seine tatsächlich
erzeugte Ausgabe. Er prüft dabei unveränderte Request-Anzahl, Editorinhalt,
Cursor und Undo. Die vorhandenen Makro-, Sanskrit- und Blocktests laufen weiter.

build/toylisp-multidocument-evaluation.png ist eine erzeugte und gesichtete
Darstellungsprobe, kein Screenshot eines bereits freigeschalteten Gesamt-Views.
