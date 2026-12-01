# MultiDocument: Bilder und übrige Ressourcen

Seit [2.5](widgets.md) gehören der öffentliche ImageDecoder zur Render- und
ImageView zur Widgets-Bibliothek. Die folgenden Grenzen gelten unverändert.

Stand: 29. November 2026. M11 ist implementiert, ebenso die M12-Navigation und
die M13-Wiederherstellung und die [M14-Gesamtabnahme](acceptance.md). Die einfachen
Medienfunktionen aus M06 und die eingebetteten Bilder aus M08/M10 bilden die
Grundlage; M11 vereinheitlicht die Bildprüfung und vervollständigt die Bedienung.

## Ausprobieren

1. Über **Import files** ein Bild übernehmen und in der Objektauswahl oder per
   Doppelklick öffnen. Die Bildansicht zeigt internen Pfad, Format und Pixelmaße.
   Das Bild erscheint in Originalgröße, bei Bedarf mit Scrollleisten.
2. **Replace file** in der lokalen Toolbar ersetzt das ausgewählte Objekt.
   Pfad und Objekt-ID bleiben erhalten. Die neue Version erscheint unmittelbar
   in der geöffneten Bildansicht; beim Aufrufen der Gesamtansicht wird auch das
   eingebettete Bild erneuert.
3. **Dateiaktion rückgängig** und **Dateiaktion wiederholen** schalten zwischen
   den Versionen um. Der vorherige Bildbetrachter samt Scrollposition bleibt
   für die Historie erhalten. Ein normaler Objektwechsel decodiert ihn nicht neu.
4. Für ein eingebettetes Bild im Hauptdokument zum Beispiel
   `<img src="images/bild.png">` verwenden. Die Pfadauflösung richtet sich
   weiterhin nach der jeweiligen Quelldatei; siehe [Ressourcen](resources.md).

Defekte oder nicht unterstützte Bilder führen zurück in die Dateiansicht.
Die Datei bleibt ausgewählt; eine sichtbare Meldung erklärt den Fehler.
Exportieren und Ersetzen bleiben möglich. Bei einem fehlgeschlagenen Neubau
der Gesamtansicht bleibt deren letzter guter Stand sichtbar. Fehler werden über
die bestehenden Diagnosewege ins Output-Fenster gemeldet. Nach Reparatur oder
Datei-Undo funktionieren beide Ansichten wieder.

Audio und unbekannte Dateitypen werden beim Öffnen in der **Dateiansicht**
ausgewählt. Dort lassen sie sich umbenennen, ersetzen, löschen, wiederherstellen
und exportieren. Es gibt keinen Audioplayer, keine Ausführung und keine neuen
Qt-Multimedia-Abhängigkeiten. Die Bytes werden beim Speichern, Öffnen und Export
unverändert übernommen, auch bei Nullbytes oder ungültigen UTF-8-Folgen.

## Gemeinsame Bildprüfung

`ImageDecoder` unter `libs/multidocument/src/render/` ist eine widgetfreie
QtGui-Komponente. Paketauflösung und Einzelbildansicht verwenden dieselbe
Implementierung mit QImageReader auf einem Speicherpuffer. Unterstützung und
Formatbestimmung kommen von den installierten Qt-Bildplugins, unabhängig von
der internen Dateiendung. Die Ansicht zeigt das gelieferte statische Bild;
Animationssteuerung oder Bildbearbeitung sind nicht Bestandteil dieser Stufe.

Die bisherigen M08-Grenzen gelten nun in beiden Ansichten:

- Bis zu 32 Mi Pixel je Bild und 64 Mi decodierte Pixel pro Paketkandidat.
  SVG-Rastereinbettungen zählen mit. Der Einzelbildbetrachter verwendet dieselben
  Grenzen für sein Bild. Abmessungen werden vor dem Decodieren geprüft.
- Selbstständiges SVG, lokale Fragmentreferenzen und eingebettete Rasterdaten
  sind möglich. Verknüpfte Dateien/URLs, DTDs, externe Stylesheets, verschachtelte
  SVG-Datenbilder und komprimiertes SVGZ werden vor dem QtSvg-Laden abgewiesen.
- Ein fehlgeschlagener Decode verändert weder den bisherigen Decoder-Ausgabewert
  noch die gespeicherten Objektbytes. Bildprüfung ist eine Anzeigeanforderung;
  ein defektes Bild bleibt als Objekt speicher- und exportierbar.

Das Modell und der Archivadapter bleiben QtCore-only. Es kommt keine neue
Bild- oder Multimedia-Bibliothek hinzu. SVG verwendet wie bisher das optionale
Qt-Bildplugin, das im lokalen Kit vorhanden ist.

## Lebensdauer und Anzeigezustand

`ImageView` unter `libs/multidocument/src/widgets/` enthält die Metadatenzeile und einen
QScrollArea-Bildbetrachter. Wie die Quelleditoren hängt er über ObjectView an
einer Inhaltsversion. Ersetzen erzeugt eine neue Version; Datei-Undo stellt
die vorherige Ansicht wieder her. Wird ein Datei-Redo-Zweig verworfen, werden
auch seine nicht mehr benötigten Bildwidgets freigegeben. Umbenennen passt nur
die Pfadanzeige an und schreibt keine textuellen Referenzen um.

Die Bildansicht ist schreibgeschützt und besitzt keinen aktiven Texteditor.
Globale Text-/Makroaktionen bedienen deshalb keine versteckte Auswahl. Der
Gesamt-View behält seinen eigenen Kandidaten und seine Ressourcen; Einzelbilder
und eingebettete Bilder teilen keine veränderliche Anzeigeinstanz.

Scrollen und Betrachten verändern weder Quellen noch Revision, Historien oder
Speicherstatus. M13 ergänzt die [Wiederherstellung nach dem Schließen](display-state.md).
Navigation
von Links zu Bildern oder zur Dateiansicht ist mit M12 [implementiert](navigation.md).

## Nachweise

Die neue Suite `toylisp_multidocument_media_tests` hat 25 Prüfungen ohne Skips
bestanden. Sie prüft B01–B03, die
Medienanteile von U04 und den Audio-/Binär-Roundtrip von A01. Sie vergleicht echte
Bildpixel in beiden Ansichten, Ersetzen/Undo/Redo, Fehler mit Erhalt des letzten
guten Ergebnisses, verlustfreie Archivierung auch defekter Bilder, Format- und
Budgetgrenzen, SVG-Varianten, Dateiansicht und bytegleichen Medienexport.

`build/toylisp-multidocument-image-screenshot.png` zeigt die reale Bildansicht
im Offscreen-Test. Native Desktop- und Windows-Abnahme sind damit nicht behauptet.
