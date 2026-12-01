# MultiDocument: Includes und Paketressourcen

Stand: 29. November 2026. M08 ist implementiert. Die Komposition aus einem
MultiDocument-Wertsnapshot liefert jetzt einen aufgelösten, ressourcengeprüften
Qt-Kandidaten. Die sichtbare [Gesamtansicht und ihr Aktualisierungszyklus](views.md)
sind mit M10 angebunden.
M12 nutzt die vorbereiteten Linkreferenzen für die [Navigation](navigation.md);
Fragmente werden als bereits decodierte Komponenten in kanonische URLs eingesetzt.
2.1 hält den bisherigen Kandidaten über einen privaten Ergebnisadapter des
[Renderer-Vertrags](renderer-contract.md). Browser verwenden dessen geliehenes
QTextDocument und neutrale Referenzmetadaten; Katalog, Decoder und Prüfregeln bleiben
unverändert. Eine zusätzliche Prüfung hält Bildwerte nach Ende von Renderer und
Snapshot verwendbar; die Ressourcensuite hat jetzt 55 Qt-Prüfungen.

## Include und Herkunft

~~~html
<include href="chapters/einleitung.txt">
<include href="../anhang.html">
~~~

Includes lesen ausschließlich Text-/HTML-Objekte aus dem übergebenen Snapshot.
Jedes Objekt verwendet seinen eigenen Text-/HTML-Modus. Verschachtelte Includes
und mehrfaches Einbinden funktionieren; nur Wiederholung innerhalb der gerade
aktiven Kette ist ein Zyklus. Eine Fehlermeldung nennt Quellort und Dateikette.
Includes im Code werden weiterhin als Beispiele behandelt und laden nichts.

Ein gebundener Include-Knoten behält seine eigenen Quelldateien und deren
Originalpositionen. Relative Bild-/Linkreferenzen, Inline-CSS und eingebettete
Styles werden vor dem Zusammenfügen gegen ihren Ursprungsort aufgelöst.
Bei Markdown werden die tatsächlich erzeugten Bild-/Linkelemente geprüft,
bevor der Kandidat fertiggestellt wird. Referenzdefinitionen und Codebereiche
behandelt weiterhin der native Qt-Markdown-Parser.

Gewöhnliche Dateilinks prüfen nur die Existenz des Zielobjekts. Dessen Inhalt
wird dabei weder geparst noch komponiert; gegenseitige Links sind daher erlaubt.
Fragmente bleiben im Link erhalten. Eine Prüfung, ob ein Anker tatsächlich
existiert, ist nicht Teil dieser Dateiprüfung.

## Interne URLs

Jeder Bestand verwendet einen eigenen Namensraum:

~~~text
multidocument://<Dokument-UUID>/chapters/einleitung.txt#anker
~~~

Die URLs entstehen über QUrl, nicht durch Aneinanderhängen unkodierter Namen.
Unicode, Leerzeichen und kodierte Sonderzeichen bleiben eindeutig. Der Pfad
wird genau einmal URL-dekodiert und dann mit InternalPath aufgelöst.
Punktsegmente innerhalb des Bestands sind erlaubt; ein Ausbruch darüber hinaus
wird zurückgewiesen. Kodierte Punktsegmente werden genauso geprüft. Ein Name
mit einem wörtlichen Prozentzeichen bleibt von einer weiteren Dekodierung frei.

Referenzen müssen relativ sein oder bereits eine URL desselben Bestands bilden.
Absolute Host-Pfade, file-/qrc-/fremde Paket-URLs und externe Ressourcen werden
nicht geladen. Externe http-/https-/mailto-Links bleiben erhalten, ohne sie beim
Build zu öffnen. Interne URLs haben keine Query-Semantik; ein Fragezeichen im
Dateinamen wird als %3F geschrieben. Includes wählen ganze Dateien und nehmen
deshalb auch kein Fragment entgegen.

Diese Regeln betreffen den Ressourcentransport. Gewöhnliche HTML-Tags und CSS
erhalten weiterhin keinen Sanitizer oder zusätzlichen Konfliktvalidator.

## Styles und Bilder

Ausgewähltes CSS, verknüpfte Stylesheets und CSS-Importe werden aus dem Snapshot
gelesen. URL-Funktionen und importierte Stylesheets behalten den Pfad ihrer
CSS-Datei als Ursprung. Inline-CSS und Style-Blöcke beziehen sich auf das
zugehörige Text-/HTML-Objekt. Der Lexer berücksichtigt Kommentare, Zeichenketten,
Anführungszeichen und CSS-Escapes; ein Text wie content: 'url(beispiel)' ist
keine Ressourcenanforderung.

Verknüpfte Stylesheets werden in die gemeinsame Style-Reihenfolge eingebracht.
Importe und Selektorspezifität behandelt Qt; es wird kein zusätzlicher Vorrang
gegenüber stärkeren oder Inline-Regeln erzwungen. Zyklische CSS-Importe erhalten
Qt zufolge dessen einmalige URL-Verarbeitung; sie sind keine Include-Zyklen.
Wohlgeformte URL-Referenzen werden auch in ansonsten von Qt ignorierten
CSS-Eigenschaften auf Existenz geprüft.

Bilder werden vor Fertigstellung dekodiert und im Kandidaten gehalten.
Fehlende Dateien, ungeeignete Bild-/CSS-Typen, ungültiges UTF-8 oder nicht
dekodierbare Bilder verhindern einen erfolgreichen Neubau. Der letzte zuvor
erfolgreiche Kandidat bleibt unverändert.

Ein Bild darf höchstens 32 Mi Pixel besitzen, alle vorbereiteten Bilder
zusammen höchstens 64 Mi Pixel. Wiederholte Verwendung desselben Bildobjekts
zählt nur einmal. Eingebettete Rasterbilder in SVG zählen zum Gesamtbudget.

QtSvg kann selbst Host-Dateien für Bildreferenzen und XML-Stylesheets lesen.
Der Paketadapter prüft SVG deshalb vor dem Decodieren. Selbstenthaltene SVGs
mit Formen, lokalen Fragmentreferenzen und eingebetteten Rasterbildern sind
möglich. Verknüpfte SVG-Assets, DTDs, XML-Stylesheet-Verknüpfungen, eingebettete
weitere SVGs und SVGZ werden in dieser Stufe erklärt zurückgewiesen. Die
ursprünglichen Objektbytes bleiben unverändert verwaltbar/exportierbar.

## Eigentum und Fehler

PackageResolver bereitet Knoten, Referenzen und PackageResources vor.
PackageResources besitzt die benötigten Bild-/CSS-/übrigen Ressourcenwerte.
CandidateDocument hält den Katalog über eine gemeinsame konstante Referenz.
Es hängt nach dem Build weder von der Sitzung noch von einem offenen ZIP-Gerät
oder dem temporären Resolver ab.

Gleiche Dateinamen in verschiedenen Beständen sind durch die Dokument-UUID
getrennt. Auch verschiedene Kandidaten desselben Bestands besitzen eigene
Ressourcenwerte: Ein alter Kandidat zeigt nach Bildersatz weiter seinen
damaligen Stand. Breitenänderung und spätes Qt-Nachladen greifen auf diesen
Katalog zu, niemals auf die Quelldateien des Hosts.

RenderCandidate enthält die aufgezeichneten Referenzen mit Art, Objekt-ID,
URL und Quellort. Das unterstützt später die Abhängigkeiten und Navigation.
packageValidated kennzeichnet den erfolgreichen Snapshot-Build. Nicht bekannte
Qt-Anforderungen werden weiter erfasst; der Bild-Fallback kann nicht selbst auf
Dateien ausweichen. Der Snapshot-Build weist solche Anforderungen als Fehler
zurück.

Fehler nennen möglichst die konkrete Referenz in der Originalquelle.
Für vom Qt-Markdown-Parser erzeugte Elemente wird die zugehörige Referenz im
ursprünglichen Markdown-Bereich gesucht; bei nicht eindeutiger Zuordnung bleibt
der Bereich die Herkunft. Das ist keine zeichenexakte Umkehrabbildung des
generierten HTML.

Aktive Include-Ketten und Stylesheet-Importketten sind auf jeweils 64 Dateien
begrenzt, expandierte Knoten auf 250.000 und die kombinierte Bereichstiefe auf 128.
Wiederholte Includes zählen mit zum bestehenden Quellzeichenbudget. Überschreitung
führt zu einem Fehler statt zu unvollständiger Ausgabe.

Die Einzelquellen-Überladung von Composer ohne Bestand bleibt eine M07-Vorschau:
Sie kann keine Paketdateien auflösen und trägt nicht packageValidated. Für
veröffentlichbare Paketkandidaten ist die Snapshot-Überladung zu verwenden.
Der Veraltet-Zustand im Widget und das Beibehalten eines sichtbaren alten Views
werden seit M10 im OverallView geführt. Das ZIP-Format bleibt unverändert.

## Prüfung

M11 verwendet denselben widgetfreien ImageDecoder für Paketbilder und
[Einzelbildansichten](media.md). SVG-Prüfung und Pixelbudgets gelten damit
einheitlich; der Archivadapter interpretiert Bildbytes weiterhin nicht.

toylisp_multidocument_resource_tests ergänzt die bestehende Sprachsuite mit
54 Prüfungen: I01–I05, Ressourcenherkunft in C02 und transaktionaler Fehlererhalt
als Kandidatenanteil von R02. Geprüft sind tatsächliche Bildpixel/Qt-Formate,
Include-/Importketten, Markdown, Dateinamen und Kodierung, Fehlerpositionen,
getrennte Lebensdauer, Dateiumbenennung/-löschung/-ersatz mit Undo und
blockierter Host-Dateizugriff. Die vorhandenen Sprach-/Editor-/Makrotests laufen
weiter.

build/toylisp-multidocument-resources.png ist eine erzeugte und gesichtete
Darstellungsprobe, keine bereits freigeschaltete GUI-Gesamtansicht.
