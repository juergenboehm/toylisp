# MultiDocument: Formatvertrag Version 1

Stand: 29. November 2026. M01 implementiert Metadaten, Minimalmodell und
Validierung; M02 ergänzt ZIP-Lesen/-Schreiben und atomare Archiv-Roundtrips.
M03 ergänzt die getrennte QtGui-[Sitzungsschicht](sessions.md).
Die Oberfläche folgt später. Siehe [Spezifikation](README.md) und
[Umsetzungsplan](implementation-plan.md).

## Manifest

Das UTF-8-JSON-Objekt liegt im reservierten Wurzeleintrag `manifest.json`.
Das begleitende [JSON-Schema](manifest-v1.schema.json) beschreibt seine Struktur.
Die Anwendung validiert selbst mit QtCore und lädt dazu kein Schema aus dem Netz.

```json
{
  "format": "toylisp-multidocument",
  "version": 1,
  "documentId": "10000000-0000-4000-8000-000000000001",
  "mainObjectId": "20000000-0000-4000-8000-000000000001",
  "styleSheetObjectId": "30000000-0000-4000-8000-000000000001",
  "objects": [
    {
      "id": "20000000-0000-4000-8000-000000000001",
      "path": "main.txt",
      "type": "text"
    },
    {
      "id": "30000000-0000-4000-8000-000000000001",
      "path": "style.css",
      "type": "css"
    }
  ]
}
```

Alle gezeigten Felder sind Pflichtfelder. Unbekannte Felder, unbekannte
Objekttypen und andere Formatkennungen/-versionen werden zurückgewiesen, damit
Metadaten nicht still verloren gehen. Feldreihenfolge und JSON-Whitespace sind
unerheblich. Die Objektliste behält ihre Reihenfolge.

IDs sind kanonische UUIDs: Kleinbuchstaben, Bindestriche, keine Klammern,
keine Null-UUID. Neue Bestände und neue Objekte erzeugen neue IDs. Objekt-IDs
sind innerhalb eines Bestands eindeutig. Kopieren des Wertmodells erhält seine
IDs für Snapshots; es erzeugt kein neues logisches Dokument.

`mainObjectId` und `styleSheetObjectId` sind entweder `null` oder eine
vorhandene Objekt-ID. Das Hauptobjekt hat Typ `text` oder `html`, das
Stylesheet Typ `css`. Ein Bestand ohne Auswahl, auch eine leere Objektliste,
ist als Metadatenzustand gültig. Die spätere Komposition meldet einen fehlenden
Einstieg. Lösch-/Undo-Kommandos müssen ihre Auswahlen entsprechend verwalten.

| Typ | Bedeutung |
| --- | --- |
| text | Textobjekt für die ToyLisp-Textsprache |
| html | HTML-Textobjekt |
| css | Stylesheet-Quelltext |
| image | Bilddaten |
| audio | Audiodaten, in dieser Stufe nur verwaltet |
| binary | Sonstige unverändert erhaltene Daten |

Der Typ ist explizite Metainformation. Die spätere Dateiverwaltung ordnet beim
Anlegen/Importieren die passenden Typen zu. Die minimale M01-Operation
`renameObject` ändert nur den Pfad und erhält ID, Typ und Bytes; sie ist noch
keine Dateiaktion mit Undo.

Payload-Bytes liegen nicht im Manifest, sondern im ZIP unter dem
jeweiligen Pfad. Der Parser prüft keine Include-, HTML- oder CSS-Inhalte.
Eine noch zu korrigierende Inhaltsreferenz macht daher nicht das Manifest
ungültig. Fehlende tatsächliche Archiv-Objekte werden dagegen beim Laden geprüft.

## Archivvertrag und I/O

Ein reguläres ZIP enthält genau das Manifest und je einen Dateieintrag für jedes
darin beschriebene Objekt. Zusätzliche Dateien, fehlende Payloads, doppelte
Einträge und Datei-/Verzeichniskollisionen sind Fehler. Explizite, leere
ZIP-Verzeichniseinträge sind optional, müssen aber Eltern vorhandener Dateien
sein. Eigenständige leere Verzeichnisse werden zurückgewiesen, da sie im
Wertmodell keine Repräsentation haben. Einträge werden niemals auf das lokale
Dateisystem entpackt.

Namen müssen gültiges UTF-8 sein und die kanonischen Pfadregeln erfüllen.
Gespeicherte und Deflate-komprimierte Einträge werden gelesen, auch mit
ZIP64-Headern. Verschlüsselte, aufgeteilte Archive, symbolische Links und andere
Spezialdateien werden zurückgewiesen. Selbstentpackende Präfixe werden nicht
unterstützt. Der Writer erzeugt ein gewöhnliches ZIP mit UTF-8-Namen,
Deflate-Kompression und ohne ZIP64, da alle Ausgabegrößen unter dessen Schwelle
liegen. Zeitstempel, Dateirechte und ZIP-Kommentare sind keine
MultiDocument-Metadaten und werden nicht unverändert erhalten.

`ArchiveStore::load` prüft zunächst Eintragsnamen, Typen und deklarierte Größen,
danach Manifest, tatsächliche Payloadgrößen und CRCs aller Einträge. Gelesen wird
in begrenzten Blöcken; überlange Daten werden nicht still gekürzt. Erst der
vollständig gültige Kandidat ersetzt den übergebenen Bestand.
`MultiDocument::fromManifest` stellt dafür Metadaten und Bytes ebenfalls
transaktional zusammen.

`save` schreibt einen konsistenten Wert-Snapshot einschließlich aller
Objektbytes und des Manifests. QuaZip schließt und prüft das ZIP vor dem
expliziten atomaren Commit. Die Standardimplementierung des austauschbaren
`AtomicOutput`-Vertrags verwendet `QSaveFile` mit ausgeschaltetem direktem
Schreib-Fallback. `exportObject` schreibt die Bytes des gewählten Objekts ebenso
atomar. Fehler und optionale Abbruchprüfungen erhalten bestehende Ziele;
fehlgeschlagene neue Dateien bleiben nicht als Teilarchive zurück.

Der Adapter ist synchron und kennt weder den aktuellen Archivpfad noch einen
Clean-/Dirty-Marker oder Text-Undo. Speichern unter ist ein Aufruf mit anderem
Zielpfad. Die Sitzungsschicht aktualisiert Pfad und Speicherstatus erst nach
Erfolg und stellt zuvor den autoritativen Textstand bereit.
Speichern und Export mutieren das übergebene Modell nicht. Das Öffnen führt keine
Inhalte, Includes, Makros oder Evaluatoren aus; Quell-/Buildfehler entstehen erst
bei der späteren Komposition.

## Kanonische Objektpfade

- Relative Dateipfade mit `/` als Trenner; keine absoluten Pfade, Backslashes,
  Doppelpunkte, leeren Komponenten, `.`- oder `..`-Komponenten.
- Keine Kontrollzeichen oder ungültigen Unicode-Surrogatfolgen.
- `manifest.json` auf Wurzelebene ist reserviert, auch als Elternkomponente.
  `data/manifest.json` ist ein zulässiger Objektname.
- Kein doppelter Pfad und kein Objekt, das zugleich Verzeichnis eines anderen
  Objekts wäre: `data` und `data/file.txt` sind nicht gleichzeitig zulässig.
- Unicode und Leerzeichen bleiben unverändert. Es erfolgt keine automatische
  Unicode-Normalisierung oder Groß-/Kleinschreibungsanpassung. Pfade sind
  innerhalb des Bestands exakt und case-sensitive.

Dies sind Regeln für virtuelle Archivpfade. Sie garantieren nicht, dass jeder
Name auf jedem Host-Dateisystem exportiert werden kann. Windows ist unverifiziert.

## Relative Verweise

`InternalPath::resolve` bekommt einen gültigen Ursprungs-Objektpfad und einen
bereits URL-dekodierten Referenzpfad. URL-Schema, Query und Fragment werden
später im URL-/Vieweradapter getrennt; die Pfadfunktion dekodiert nicht nochmals.
Zeichen wie `#`, `?` und `%` können im tatsächlichen Objektnamen vorkommen.

Der Ausgangspunkt ist das Verzeichnis des Ursprungsobjekts. In Referenzen sind
`.` und `..` zulässig, solange sie innerhalb des Bestands bleiben. Ein leeres
Pfadstück der URL bezeichnet das Ursprungsobjekt selbst, etwa bei einem
Ankerlink. Ein Ergebnis, das ein Verzeichnis oder den reservierten Manifestpfad
bezeichnen würde, ist kein gültiges Objektziel.

Beispiele:

| Ursprung | Referenzpfad | Ergebnis |
| --- | --- | --- |
| chapters/start.txt | next.txt | chapters/next.txt |
| chapters/start.txt | ../images/tree.png | images/tree.png |
| start.txt | ./chapters/../next.txt | next.txt |
| start.txt | ../outside.txt | Fehler: außerhalb des Bestands |

Der Resolver prüft Pfadsemantik, nicht Existenz oder Include-Zyklen. Diese
Prüfungen liegen im Archivadapter beziehungsweise Composer.

## Grenzen

Die Grenzen stehen zentral in `libs/multidocument/include/multidocument/documentlimits.h`.
Es gibt keine stille Kürzung.

| Größe | Obergrenze einschließlich Grenzwert |
| --- | --- |
| Manifest als UTF-8-Bytes, inklusive übergebenem JSON-Whitespace | 1 MiB |
| Objektanzahl | 4096 |
| Optionale explizite ZIP-Elternverzeichnisse | 4096 |
| Einzelner Pfad oder übergebener Referenzpfad als UTF-8 | 1024 Bytes |
| Daten eines einzelnen Objekts | 64 MiB |
| Summe aller Objektdaten | 256 MiB |

Grenzen gelten gemeinsam: Nicht jede Kombination aus maximaler Pfadlänge und
maximaler Objektzahl passt in das Manifestbudget.
`Manifest::validate` prüft die Metadatenregeln;
`toJson`/`fromJson` prüfen zusätzlich das Manifest-Bytebudget.
`MultiDocument::validate` prüft serialisierbare Metadaten und Payloadbudgets.
Die Zahlen sind Implementierungsgrenzen dieser Stufe, keine zusätzlichen
Speicherformate oder Serialisierungsvorgaben für Binärdaten.

Parsing, Serialisierung und Modelländerungen lassen ihre Ausgabe beziehungsweise
den bestehenden Bestand bei Fehlern unverändert. Das Wertmodell liefert nur
konstante Objektzugriffe. Objektzeiger gelten bis zur nächsten Mutation;
langfristige Zuordnungen verwenden IDs.

## Darstellung und folgende Etappen

M13 ergänzt die [lokale Wiederherstellung](display-state.md) außerhalb des Archivs;
M12 ergänzt die [Navigation](navigation.md).
M10 ergänzt die [aufbereitete Gesamtansicht](views.md).
M07 ergänzt die [Einzelquellen-Komposition](render.md),
M08 die [Include-/Paketressourcenauflösung](resources.md) für Qt-Dokumentkandidaten.
M09 ergänzt [gespeicherte Auswertungen und Versberichte](evaluations.md).
Das Archiv speichert weiterhin die unveränderten Quelltexte, keine gerenderten Tabellen.
M05 bindet den Archiv-/Sitzungsvertrag über die globale Datei-UI und Dateiansicht
an; M06 ergänzt Texteditoren, Dateiverwaltung und Bildbetrachter.
