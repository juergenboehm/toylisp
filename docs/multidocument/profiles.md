# MultiDocument: neutrale und Sanskrit-Profile 2.3

Stand: 1. Dezember 2026. **Etappe 2.3 ist implementiert.** Die allgemeine
Komposition enthält keine Sanskrit-Regeln mehr. ToyLisp wählt sein Profil
für Berichte, Absatzklassen und neue Dokumente ausdrücklich. Bestehende ZIPs
werden mit ihren eigenen Objektbytes geladen; ein Profil wird nicht in sie
hineingeschrieben.

## Bibliotheksvertrag

`multidocument/renderprofile.h` gehört zur optionalen QtGui-Komponente
`MultiDocument::Render` und enthält zwei allgemeine Typen:

| Typ / Feld | Aufgabe |
| --- | --- |
| `RenderProfile::sourceExtensions` | Geordnete Erweiterungen nach dem [2.2-Vertrag](source-extensions.md). |
| `RenderProfile::paragraphClassifier` | Optionaler besitzender Zeiger auf einen unveränderlichen `ParagraphClassifier`. |
| `RenderProfile::baseStyleSheet` | CSS-Vorgaben vor den eingebetteten und ausgewählten Benutzerstilen. |
| `RenderProfile::defaultFont` (seit 2.5) | Optionale Dokumentenschrift; ohne Vorgabe Qt-Default. |
| `ParagraphClassifier::classes(visibleText)` | CSS-Klassen für einen automatisch erzeugten Absatz liefern. |

Ein leeres Profil aktiviert weder Anwendungssyntax noch Schriftklassifikation
oder zusätzliche CSS-Vorgaben. Der Klassifikator erhält den bereits dekodierten
sichtbaren Text: Entities zählen als ihre Zeichen, Attribute nicht als Inhalt.
Die Komposition ermittelt diesen Text in einem abgetrennten CandidateDocument,
das keine Host-/Netzwerkressourcen laden kann. Zurückgegebene Klassen werden für
das HTML-Attribut escaped.

Die Regel gilt ausschließlich für automatisch erzeugte Absätze im Textmodus,
auch in eingeschlossenen Textobjekten. Explizite HTML-Absätze, HTML-Modus,
`<lines>` und Qt-Markdown behalten ihre eigene Gestaltung. Ohne Klassifikator
entfällt die zusätzliche Textextraktion. Profilkopien teilen ihre unveränderlichen
Erweiterungen/Klassifikatoren; die fertigen Ergebnisse brauchen sie danach nicht
mehr am Leben zu halten. Keine Sitzung, Widgets, Evaluatoren oder Makrojobs gehören
zum Profilvertrag.

Erweiterungs-CSS kommt zuerst, danach `baseStyleSheet`, danach eingebettete und
zuletzt die ausgewählten Benutzerstile. Qt behält Spezifität und Inline-Stile.
URLs/Imports aus Profilvorgaben werden bei Snapshot-Komposition relativ zum
gewählten Einstiegsobjekt geprüft. Erzeugtes HTML durchläuft weiterhin die
Paketprüfung ohne erneute Aktivierung der Quellsyntax.

Render benötigt weiter nur Core und QtGui. Der neue öffentliche Header erhöht
den Gesamtbestand mit allen vier Komponenten auf 20 Header; Core+Render hat 14.
Core, Archive und Sessions behalten ihre bisherigen Headerpfade. Qt 5.15.13,
Entwicklungsversion 0.1.0 und Manifestversion 1 bleiben die Grundlage.

## Neutrale Dokumentvorlagen

`ObjectInput` liegt jetzt in `documentobject.h` in Core: Pfad, Typ und Bytes ohne
Objektidentität. Die bisherige Verwendung beim Session-Import bleibt gültig.
`DocumentTemplate` in `multidocument.h` enthält eine geordnete Liste solcher
Objekte sowie `mainPath` und `styleSheetPath`. Leere Auswahlpfade markieren kein
Objekt. Eine leere Vorlage ist ein gültiger leerer Bestand.

```cpp
auto initial = multidocument::MultiDocument::plainTextTemplate();
initial.objects[0].data = "Welcome";
initial.objects[1].data = "p { color: #123456; }\n";
multidocument::MultiDocument document;
QString error;
if (multidocument::MultiDocument::create(initial, document, error)) {
    // document owns fresh document/object UUIDs and the exact template bytes.
}
```

`plainTextTemplate()` und der parameterlose MultiDocument-Konstruktor erzeugen
`main.txt` und `style.css`, mit einer leeren Textquelle sowie neutralen Body-/
Absatzregeln. Die Bibliotheksvorgabe enthält keine Devanagari-CSS mehr.
`create()` erzeugt frische Dokument-/Objekt-UUIDs und prüft Pfade, Typen,
Auswahlen, Duplikate und Grenzen über die bestehenden Manifest-/Modellregeln.
Fehler erhalten den bisherigen Ausgabezustand; Vorlagenbytes werden nicht
verändert. Das ist keine neue Archivversion und kein Migrationsschritt.

`MultiDocumentSession(initialDocument, parent)` übernimmt einen gültigen
Wertsnapshot als neuen, ungespeicherten Anfangsbestand. UUIDs und Objektfolge
bleiben dabei erhalten. Es entstehen keine Dateiaktionen, Texteingaben oder
Undo-Einträge; Quellen bleiben wie bisher lazy. Die Session hat zunächst keinen
Archivpfad oder gespeicherten Vergleichsstand und ist deshalb ungespeichert.
Der bisherige Konstruktor ohne Anfangsbestand verwendet das neutrale Dokument.

## Allgemeine Komposition und ToyLisp

Die allgemeine Implementierung liegt seit [2.5](widgets.md) in
`libs/multidocument/src/render/`, Target MultiDocument::Render. Composer nimmt ein
optionales RenderProfile entgegen, HtmlRenderer besitzt eine Profilkopie und
bindet die Komposition an den allgemeinen Renderer-/RenderResult-Vertrag an.
Ohne Profil sind beide neutral. Kein Editor-Blockhelfer oder Anwendungsprofil
gehört zur Bibliothek.

```cpp
multidocument::render::HtmlRenderer general;
multidocument::render::HtmlRenderer configured(toylisp::SanskritProfile::rendering());
multidocument::render::ToyLispRenderer applicationDefault;
```

HtmlRenderer wird seit 2.5 öffentlich installiert; Composer bleibt privat.
Der gemeinsame Parser und die Profiltypen sind unabhängig benutzbar. ToyLisps
Profil wählt seine bisherige Dokumentenschrift ausdrücklich über defaultFont.

`toylisp_multidocument_syntax` enthält nur ToyLisp-Blocksyntax, StoredEvaluation-
Daten, den Quellenindex mit `locateBlock` und die literale Standarddarstellung.
`ToyLispSourceExtension` ohne Zusatzoption formatiert gespeicherte Blöcke, kennt
aber keine Sanskrit-Berichte. Optional erhält sie einen anwendungsseitigen
`EvaluationOutputRenderer`: Dieser liefert fertiges HTML oder `nullopt` für die
literale Standarddarstellung. Erkannte Inhalte halten diesen Formatter am Leben.
Nur dieses Syntax-Target verwendet den gemeinsamen Editor-Blockhelfer.

## Sanskrit-Anwendungsprofil

`toylisp::SanskritProfile` liegt mit seinen Helfern unter
`src/multidocument/sanskrit/`, im Target `toylisp_multidocument_profile`:

- `documentTemplate()` ergänzt die neutrale Vorlage um genau die bisherige
  `.devanagari { font-size: 18pt; }`-Zeile. `newDocument()` erzeugt daraus den
  bisherigen ToyLisp-Anfangsbestand mit frischen UUIDs.
- `rendering()` verbindet ToyLisp-Blöcke mit SanskritReportRenderer und einer
  eigenen SanskritSourceExtension für unmarkierte Berichte.
- SanskritParagraphClassifier vergibt `devanagari`, wenn der sichtbare Absatz
  mindestens einen Devanagari-Buchstaben und keinen Buchstaben anderer Schriften
  enthält. Ziffern, Satzzeichen und kombinierende Zeichen bleiben neutral.
- SanskritReportRenderer enthält die vorhandene Versformatierung und deren
  CSS-Vorgaben: unabhängige Padapāṭha-/Grammatikabsätze, vertikale Wörterbuchtabelle
  mit allen vorhandenen Bedeutungen, Notices, Teilfehlern und unlesbaren Restzeilen.

Die unmarkierte Berichtserkennung verlangt weiterhin die starke Headerpaarung
und einen Wörterbuchabschnitt, begrenzt auf den bisherigen Quellbereich. Sie
respektiert die Kontextgrenzen aus 2.2. Vollständige gespeicherte Blöcke werden
zuerst erkannt; ihre Eingabe/Ausgabe bleibt opak. Berichtstext erzeugt keine
Dokumentbefehle oder Ressourcenanforderungen. Quellenpositionen werden auch bei
CRLF und Unicode-Zeilentrennern auf die ursprüngliche Quelle bezogen.

ToyLispRenderer ist ein schlanker HtmlRenderer mit Sanskrit-Profil. Seit 2.5
wählen ToyLisps Host-Optionen diesen Renderer und SanskritProfile::newDocument().
Der allgemeine Konstruktor verwendet seit [2.4](editor-factories.md) neutrale
Vorgaben. Gesamt- und Inhaltsviews teilen ihren Renderer wie bisher. Es wird kein Profil in Manifest oder QSettings gespeichert. Das Profil
ist eine Auswahl der Anwendung; es startet keine Analyse oder Providerabfrage und
hängt nicht von der Sanskrit-Servicebibliothek ab.

Archive werden ausschließlich über ihren tatsächlichen Bestand gelesen. Laden,
Speichern, Export und Darstellung ergänzen oder ersetzen keine CSS-/Quellbytes.
Das gilt auch für alte Sanskrit-Archive, neutrale Vorlagen und leere Bestände.
Benutzer-CSS behält die normale Qt-Auflösung. Texte, Cursor, Auswahl, Undo,
Dateihistorie, Dirty-Status und Revision werden durch die Darstellung nicht verändert.

## Nachweis für 2.3

Unter Linux mit Qt 5.15.13, CMake 3.28.3 und GCC 13.3 geprüft:

- Beide vollständigen Anwendungs-Builds, einschließlich CLion, erfolgreich;
  alle 27 Root-CTest-Suiten bestanden.
- Neue Profilsuite: 23 Qt-Prüfungen für neutrale/ToyLisp-/Sanskrit-Darstellung,
  Vorlagen, Schrift-/Entity-Regeln, Includes, drei gespeicherte Berichtsformate,
  unmarkierte Berichte mit fünf Zeilenendvarianten, literale Nutzdaten,
  benutzerdefinierte Klassifikation/Output-Formatter, Lebensdauer und alte Archivbytes.
- Modellsuite: 99 Qt-Prüfungen, einschließlich frischer Vorlagen-IDs, Objektfolge,
  Binärbytes und sieben invaliden Vorlagen mit Erhalt des alten Zustands.
  Sessionsuite: 49 Prüfungen, einschließlich Start ohne Historien und Save/Load.
- Die bisherigen Sprach-, Ressourcen- und Auswertungssuiten bestehen mit
  59, 58 und 26 Prüfungen; die UI-Suite prüft zusätzlich die bisherigen Startbytes.
- Core+Render statisch/Shared je 5/5 CTest-Suiten; Core-only ohne QtGui/QuaZip
  3/3; eigenständige Core/Archive/Sessions-Shared-Bibliothek 5/5. Quellbaum- und
  installierte Verbraucher prüfen Vorlagenerzeugung und externe Klassifikatoren;
  öffentliche Header werden einzeln kompiliert und der Installationsprefix verschoben.

Die 1.4-Matrix bleibt ihr historischer Nachweis und wurde für 2.3 nicht vollständig
wiederholt. Windows/macOS und Qt 6 bleiben unbestätigt; eine neue manuelle
Desktop-Abnahme ist damit nicht verbunden. Der anschließende Schritt
[2.4: Editor-Factory/-Adapter](editor-factories.md) ist ebenfalls umgesetzt;
die vollständige [Widget-Auslagerung 2.5](widgets.md) ist ebenfalls umgesetzt.
