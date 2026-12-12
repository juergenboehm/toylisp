# ToyLisp für das Sanskrit-Studium

ToyLisp ist ein Desktop-Texteditor für Sanskrit-Texte, Notizen und
Analyseergebnisse. Das Programm schlägt Wörter nach, untersucht Verse grammatisch
und bearbeitet markierte Textstellen mit Python-Makros. Einzelne Texte bleiben
gewöhnliche UTF-8-Dateien; mehrere Tabs, Suchen/Ersetzen, Textzoom und ein
zuschaltbarer Zeilenumbruch helfen beim Lesen.

## Texte und Materialien in einer Arbeitsmappe bündeln

**File → New MultiDocument** legt eine Arbeitsmappe an. Sie enthält
anfangs **main.txt** und **style.css** und wird als normale ZIP-Datei gespeichert.
Einfache Texttabs lassen sich daneben wie bisher verwenden.

Die eigene Toolbar der Arbeitsmappe bietet **New file…**, **Import files…**,
Umbenennen, Ersetzen, Löschen und Export. **Files** zeigt alle enthaltenen
Dateien. Die Auswahlliste oder ein Doppelklick öffnet den passenden Editor;
Texte, HTML und CSS verwenden denselben vollständigen ToyLisp-Editor. Makros und
Auswertungen aus der Haupttoolbar wirken auf den gerade sichtbaren Subeditor.
Bilder lassen sich betrachten und ersetzen; Audio wird vorerst nur verwaltet.

**Use as main document** bestimmt einen Text oder eine HTML-Datei als
Hauptdokument; **Overall view** zeigt die Gesamtansicht. Gewöhnlicher Text wird
in Absätze zwischen Leerzeilen aufgeteilt und automatisch umbrochen. Vorhandene
Versanalysen zeigen Padapāṭha und Grammatik als fließende Absätze und die
Wörterbucheinträge als Tabelle, ohne erneute Online-Abfrage. HTML-Ergänzungen und
CSS gestalten die Ansicht.

Relative Verweise binden weitere Textdateien ein, ausgehend von der aktuellen
Quelldatei:

```html
<include href="kapitel/vers.txt">
```

`<markdown>…</markdown>` kennzeichnet Markdown-Bereiche.
`<lines>…</lines>` erhält die eingegebenen Zeilenumbrüche, etwa bei Versen.
Fehlt eine referenzierte Datei, erklärt der **Output** den Fehler; die letzte
gute Gesamtansicht bleibt sichtbar. **Files** bleibt zur Reparatur erreichbar.

Die Hauptaktionen **Save** und **Save As** speichern die ganze Arbeitsmappe.
**Export selected file…** schreibt nur die ausgewählte enthaltene Datei heraus.
Die gebogenen lokalen Pfeile machen Dateiaktionen rückgängig beziehungsweise
wiederholen sie; **Ctrl+Z** bleibt Text-Undo. **Back/Forward** auf der
Haupttoolbar bedienen dagegen den Linkverlauf. **Navigation → Objekt
bearbeiten** öffnet die Quelle der aktuellen Inhaltsansicht.

Beim Schließen merkt sich ToyLisp die aktive Seite, Lesestelle, Auswahl, Zoom
und den Umbruch lokal. Das ZIP enthält die Quellen und Ressourcen; reine
Ansichtseinstellungen verändern es nicht. Nach erneutem Öffnen beginnen
Undo-Historien und Linkverlauf frisch. **Discard** stellt keine ungespeicherten
Inhalte aus diesen Einstellungen wieder her.

Details und ein reproduzierbares Beispiel stehen im
[Abnahmeprotokoll zur Arbeitsmappe](docs/multidocument/acceptance.md).

## Wörter nachschlagen

Bei ausgewähltem Makro **sanskrit_lookup** startet **Return direkt hinter
`==macro`** eine Wortsuche, beispielsweise für diesen Block:

```text
>>
गच्छति
==macro
```

ToyLisp fragt die Kölner Sanskrit-Dienste ab und fügt das Ergebnis darunter ein,
abgeschlossen durch `##`. **Sanskrit → Result Language** bietet das deutsche
Petersburger Wörterbuch (PWG) oder das englische Monier-Williams (MW) zur Auswahl.
Neben dem eingegebenen Wort werden mögliche Grundformen und Wurzeln gesucht:
`गच्छति` kann so zu `गम्`, `रामेण` zu `राम` führen. Die gefundenen Stichwörter
stehen jeweils vor ihren Bedeutungen.

Diese Suche benötigt Internet und erwartet **ein einzelnes Devanagari-Wort**.
Sandhi und Komposita zerlegt sie nicht: Für `वसुधैव` sind hier getrennte Suchen
nach `वसुधा` und `एव` erforderlich. Vokallänge und Schlussvirāma sind wesentlich.
Die Ausgabe ist ein gekürzter Wörterbuchauszug; ein fehlender Treffer beweist
nicht, dass eine Form falsch ist.

## Verse und Sätze untersuchen

Das Makro **sanskrit_verse** analysiert mit derselben Bedienung längere Texte:

```text
>>
कर्मण्येवाधिकारस्ते मा फलेषु कदाचन
==macro
```

ToyLisp übermittelt den Text in IAST an den Online-Dienst Dharmamitra. Die Ausgabe
enthält eine Wortzerlegung (Padapāṭha), Grundformen und grammatische Angaben sowie
kurze **PWG- oder MW-Bedeutungen**, entsprechend **Sanskrit → Result Language**.
Auch IAST ist als Eingabe möglich. Das eignet sich zum Vergleichen mit der eigenen
Analyse; eine zusammenhängende Übersetzung gehört bisher nicht zu diesem
Evaluator. Ergebnisse bleiben als bearbeitbarer Text im Dokument und lassen sich
mit eigenen Übersetzungsversuchen und Fragen für den Unterricht ergänzen.

### Eine vollständige Analyse in zwei Ansichten

Das Beispiel **यथा वृक्षस्तथा फलम्** zeigt eine gespeicherte Analyse vollständig:
den Ausgangstext, Padapāṭha, Grammatik und alle vier MW-Einträge.

![Vollständige Sanskrit-Analyse im Texteditor mit Padapāṭha, Grammatik und allen vier MW-Einträgen](docs/images/verse-analysis-editor.png)

*Im Texteditor bleibt die gesamte Analyse gewöhnlicher, bearbeitbarer Text.*

![Dieselbe vollständige Sanskrit-Analyse in der Gesamtansicht mit allen vier MW-Einträgen als HTML-Tabelle](docs/images/verse-analysis-table.png)

*Die Gesamtansicht gestaltet dieselben Ergebnisse als übersichtliche HTML-Tabelle.*

Das [gespeicherte Textbeispiel](docs/examples/verse-analysis.txt) lässt sich direkt
in ToyLisp öffnen. Nach dem Import in eine Arbeitsmappe legt **Use as main
document** das Beispiel als Haupttext fest; **Overall view** zeigt die
Tabellenansicht. Dabei erfolgen keine neuen Online-Abfragen; die vorhandenen
Bedeutungstexte und Auslassungszeichen bleiben erhalten.

**Macros → Python Interpreter…** speichert den vollständigen Pfad zum
Python-3-Interpreter. Die beiden Sanskrit-Makros benötigen keine zusätzlichen
Python-Pakete. Mit **Macro** als Standard-Evaluator genügt statt `==macro`
auch `==`.

Zum Vergleichen bleiben `==sanskrit` und `==sanskrit-verse` aktiv: Sie verwenden
weiterhin den bisherigen C++-Durchlauf, unabhängig von der Makro-Auswahl.
Die alte Wortsuche benötigt kein Python; die alte Versanalyse liefert stets
englische MW-Bedeutungen und benötigt diese Pakete:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install requests indic-transliteration
```

Für diese Umgebung ist unter **Macros → Python Interpreter…** der vollständige
Pfad zu `.venv/bin/python` vorgesehen. Ein bereits gespeicherter Interpreter bleibt
beim Umzug der Einstellung erhalten.

## Eigene Python-Makros

**Run Macro** wendet das in der Werkzeugleiste ausgewählte Makro auf markierten
Text an.
Das mitgelieferte **devanagari_iast** fügt unter jeder geeigneten Devanagari-Zeile
eine IAST-Zeile ein, etwa `रामः` → `rāmaḥ`. Gemischte Zeilen mit lateinischen
Buchstaben oder ASCII-Ziffern bleiben unverändert. Die Umschrift erfolgt lokal.

Zusätzliche Makros liegen als `.py`-Dateien in `src/macro/python/`. Sie erhalten
die Auswahl als String und geben den Ersatztext als String zurück. Beispielsweise
wandelt `nur_iast.py` die Auswahl unmittelbar in IAST um:

```python
from indic_transliteration import sanscript


def macro(txt):
    return sanscript.transliterate(txt, sanscript.DEVANAGARI, sanscript.IAST)
```

Damit lassen sich Vokabellisten formatieren, Texte bereinigen oder Lernhilfen
erzeugen. Beim Öffnen der Auswahlliste erscheinen neue Makros; Änderungen am
Makrocode gelten beim nächsten Aufruf **ohne Neubauen der Anwendung**.
Die Auswahl wird in einem rückgängig machbaren Schritt ersetzt.

Der Python-Prozess bleibt zwischen Aufrufen bestehen. Gemeinsame Initialisierung,
etwa für einen API-Client, kann in `src/macro/macro_runtime.py` stehen und explizit
importiert werden. Nach einem Neustart über **Actions → Restart Macro Interpreter**
werden Änderungen an diesem Modul oder importierten Helfern beim nächsten Aufruf
geladen. Rückgängig stellt Text wieder her, aber keinen Python-Zustand und keine
externen API-Aufrufe.

Per Makro lassen sich auch weitere Sprachmodelle für Übersetzungsentwürfe oder
Grammatikfragen einbinden. Zusätzliche Pakete, Dienste und gegebenenfalls
Zugangsdaten hängen vom verwendeten Makro und seinen Imports ab. Bei einem
Cloud-Dienst wird der Text dorthin übertragen. Grammatik und Wörterbuch dienen
zur fachlichen Prüfung solcher Vorschläge.

## Übersetzen, analysieren und Glossare mit Gemini ergänzen

Vier mitgelieferte Python-Makros verwenden Gemini für deutsche
Übersetzungsentwürfe, ausführliche Analysen und die Aufbereitung von Lernmaterial:

| Makro in der Werkzeugleiste | Angeforderte Ausgabe |
| --- | --- |
| **gemini-translate-text** | Eine wörtliche und eine sinngemäße deutsche Übersetzung. |
| **gemini-analyze-text** | Soweit möglich aufgelöste Sandhi-Verbindungen, Wörter in Devanagari und IAST, grammatische Formen, beide Übersetzungen und Erläuterungen zu grammatischen Besonderheiten. |
| **gemini-make-glossar** | Devanagari und ergänzte IAST-Diakritika für Glossarzeilen mit führendem `:`; die vorgegebenen deutschen Glossen sollen erhalten bleiben. |
| **gemini-make-verb-glossar** | Verbeinträge mit Devanagari und IAST, Verbklasse, dritter Person Singular Präsens und Partizip der Vergangenheit sowie den vorgegebenen Bedeutungen. |

**Run Macro** verarbeitet die aktuelle Textauswahl mit dem gewählten Makro.
Dieselben Makros lassen sich in Auswertungsblöcken über `==macro` aufrufen.
Alle vier geben den ursprünglichen Eingabetext zusammen mit der Gemini-Antwort
zurück. So bleiben Ausgangsmaterial und Ergänzungen nebeneinander erhalten.
Die Prompts verlangen derzeit deutsche Antworten, unabhängig von der
Wörterbuchauswahl unter **Sanskrit → Result Language**.

### Übersetzungen und grammatische Analysen

Für einen Satz wie **यथा वृक्षस्तथा फलम्** fordert **gemini-translate-text** eine
nahe am Wortlaut bleibende und eine flüssige deutsche Übersetzung an.
**gemini-analyze-text** verlangt zusätzlich eine Aufschlüsselung der Wörter,
ihrer Formen und grammatischen Zusammenhänge. Der Prompt bittet darum, unsichere
Analysen zu kennzeichnen. Ausgangstext und Antwort bleiben zusammen mit
Lektürenotizen in einer gewöhnlichen Textdatei oder im Subeditor einer Arbeitsmappe.

### Vom einfachen Glossar zur Sanskrit-Lernliste

Das [beigefügte Glossarbeispiel](docs/examples/gemini-glossaries.txt) enthält
Eingaben und gespeicherte Antworten für beide Glossarmakros. Die Wortliste
beginnt mit einfachen lateinischen Schreibungen und deutschen Bedeutungen:

```text
: aranyam Wildnis, Dunkelheit
: ullukah Eule
```

Die gespeicherte Antwort von **gemini-make-glossar** ergänzt die Sanskrit-Schrift
und die diakritischen Zeichen:

```text
अरण्यं : araṇyaṁ Wildnis, Dunkelheit
उल्लूकः : ullūkaḥ Eule
```

### Verbglossare

Für Verben enthält die Vorlage zusätzlich Klasse und Präsensform.
**gemini-make-verb-glossar** ergänzt im Beispiel aus
`: /gam (I gacchati) vi gehen` den Eintrag:

```text
गम् ( गच्छति - गत ) /gam (I gacchati - gata-) vi gehen
```

Der Schrägstrich markiert den Beginn der Wurzel. Präsensform und Partizip
erscheinen jeweils in Devanagari und IAST; Verbklasse und deutsche Bedeutung
bleiben Teil des Eintrags.

![ToyLisp mit ursprünglichem Verbglossar und Gemini-Ergänzungen in Devanagari und IAST samt zusätzlichen Verbformen](docs/images/gemini-verb-glossary.png)

*Eine gespeicherte Verbglossar-Sitzung aus dem beigefügten Beispiel. Die vollständige
Textdatei enthält auch das allgemeine Glossar; Bild und Text zeigen die erhaltenen
Modellantworten.*

### Python-Umgebung und Gemini-Zugang

Das gemeinsame Runtime-Modul importiert derzeit die Python-Pakete **google-genai**
und **ollama**. Eine passende Umgebung lässt sich so vorbereiten:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install google-genai ollama
```

**Macros → Python Interpreter…** wählt diese Umgebung über den vollständigen Pfad
zu `.venv/bin/python`. Der Gemini-Zugang wird über `GEMINI_API_KEY` oder
`GOOGLE_API_KEY` in der Startumgebung der Anwendung bereitgestellt. Der gemeinsame
Client bleibt zwischen Aufrufen verfügbar. Prompts und Modellauswahl stehen in
den jeweiligen Makrodateien; Änderungen am gemeinsamen Runtime-Modul werden nach
**Actions → Restart Macro Interpreter** wirksam. Weitere Details enthält die
[technische Referenz](docs/development.md#gemini-translation-analysis-and-glossaries).

Gemini-Aufrufe übertragen den ausgewählten Text an den Google-Dienst.
Übersetzungen, Analysen und ergänzte Formen sind Entwürfe für die Prüfung anhand
von Grammatik und Wörterbuch. Die gespeicherten Beispiele veranschaulichen den
Arbeitsablauf und sind keine fachlich korrigierte Musterlösung.

## Qt, C++, GitHub und Linux

Die Anwendung ist in **C++17** geschrieben; **Qt5 Widgets** liefert die grafische
Oberfläche. Eigene Python-Makros erfordern keine C++- oder Qt-Kenntnisse.
Linux ist die bisher erprobte Plattform; Windows-Unterstützung ist vorgesehen,
aber noch nicht verifiziert. Trotz des Namens ist Lisp noch nicht in den Editor
integriert.

Auf [GitHub](https://github.com/juergenboehm/toylisp) liegen Quellcode und
Projektdokumentation. Git erstellt eine lokale Kopie; auf GitHub lassen sich
auch Fehler melden und Änderungen als Pull Request vorschlagen.
Der Build benötigt Git, einen C++17-Compiler (auf 64-Bit-Linux auch einen
C11-Compiler für das separate Lisp500), CMake ab 3.16, Qt5 ab 5.15.13 mit
Widgets/Network und Qt Test, QuaZip ab 1.4 für Qt5, zlib- und
utf8proc-Entwicklungsdateien sowie pkg-config. Diese Abhängigkeiten müssen
vor dem CMake-Aufruf installiert sein; der Build lädt sie nicht automatisch herunter.
Für die Symbole in der Werkzeugleiste wird das Qt-SVG-Plugin benötigt.
Die [Anleitung zu den Build-Abhängigkeiten](docs/multidocument/dependencies.md)
erklärt insbesondere die Einrichtung von QuaZip.

```bash
git clone https://github.com/juergenboehm/toylisp.git
cd toylisp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/toylisp
```

CMake bereitet den Bau vor, der Compiler erzeugt die Anwendung und CTest führt
die Offline-Tests aus. Für Qt- oder QuaZip-Installationen außerhalb der üblichen
Systempfade lässt sich beim ersten CMake-Aufruf die Option
`-DCMAKE_PREFIX_PATH="/pfad/zur/Qt5-Installation;/pfad/zu/quazip-qt5"` ergänzen.
Für ein eigenes zlib-Präfix kann zusätzlich `-DZLIB_ROOT=/pfad/zur/zlib` nötig sein.
Für Online-Abfragen muss auch die TLS-Unterstützung der Qt-Installation passen.
Das Quellverzeichnis für die Makros bleibt am konfigurierten Ort verfügbar; nach
einem Umzug muss die Anwendung neu konfiguriert und gebaut werden. Eine knappe
englische Übersicht steht in der [README](README.md), ausführliche Angaben zu
Makros, Verhalten und Entwicklung in der [technischen Referenz](docs/development.md).
