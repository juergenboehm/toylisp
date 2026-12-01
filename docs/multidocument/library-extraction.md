# MultiDocument als eigenständige Bibliothek

Stand: 1. Dezember 2026. **Etappen 1.1–1.4 sind abgeschlossen:**
Architektur/Inventar, eigenständig baubare Core-/Archive-/Sessions-Komponenten
und Installation mit CMake-Paket und öffentlichen Export-/Versionsheadern sowie
abschließende Build-/Paketmatrix. Der [Abnahmenachweis für 1.4](library-acceptance.md)
ordnet alle K01–K11 zu. **Etappe 2.1 ist ebenfalls abgeschlossen:** der
[allgemeine Renderer-Vertrag](renderer-contract.md) ist an die bestehenden Views
angebunden. Quellerweiterungen und Sanskrit-Profil sind seit 2.2/2.3 getrennt;
Editor-Factory/-Adapter sind seit 2.4 getrennt; seit [2.5](widgets.md) sind
Widget, Views und der allgemeine konkrete Renderer eigenständig installierbar.
Dieses Dokument ergänzt die abgeschlossenen Produktetappen
M01–M14; deren Nummerierung und Abnahmen bleiben erhalten.
Abschlussnotizen beschreiben die Nachweise der jeweiligen Etappe zum damaligen Stand.

## 1. Ziel und vereinbarte Grundlage

MultiDocument liegt innerhalb dieses Repositorys als unabhängig baubare
C++-/Qt-Bibliothek vor. ToyLisp bleibt ihr erster Anwender. Ein späteres
eigenes Repository und eine ausführliche Beispielanwendung folgen gesondert.

Verbindliche Grundlage dieser Auslagerung:

- C++17, CMake 3.16+, Qt 5.15.13; Qt-6-Unterstützung kommt später.
- C++-Namespace `multidocument`, Klassen/Strukturen in PascalCase und Methoden
  in camelCase. Die bestehenden Klassennamen bleiben erhalten.
- Datenmodell, Archiv und Sessions bilden drei getrennte Komponenten.
- Vorhandene ZIPs, Manifestversion, IDs, Pfade, Objektfolge und Payloadbytes
  behalten ihre Bedeutung. Die Grenzen aus [format-v1.md](format-v1.md) gelten weiter.
- Die Bibliothek führt keine Evaluatoren, Makros oder Provideranfragen aus.
  Editor- und Renderer-Erweiterungen gehören zum zweiten Vorhaben.
- Die öffentlichen Header und Build-Targets sind mit 1.2 vorhanden;
  Exportmakros, Installation und Paketsuche mit 1.3.

Die Projektversion beginnt als Entwicklungsversion 0.1.0. Das ist von
Manifestversion 1 unabhängig. Vor Abschluss der Editor-/Renderer-Auslagerung
wird keine langfristige ABI-Stabilität der neuen Bibliothek zugesagt.

## 2. Ergebnis der Bestandsaufnahme in 1.1

Die drei unteren Komponenten waren bereits getrennte CMake-Libraries im
ToyLisp-Build. Ihre Quelltexte hängen nicht von Widgets, MainWindow, Editor,
EvaluatorRegistry, Makrodiensten, Sanskrit-Diensten oder Netzwerktransporten ab.
Das Inventar umfasst neun öffentliche Header, zwei private Header und acht .cpp-Dateien.

| Target vor 1.2 | Inhalt | Direkte Abhängigkeiten vor 1.2 |
| --- | --- | --- |
| `toylisp_multidocument` | Objekttypen, Manifest, Pfade, Grenzen und Wertmodell | öffentlich Qt5::Core |
| `toylisp_multidocument_archive` | ZIP-I/O und atomare Ausgaben | öffentlich Modell, privat `toylisp_zip` → QuaZip::QuaZip |
| `toylisp_multidocument_sessions` | Bearbeitbarer Bestand und Inhaltsfassungen | öffentlich Archiv und Qt5::Gui |

Der bisherige globale Konfigurationsablauf verlangte dennoch Widgets, Network,
utf8proc und weitere ToyLisp-Komponenten. Der eigene Projekteinstieg in 1.2
beseitigt diese Konfigurationskopplung. Die folgenden Abschnitte beschreiben
die jetzigen Pfade/Targets; die Tabelle hält die ursprüngliche Inventur fest.

Zwei weitere Befunde aus 1.1:

1. `tests/multidocumenttests.cpp` enthielt trotz des QtCore-Modells eine direkte
   QuaZip-Abhängigkeitsprobe. Seit 1.2 gehört diese Probe zur Archivprüfung;
   eine reine Core-Konfiguration baut ihre Modelltests ohne QuaZip.
2. `MultiDocument::MultiDocument()` erzeugte bei der Inventur main.txt/style.css und enthielt
   in der initialen CSS-Datei auch `.devanagari { font-size: 18pt; }`. Das ist eine
   vorhandene Profilvorgabe, keine benötigte Sanskrit-Codeabhängigkeit. Vorhaben 1
   erhielt diesen Anfangsbestand bytegleich. Seit [2.3](profiles.md) ordnet die
   neutrale DocumentTemplate-/create()-API die spezielle CSS dem ToyLisp-Profil zu;
   der Bibliotheksdefault enthält nur Body-/Absatzregeln. Vorhandene Archive werden
   nicht verändert.

Auch die historische Formatkennung `toylisp-multidocument` bleibt in Version 1
unverändert. Ihre Schreibweise erzeugt keine Abhängigkeit von der Anwendung.
Eine Umbenennung wäre eine gesonderte Format-/Migrationsentscheidung und gehört
nicht zur Auslagerung.

## 3. Öffentliche Komponenten und Header

Die folgende Liste beschreibt die neun fachlichen Header von Vorhaben 1.
Sie liegen seit 1.2 unter `libs/multidocument/include/multidocument/`;
ihre öffentlichen Include-Pfade behalten das Präfix `multidocument/`.
Seit 1.3 ergänzen vier generierte Header diese Oberfläche.

### Core

| Öffentlicher Header | Öffentliche Typen/Funktionen | Verantwortung |
| --- | --- | --- |
| `multidocument/documentobject.h` | `ObjectType`, `ObjectMetadata`, `DocumentObject`, `objectTypeName`, `objectTypeFromName` | Typ, stabile Identität, interner Pfad und Bytes eines Objekts. |
| `multidocument/documentlimits.h` | `DocumentLimits` | Dokumentierte Grenzen des bestehenden Formats und I/O. |
| `multidocument/internalpath.h` | `InternalPath` | Einheitliche Validierung und Auflösung interner Pfade, auch für spätere Renderer. |
| `multidocument/manifest.h` | `Manifest` | Metadaten, Validierung und JSON-Serialisierung. |
| `multidocument/multidocument.h` | `MultiDocument` | Kopierbarer vollständiger Datenstand einschließlich Objekt- und Rollenauswahl. |

Core benötigt nur QtCore. Das Wertmodell besitzt weder Widgets noch
Bearbeitungshistorien, Jobs oder lokalen Anzeigezustand. Seine Objektreferenzen
gelten bis zur nächsten Mutation; längerlebige Verbindungen verwenden IDs.

### Archive

| Öffentlicher Header | Öffentliche Typen/Funktionen | Verantwortung |
| --- | --- | --- |
| `multidocument/atomicoutput.h` | `AtomicOutput`, `AtomicOutputFactory`, `createAtomicOutput` | Injizierbare atomare Ausgabe mit Commit-/Abbruchvertrag. |
| `multidocument/archivestore.h` | `ArchiveStore`, `CancellationCheck` | Transaktionales ZIP-Laden, atomare Gesamtsicherung und Einzelobjektexport. |

`AtomicOutput` bleibt bewusst ein öffentlicher, fortgeschrittener Erweiterungspunkt.
Damit lassen sich Schreib-/Commitfehler zuverlässig testen und eigene atomare
Ausgaben anbinden. Der gewöhnliche Anwender verwendet den vorhandenen Default.
Die konkrete QSaveFile-Implementierung bleibt privat.

Kein öffentlicher Header enthält QuaZip- oder zlib-Typen. QuaZip 1.4+ für Qt5
und dessen zlib-Abhängigkeit bleiben Implementierungsabhängigkeiten. Die
Abbruchprüfung bleibt synchron und wird zwischen Arbeitsschritten ausgewertet;
sie führt weder einen eigenen Eventloop noch neue Worker ein.

### Sessions

| Öffentlicher Header | Öffentliche Typen/Funktionen | Verantwortung |
| --- | --- | --- |
| `multidocument/objectsession.h` | `ObjectSession`, `isTextObject` | Konkrete Inhaltsfassung, bei Text mit einem lazily erzeugten Quell-QTextDocument und dessen Text-Undo. |
| `multidocument/multidocumentsession.h` | `MultiDocumentSession`, `ObjectInput`, `FileImport`, `ConflictAction`, `ConflictResolution`, `ConflictResolver` | Laufender Bestand, Dateiaktionen/-historie, Archivpfad, Saved-Vergleich, Revisionen und Konfliktentscheidungen. |

Sessions benötigen QtGui und Archive. Die Archivabhängigkeit bleibt öffentlich,
weil die vorhandenen Load-/Save-/Exportmethoden `ArchiveStore` in ihrem Vertrag
verwenden. Eine zusätzliche abstrakte Speicherschicht ist für diese Auslagerung
nicht erforderlich.

Die folgenden bestehenden Regeln sind Teil der öffentlichen Semantik:

- Metadaten und Zuordnung der Objekt-ID liegen in MultiDocumentSession;
  ObjectSession beschreibt die jeweilige Inhaltsfassung.
- Jede Inhaltsfassung besitzt höchstens ein Quell-QTextDocument. Dessen Zeiger
  ist geliehen; ein Editor übernimmt nicht dessen Eigentum und initialisiert
  den bestehenden Text beim Anbinden nicht erneut.
- Session und Dateiaktionshistorie halten Inhaltsfassungen über shared_ptr;
  entfernte/ersetzte Fassungen dürfen bis zum Verwerfen des entsprechenden
  Historienzweigs weiterleben. UI-Anbindungen verwenden schwache Rückverweise.
- Umbenennen erhält die Inhaltsfassung; Ersetzen erzeugt eine neue Fassung bei
  gleicher Objekt-ID. Datei-Undo erhält die Text-Historie der vorherigen Fassung.
- Ungültigwerden und Generation sichern die Bindung verspäteter Ergebnisse.
  Reaktivierung durch Datei-Undo macht alte Aufträge nicht wieder gültig.
- Dirty-Status entsteht aus dem Vergleich tatsächlicher Daten/Metadaten mit
  dem gespeicherten Wertbestand. Der Datei-Undo-Index allein bestimmt ihn nicht.
- Die Qt-Objekte und ihre Aufrufe bleiben im jeweiligen besitzenden Thread.
  Die Auslagerung fügt keine threadübergreifende Bearbeitungssemantik hinzu.
- Inhalts-, Speicher- und Historienänderungen werden über die bestehenden
  Signale gemeldet. Die Session erstellt keine Widgets und startet keine Jobs.

Seit 1.3 gibt es generierte öffentliche Export-/Versionsheader. Für die drei
Komponenten gelten getrennte Exportmakros:
`MULTIDOCUMENT_CORE_EXPORT`, `MULTIDOCUMENT_ARCHIVE_EXPORT` und
`MULTIDOCUMENT_SESSIONS_EXPORT`. Exportiert werden die öffentlichen Klassen und
nicht-inline Funktionen; private Hilfstypen erhalten dadurch keine öffentliche API.

| Generierter öffentlicher Header | Komponente/Inhalt |
| --- | --- |
| `multidocument/core_export.h` | Core-Exportmakro und Static-Definition. |
| `multidocument/archive_export.h` | Archive-Exportmakro und Static-Definition. |
| `multidocument/sessions_export.h` | Sessions-Exportmakro und Static-Definition. |
| `multidocument/version.h` | Core: Projektversion als Major/Minor/Patch, String und numerischer Wert. |

Diese Dateien entstehen im Build-Include-Verzeichnis und werden mit den
zugehörigen Komponenten installiert. Statische Targets reichen ihre
`MULTIDOCUMENT_<KOMPONENTE>_STATIC_DEFINE` automatisch weiter; Shared-Targets
exportieren die markierten Symbole bei ansonsten verborgener interner Sichtbarkeit.
Die vollständige Kernelinstallation (Core/Archive/Sessions) enthält dreizehn
öffentliche Header. Seit 2.5 sind es mit Render und Widgets insgesamt dreißig.

## 4. Private Implementierung und Anwendungsgrenzen

| Bereich | Entscheidung |
| --- | --- |
| `atomicoutput_p.h` / `SaveFileOutput` | Private Archivimplementierung, wird nicht installiert. |
| `archivestore_p.h` / `ArchiveEntry` mit `unz64_file_pos` | Privates QuaZip-/ZIP-Detail, wird nicht installiert. |
| Anonyme Helfer, private Methoden sowie Session-`Entry`/`State`/`FileAction` | Implementierungsdetails; keine separate öffentliche API. Private Klassendaten können zunächst weiterhin im öffentlichen Klassenheader stehen. |
| `libs/multidocument/src/render/` | Seit 2.5 allgemeine Komposition/Paketauflösung in MultiDocument::Render; öffentliche HtmlRenderer-/ImageDecoder-API. Anwendungsseitig bleiben nur ToyLisp-Quellerweiterungen und ToyLispRenderer mit Sanskrit-Profil. |
| `src/ui/multidocument/` | Seit 2.5 nur ToyLisp-Factory/-Adapter, Tabadapter und Weiterleitungsheader. Allgemeine Widgets sind in libs/multidocument/src/widgets/. |
| `Editor`, Evaluatoren, Makrodienste, Sanskrit-Dienste | Bleiben bei ToyLisp beziehungsweise ihren bestehenden Bibliotheken. |
| `DocumentTab`, `MultiDocumentTab`, MainWindow und Haupttoolbar-Routing | ToyLisp-Integration; kein Bestandteil von Core/Archive/Sessions. |
| `src/editor/blocks.*` | Bleibt zunächst bestehende gemeinsame ToyLisp-Infrastruktur. Seit 2.2 verwendet nur die Anwendungserweiterung toylisp_multidocument_syntax diesen Blockhelfer; MultiDocument::Render bleibt unabhängig. |
| Lokale QSettings, Anzeigezustand, Icons, Schriftvorgaben | Seit 2.5 Host-Optionen und LocalStateStorage/SettingsStateStorage; Widgets-RCC mit eigenem Prefix. Keine neue Abhängigkeit der unteren Komponenten. |

Öffentliche Header werden ausdrücklich einzeln installiert. Ein pauschaler
Installationsglob über alle .h-Dateien und ein öffentliches Include-Verzeichnis
für das gesamte ToyLisp-src würden diese Grenze aufheben und werden vermieden.
Die Kernelklassen behalten ihre bisherigen Besitzverhältnisse. Seit 2.5 hält das
Meta-Widget seinen umfangreichen Anzeige-/Navigationszustand in einer privaten
Implementierung, damit diese Typen keine öffentlichen Header werden.

## 5. Verzeichnis- und CMake-Vertrag

Seit 1.2 gibt es dieses eigenständige Unterprojekt:

```text
libs/multidocument/
  CMakeLists.txt
  include/multidocument/     # ausschließlich öffentliche Header
  src/                      # Implementierung und private Header
  cmake/                    # QuaZip-Suche, Export-/Versions- und Paketkonfiguration
  tests/                    # Regressionen, Build- und Installationsverbraucher
```

Die drei unteren Implementierungen sind dorthin verschoben, nicht kopiert und
doppelt kompiliert. Seit 2.5 sind auch allgemeiner Renderer und Widgets
verschoben; nur Anwendungsadapter bleiben bei ToyLisp. Bestehende Includes wie `multidocument/multidocument.h` bleiben verwendbar.
Schema und Formatvertrag bleiben in `docs/multidocument/` referenzierbar; ein
späteres eigenes Repository erhält seine zugehörigen Verträge mit.

Der CMake-Paketname ist **MultiDocument**. Das ist unabhängig vom vereinbarten
kleingeschriebenen C++-Namespace. Die folgenden Build- und Install-Targets existieren:

| Komponente | Internes Build-Target | Öffentliches Build-/Install-Target | Öffentliche Abhängigkeiten |
| --- | --- | --- | --- |
| Core | `multidocument_core` | `MultiDocument::Core` | Qt5::Core |
| Archive | `multidocument_archive` | `MultiDocument::Archive` | MultiDocument::Core |
| Sessions | `multidocument_sessions` | `MultiDocument::Sessions` | MultiDocument::Archive, Qt5::Gui |
| Render (ab 2.1 optional) | `multidocument_render` | `MultiDocument::Render` | MultiDocument::Core, Qt5::Gui |
| Widgets (ab 2.4 optional) | `multidocument_widgets` | `MultiDocument::Widgets` | MultiDocument::Sessions, MultiDocument::Render, Qt5::Widgets |

```mermaid
flowchart TD
    S["MultiDocument::Sessions"] --> A["MultiDocument::Archive"]
    S --> G["Qt5::Gui"]
    A --> C["MultiDocument::Core"]
    C --> Q["Qt5::Core"]
    A -.->|Implementierungsabhängigkeit| Z["QuaZip::QuaZip / zlib"]
    R["MultiDocument::Render"] --> C
    R --> G
    W["MultiDocument::Widgets"] --> S
    W --> R
    W --> QW["Qt5::Widgets"]
```

ToyLisp bindet das Unterprojekt über `add_subdirectory()` ein und verwendet
die neuen öffentlichen Targets direkt. Die bisherigen drei Bibliotheks-Targetnamen
und der `toylisp_zip`-Wrapper entfallen. Die drei bestehenden CTest-Namen bleiben
erhalten, damit Abnahmen weiterhin gezielt aufrufbar sind. Ihre Klassen und der
unabhängige Python-ZIP-Helfer sind in das Unterprojekt verschoben.

Die Bibliotheken übernehmen das übliche `BUILD_SHARED_LIBS`; ohne gesetzte Option
bleibt der CMake-Default statisch. Symbol- und Shared-Paketprüfungen unter Linux
bestehen seit 1.3; die vollständige Debug-/Release-Matrix ist mit 1.4 abgenommen.
Mindeststandard und AUTOMOC-Einstellungen
werden targetbezogen gesetzt. Core/Archive benötigen kein MOC, Sessions schon.
Das Unterprojekt verändert weder globale Compileroptionen noch den Qt-Kit-Pfad
der einbettenden Anwendung.

Für die getrennte Konfiguration gelten diese Optionen:

| Option | Default | Bedeutung |
| --- | --- | --- |
| `MULTIDOCUMENT_BUILD_ARCHIVE` | ON | Archive und QuaZip-Abhängigkeit aktivieren. |
| `MULTIDOCUMENT_BUILD_SESSIONS` | ON | Sessions und QtGui aktivieren; benötigt Archive. |
| `MULTIDOCUMENT_BUILD_TESTS` | ON bei eigenständiger Konfiguration, sonst OFF | Untere Tests mit Qt Test bauen. ToyLisp schaltet sie passend zu seinem BUILD_TESTING ein. |
| `MULTIDOCUMENT_BUILD_RENDER` | OFF | Allgemeiner HtmlRenderer, Parser, Ressourcen und Verträge; QtGui, unabhängig von Archive/Sessions. ToyLisp aktiviert ihn. |
| `MULTIDOCUMENT_BUILD_WIDGETS` | OFF | Vollständiges Meta-Widget; benötigt Sessions und Render, ergänzt Qt Widgets. ToyLisp aktiviert es. |

Sessions ON mit Archive OFF wird mit einer verständlichen Konfigurationsmeldung
zurückgewiesen. Core-only ist Archive OFF und Sessions OFF; dafür sind weder
QtGui noch QuaZip nötig. Ohne Tests ist auch Qt Test keine Voraussetzung. Die
Unterscheidung eigenständig/eingebettet muss mit CMake 3.16 funktionieren.

Ein Quellbaum-Verbraucher kann bereits über `add_subdirectory()` und die
öffentlichen Targets linken; unabhängige Testprojekte prüfen das mit 1.2.
Portable Build-Kommandos stehen im [Bibliotheks-README](../../libs/multidocument/README.md).
Ein externer Installations-Verbraucher kann seit 1.3 so linken:

```cmake
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Sessions)
target_link_libraries(myapp PRIVATE MultiDocument::Sessions)
```

Ohne COMPONENTS wird Core angefordert. Sessions lädt Archive und Core transitiv;
Archive lädt Core. Widgets lädt Sessions, Render und Qt Widgets; Render allein
benötigt nur Core/QtGui. Angeforderte, aber nicht mitinstallierte Komponenten führen
zu einer verständlichen Fehlermeldung. Komponentenexporte und Abhängigkeitssuche
werden so getrennt, dass ein reiner Core-Verbraucher aus einer vollständigen
Installation keine QtGui-/QuaZip-Entwicklungspakete finden muss.

QuaZip bleibt privat im C++-Vertrag. Bei statischen Bibliotheken muss die
Paketkonfiguration dessen Link-Abhängigkeit trotzdem korrekt weiterreichen und
auffinden. Es werden keine absoluten ToyLisp-, Workstation- oder Build-Pfade in
die installierte Schnittstelle exportiert und keine Pakete automatisch heruntergeladen.

Installation verwendet `GNUInstallDirs`, separate Target-Exporte je Komponente
und ein gemeinsames Config-/Version-Paket. Die expliziten Headerlisten enthalten
keine privaten oder ToyLisp-Header. Fehlende Pflichtkomponenten werden vor
unnötigen Abhängigkeitssuchen erklärt zurückgewiesen; fehlende optionale
Komponenten lassen Core verwendbar. Wiederholte Suche kann bereits geladene
Komponenten um weitere ergänzen. Shared-Archive benötigt beim Verbraucher kein
QuaZip-Entwicklungspaket; dessen Laufzeitabhängigkeiten bleiben gesondert bereitzustellen.

Die Paketversion 0.1.0 verwendet `SameMinorVersion`: Major/Minor müssen passen,
die installierte Patch-Version muss mindestens der angeforderten entsprechen.
Die Shared-SOVERSION ist während dieser Entwicklung Major.Minor (0.1).
Das ersetzt keine spätere ABI-Festlegung. Bei relativen Installationsverzeichnissen
ist der Prefix verschiebbar; unter Linux finden Shared-Bibliotheken ihre
MultiDocument-Geschwister über `$ORIGIN`.

## 6. Reihenfolge der Umsetzung

| Etappe | Gegenstand und Abschluss | Status |
| --- | --- | --- |
| **1.1** | Dieses Inventar, öffentliche/private Grenzen, Besitz-/Kompatibilitätsvertrag, Zielnamen und Prüfplan festlegen. | Abgeschlossen, 1. Dezember 2026. |
| **1.2** | Eigenständigen Projekteinstieg und Verzeichnisaufteilung schaffen; drei Komponenten und ToyLisp-Integration bauen; unteren Tests eigenständigen Einstieg geben. | Abgeschlossen, 1. Dezember 2026; Nachweis unten. |
| **1.3** | Exportmakros, öffentliche Installation, Komponentenpaket und externen Installations-Verbraucher hinzufügen. | Abgeschlossen, 1. Dezember 2026; Nachweis unten. |
| **1.4** | Build-Matrix, öffentliche Header, Archiv-/Session-Regressionen und vollständige ToyLisp-Abnahme einschließlich Qt-freier Suite abschließen. | Abgeschlossen, 1. Dezember 2026; [Abnahme](library-acceptance.md). |
| **2.1** | Renderer-Vertrag einführen und die bestehende View-Komposition darüber anbinden. | Abgeschlossen, 1. Dezember 2026; [Vertrag und Nachweis](renderer-contract.md). |
| **2.2** | Kontextbewusste Quellerweiterungen und ToyLisp-Blocksyntax vom allgemeinen Renderer trennen. | Abgeschlossen, 1. Dezember 2026; [Vertrag und Nachweis](source-extensions.md). |
| **2.3** | Sanskrit-Versformatierung, Devanagari-Policy und zugehörige Initial-/CSS-Vorgaben als anwendungsseitiges Profil anbinden. | Abgeschlossen, 1. Dezember 2026; [Vertrag und Nachweis](profiles.md). |
| **2.4** | Editor-Factory/-Adapter für QPlainTextEdit und ToyLisp-Editor einführen; gemeinsame Dokumente und Job-Lebensdauer erhalten. | Abgeschlossen, 1. Dezember 2026; [Vertrag und Nachweis](editor-factories.md). |
| **2.5** | Widget-Komponente mit allgemeiner Ressourcen-/Settings-Anbindung verselbstständigen; ToyLisp-Tabadapter bleibt in der Anwendung. | Abgeschlossen, 1. Dezember 2026; [Vertrag und Nachweis](widgets.md). |
| **2.6** | Allgemeine und ToyLisp-spezifische Betriebsart gemeinsam abnehmen. | Abgeschlossen, 1. Dezember 2026; [gemeinsame Abnahme](library-acceptance-2.md). |

Stufe 3 ist die spätere eigenständige Beispielanwendung; Stufe 4 die Festigung
und Veröffentlichung der Bibliothek in einem eigenen Repository. In 1.3 entsteht
lediglich ein kleiner externer Installations-/Link-/I/O-Test ohne Editoroberfläche.

Die konkrete Factory-/Adapter-API, Renderer-Ergebnisform und Syntaxerweiterungen
werden in den jeweiligen 2.x-Etappen spezifiziert. Schon jetzt steht fest, dass
deren Typen und die ToyLisp-Registry nicht in die neun unteren öffentlichen Header
gelangen. Auch ObjectView wird dadurch nicht vorzeitig öffentliche Kernel-API.

## 7. Prüffälle für die Folgeetappen

Diese Liste definiert die Abnahme über mehrere Etappen. Der tatsächlich
ausgeführte Teil steht im Abschlussnachweis; K01–K11 sind mit 1.4 unter Linux abgenommen.

| ID | Prüfung | Etappe |
| --- | --- | --- |
| K01 | Eigenständiger Default-Build nur aus dem Unterprojekt mit QtCore/QtGui/QuaZip, ohne ToyLisp-Konfiguration, Widgets, Network, utf8proc oder Sanskrit. | 1.2 |
| K02 | Core-only mit deaktiviertem Archive/Sessions benötigt weder QuaZip noch QtGui; Tests sind optional und die verbleibende Modellsuite bleibt unabhängig. | 1.2/1.4 |
| K03 | Nur Archive ohne Sessions benötigt QtCore/QuaZip, kein QtGui; ungültige Optionskombination meldet einen Fehler. | 1.2/1.4 |
| K04 | Dieselben drei Bibliotheken werden im Host genau einmal gebaut und über die öffentlichen Targets benutzt; bestehende Tests laufen mit ihren bisherigen Namen. | 1.2 |
| K05 | Installation in temporären Prefix, anschließend unabhängiger Verbraucher mit find_package und ausschließlich installierten Includes/Targets; Load/Save/Snapshot sind benutzbar. | 1.3 |
| K06 | Installierte Header sind vollständig und jeweils selbständig includierbar; `_p.h`, QuaZip-Typen und ToyLisp-Include-Pfade sind keine öffentliche Schnittstelle. | 1.3/1.4 |
| K07 | Core-, Archive- und Sessions-Komponentensuche lädt nur notwendige Abhängigkeiten; fehlende Pflichtkomponente wird erklärt zurückgewiesen. | 1.3/1.4 |
| K08 | Statische und Shared-Konfigurationen bauen und linken den Verbraucher mit korrekten Symbol-/Linkexporten. Erfolgreicher Linux-Lauf ist keine Windows-Verifikation. | 1.3/1.4 |
| K09 | Bestehende F/A/U-Abnahmen: Manifest/ZIP-Roundtrip, atomare Fehler/Abbrüche, bytegenaue Ressourcen, IDs/Pfade, beide Historien und Saved-Vergleich unverändert. | 1.2–1.4 |
| K10 | Renderer/UI/Makros und Wiederherstellung bleiben mit den vorhandenen M01–M14-Suiten funktionsfähig; vollständiger ToyLisp-Build und separate Qt-freie Sanskrit-Suite. | 1.4 |
| K11 | Paket bleibt nach Prefix-Verschiebung benutzbar, soweit die extern installierten Abhängigkeiten auffindbar sind; keine Quell-/Build-Pfadabhängigkeit. | 1.3/1.4 |

## 8. Nachweis für 1.1 und offene Punkte

Die Quell-/Header-Inventur und die vorhandenen CMake-Linkbeziehungen wurden am
1. Dezember 2026 gelesen und gegen die oben festgelegten Komponenten abgeglichen.
Die beiden privaten Header bleiben von der öffentlichen Liste ausgeschlossen.
Die QuaZip-Probe der Modellsuite, die Devanagari-Anfangs-CSS und die historische
Formatkennung sind ausdrücklich erfasst. Lokale Dokumentationslinks und
Whitespace werden für diesen Änderungssatz geprüft.

In 1.1 wurden ausschließlich Verträge und Fortschrittsdokumentation ergänzt.
Bibliotheks-Targets, Installationspakete und K01–K11 waren in diesem Schritt noch
nicht implementiert oder ausgeführt. Die bisherigen M01–M14-Ergebnisse bleiben ihre
historischen Nachweise; sie werden nicht als neue Tests dieses Schritts ausgegeben.

**Es bestehen keine blockierenden Rückfragen für 1.2.** Die wichtigen Vorgaben
(Namespace, Qt5/C++17, Abtrennung zuerst, externes Repository später) sind geklärt.
Die verbleibenden Schnittstellendetails gehören zu den genannten Folgeetappen
und können dort anhand des Codes entschieden werden.

## 9. Abschluss von 1.2

Die drei Komponenten und ihre neun öffentlichen Header, acht Implementierungen
und zwei privaten Header liegen jetzt unter `libs/multidocument/`. Die öffentlichen
Header sind gegenüber dem bisherigen Stand bytegleich; in den Implementierungen
wurden ausschließlich öffentliche Include-Pfade angepasst. Formatversion,
Anfangsbestand, IDs, Payloadbytes und Session-/Undo-Semantik bleiben erhalten.

Der eigenständige CMake-Einstieg benötigt keine ToyLisp-Konfiguration. QtGui
wird erst für Sessions gesucht, QuaZip erst für Archive, Qt Test nur bei
aktivierten Tests. Die QuaZip-Abhängigkeitsprobe ist von der Modell- in die
Archivtests verschoben. Die drei Testsuiten behalten ihre CTest-Namen; die
Prüfungszahlen lauten dadurch jetzt 91 für Core, 50 für Archive und weiterhin
48 für Sessions, jeweils ohne Skip. Der Python-ZIP-Test nutzt nur die Standardbibliothek.

`multidocument_build_configuration_tests` konfiguriert für jede aktivierte
Komponente einen getrennten Verbraucher, der nur deren öffentliches Target
verlinkt. Die Verbraucher prüfen C++17-Weitergabe bei einem Hostdefault von C++11,
fehlende Widget-/Network-/Anwendungsabhängigkeiten, deaktivierte Komponenten
und abgeschaltete Untertests. Die Laufzeitprüfungen umfassen Wertvalidierung,
ZIP-Roundtrip und aktuelle Quell-Snapshots mit Text-Undo/Saved-Vergleich.
Eine gesonderte Konfiguration muss Sessions ON mit Archive OFF zurückweisen.
Die Verbraucher deaktivieren die Bibliothekstests; es gibt keine Testrekursion.

Ausgeführt am 1. Dezember 2026 unter Linux mit Qt 5.15.13 und QuaZip 1.7.2:

| Prüfung | Ergebnis |
| --- | --- |
| K01: eigenständiger Default-Build in `build/multidocument` | 4/4 CTest-Suiten bestanden, einschließlich Verbraucher für alle drei Komponenten. |
| K02: Core-only in `build/multidocument-core`, QtGui-/QuaZip-Suche deaktiviert | 2/2 CTest-Suiten bestanden. |
| K03: Core plus Archive in `build/multidocument-archive`, QtGui-Suche deaktiviert | 3/3 CTest-Suiten bestanden; ungültige Optionskombination ebenfalls erklärt abgewiesen. |
| K04/K09: ToyLisp mit denselben Bibliotheken | Vollständige Builds in `build` und `cmake-build-debug` erfolgreich; alle 23 Root-CTest-Suiten bestanden. |
| Zusätzliche Regression aus K10 | Separate Qt-freie Sanskrit-Suite: 1/1 bestanden. |

Archiv-/Session-Tests und der vollständige Lauf wurden wegen atomarer
Dateioperationen beziehungsweise lokaler TCP-Tests bei Bedarf außerhalb der
eingeschränkten Sandbox ausgeführt. Die gesonderten Verbraucher mit deaktivierten
Untertests bauen und laufen ebenfalls erfolgreich. Dokumentationslinks und
`git diff --check` sind geprüft.

**Zum Abschluss von 1.2 war der nächste Schritt 1.3:** öffentliche Export-/Versionsheader, Installation,
Komponentenpaket und Verbraucher mit `find_package(MultiDocument)`. Diese
Installation, Shared-Symbole, Relokation und Windows sind durch 1.2 nicht geprüft.
Renderer-/Editor-Schnittstellen bleiben den 2.x-Etappen vorbehalten.

## 10. Abschluss von 1.3

Die Bibliothek lässt sich jetzt mit `cmake --install` in einen eigenen Prefix
installieren und aus einem unabhängigen Projekt mit `find_package(MultiDocument)`
verwenden. Build-/Install-Targets tragen dieselben Namen. Export-/Versionsheader
werden generiert, statische Defines transitiv weitergegeben und Shared-Symbole
ausdrücklich exportiert. An Modell-, ZIP- oder Session-Implementierungen wurde
nichts geändert; die fachlichen Header erhalten ausschließlich Exportdeklarationen
und deren Includes.

Die neue CTest-Suite `multidocument_installation_tests` installiert aus dem
jeweiligen Bibliotheksbuild ausschließlich in ein isoliertes Testverzeichnis.
Sie verschiebt den Prefix vor der Verbraucherkonfiguration und kopiert den kleinen
Verbraucher in ein eigenes Quellverzeichnis. Dieser verwendet kein
`add_subdirectory()` der Bibliothek, sondern nur installierte Targets/Includes.
Die Tests prüfen:

- K05: Werte, Manifest-/Pfad-API, ZIP-Laden/Speichern, atomare Ausgabe und aktuelle
  Session-Snapshots samt Text-Undo/Saved-Vergleich; auch QObject-Signale verbinden
  und auslösen.
- K06: exakte öffentliche Headerliste ohne `_p.h`/Anwendungsheader, separate
  Übersetzungseinheit je Header und übereinstimmende Paket-/Header-Version.
- K07: Defaultsuche lädt nur Core; inkrementelle explizite Suche ergänzt Archive
  oder Sessions. Core-Verbraucher deaktivieren die QtGui-/QuaZip-Suche auch bei
  vollständiger Installation. Eine zweite Installation nur der Core-Komponente
  prüft fehlende Pflicht-/optionale Komponenten und unbekannte Namen.
- K08: derselbe Installations-/Link-/Laufzeittest mit statischen und mit
  Shared-Bibliotheken. Shared-Verbraucher deaktivieren die QuaZip-Suche.
- K11: Verwendung nach Prefix-Verschiebung und Prüfung installierter Header/
  CMake-Dateien auf Quell-/Build-Pfade. Laufzeitabhängigkeiten bleiben separat.

Ausgeführt am 1. Dezember 2026 unter Linux mit CMake 3.28.3, GCC 13.3,
Qt 5.15.13 und QuaZip 1.7.2:

| Build/Prüfung | Ergebnis |
| --- | --- |
| Eigenständige statische Bibliothek, `build/multidocument` | 5/5 CTest-Suiten bestanden. |
| Eigenständige Shared-Bibliothek, `build/multidocument-shared` | 5/5 CTest-Suiten bestanden; installierte Geschwisterbibliotheken verwenden `$ORIGIN`. |
| Core-only, `build/multidocument-core`, QtGui/QuaZip deaktiviert | 3/3 CTest-Suiten bestanden. |
| Core plus Archive, `build/multidocument-archive`, QtGui deaktiviert | 4/4 CTest-Suiten bestanden. |
| Vollständiges ToyLisp | Builds in `build` und `cmake-build-debug` erfolgreich; alle 24 Root-CTest-Suiten bestanden. |
| Separate Qt-freie Sanskrit-Bibliothek | Build erfolgreich, 1/1 Test bestanden. |

Archiv-/Session-Tests und vollständiger Lauf wurden für atomare Dateioperationen
beziehungsweise lokale TCP-Tests bei Bedarf außerhalb der eingeschränkten Sandbox
ausgeführt. Testinstallationen verbleiben unter den Build-Verzeichnissen;
Systemverzeichnisse werden nicht verändert. Dokumentationslinks und
`git diff --check` sind geprüft.

**Zum Abschluss von 1.3 war der nächste Schritt 1.4:** abschließende Build-/Paketmatrix, Konsolidierung der
öffentlichen Schnittstelle und ToyLisp-Abnahme auf dem fertigen Paketstand.
Die hier dokumentierten Prüfungen sind deren vorhandene Grundlage. Windows,
macOS und Qt 6 bleiben unbestätigt beziehungsweise vertagt. Renderer- und
Editor-Schnittstellen folgen erst in 2.x.

## 11. Abschluss von 1.4

Der [Abnahmenachweis](library-acceptance.md) dokumentiert die vollständige
Matrix und K01–K11: 24 Builds für Debug/Release, Core/Archive/Sessions,
statisch/Shared und Tests ON/OFF; darin 48 bestandene CTest-Suiten. Hinzu kommen
beide vollständigen ToyLisp-Builds, alle 24 Root-Suiten und die separate
Qt-freie Sanskrit-Suite. Öffentliche Header und Bibliotheksimplementierungen
bleiben gegenüber dem committed Stand 1.3 unverändert.

Die Build-Verbraucher übernehmen nun tatsächlich den geprüften Bibliothekstyp;
neue Prüfungen decken statische Exportdefinitionen, Versionsgrenzen, fehlende
Abhängigkeiten und wiederholte Paketsuche aus Unterverzeichnissen ab. Ein explizit
aufrufbares, nicht rekursives Matrixskript macht die gesamte Abnahme wiederholbar.
Windows/macOS bleiben unbestätigt, Qt 6 vertagt. **Vorhaben 1 ist abgeschlossen;
zum Abschluss von 1.4 war der nächste Schritt 2.1, der allgemeine Renderer-Vertrag.**

## 12. Abschluss von 2.1

`MultiDocument::Render` bietet jetzt eine eigenständig installierbare QtGui-
Schnittstelle für Snapshot-Anfragen, besitzende Ergebnisse und allgemeine
Quell-/Referenzdiagnosen. Die zwei fachlichen Header und der generierte Exportheader
erweitern den Kernel um eine optionale, von Archive/Sessions unabhängige Komponente.
ToyLispRenderer delegiert die konkrete Komposition weiterhin an den bestehenden
Composer. OverallView verwendet nur noch Renderer/RenderResult; ein im Meta-Widget
injizierter Renderer gilt auch für sämtliche Inhaltsviews.

Der [Vertrag und Nachweis](renderer-contract.md) dokumentiert Besitz, Fehlererhalt,
Ressourcen und API. Eigenständiges Core+Render besteht statisch und Shared je
4/4 CTest-Suiten ohne QuaZip, Core-only weiterhin 3/3 ohne QtGui/QuaZip.
Beide ToyLisp-Builds und alle 25 Root-Suiten bestehen. Die Sprach-, Include-,
Sanskrit- und Editorlogik wird in diesem Schritt nicht umgebaut.
**Zum Abschluss von 2.1 war der nächste Schritt 2.2: Quellerweiterungen und ToyLisp-Blocksyntax trennen.**

## 13. Abschluss von 2.2

`MultiDocument::Render` enthält jetzt den neutralen kontextbewussten SourceParser,
allgemeine Quellknoten und vorbereitete Quellerweiterungen. Er kennt keine
ToyLisp-Marker oder Berichtstypen. Der Composer bekommt seine Erweiterungen
ausdrücklich; ToyLispRenderer konfiguriert die bisherige Block-/Berichtserkennung
über das anwendungsseitige Target `toylisp_multidocument_syntax`. Nur dieses
benötigt den gemeinsamen Editor-Blockhelfer. Erzeugtes HTML durchläuft die
Paketprüfung ohne erneute Aktivierung der Dokumentsprache.

Der [Vertrag und Nachweis](source-extensions.md) beschreibt Kontextgrenzen, Besitz,
Trefferbereiche, CSS und Fehlererhalt. Beide ToyLisp-Builds und alle 26 Root-Suiten
bestehen. Core+Render besteht statisch und Shared je 5/5 Suiten mit unabhängigen
installierten Quellerweiterungen; Core-only weiterhin 3/3 ohne QtGui/QuaZip.
**Zum Abschluss von 2.2 war der nächste Schritt 2.3:** Sanskrit-Darstellung,
Devanagari-Regel und Initial-/CSS-Vorgaben als Anwendungsprofil trennen.

## 14. Abschluss von 2.3

Das [Sanskrit-Anwendungsprofil](profiles.md) bündelt Berichtserkennung/-formatierung,
Absatzklassifikation und die bisherigen ToyLisp-Startdateien. Der allgemeine
HtmlRenderer/Composer arbeitet ohne Profil neutral und hat keine Abhängigkeit
mehr auf ToyLisp-Syntax oder deren Editor-Blockhelfer. RenderProfile und
ParagraphClassifier sind öffentliche Bibliothekstypen, DocumentTemplate/create()
und der neue Session-Anfangsbestand entkoppeln die Initialisierung. Geladene
Archivbytes, Formatversion und Identitäten werden nicht umgeschrieben.

Beide ToyLisp-Builds und alle 27 Root-Suiten bestehen. Die neue Profilsuite hat
23 Qt-Prüfungen; Modelle/Sessions prüfen zusätzlich neutrale Vorlagen und
historienfreie Initialisierung. Core+Render besteht statisch und Shared je 5/5,
Core-only 3/3 ohne QtGui/QuaZip, die separate Kernel-Shared-Bibliothek 5/5.
Installierte Verbraucher prüfen die neuen APIs und externen Klassifikatoren.
**Zum Abschluss von 2.3 war der nächste Schritt 2.4:** Editor-Factory/-Adapter einführen.

## 15. Abschluss von 2.4

Die optionale Komponente MultiDocument::Widgets enthält jetzt die öffentlichen
SourceEditorFactory-/SourceEditorAdapter-Verträge und PlainTextEditorFactory.
Sie benötigt Sessions/Qt Widgets, aber weder Render noch ToyLisp-Services.
Meta-Widget, ObjectView, Navigation und Wiederherstellung verwenden gemeinsame
QPlainTextEdit-/Adapter-Schnittstellen. ToyLispEditorFactory und -Adapter erhalten
Editor, Registry, Makros, Auswertungen und Generationstests anwendungsseitig.

Der [Vertrag und Nachweis](editor-factories.md) beschreibt direkte Dokumentbindung,
Besitz, Abbruch und Wiederherstellung. Beide Anwendungs-Builds und alle 28 Root-
Suiten bestehen. Der unabhängige Widgets-Baustein besteht statisch und Shared je
6/6 Suiten einschließlich installierter Factory-Ableitung; Core-only bleibt 3/3,
Core+Render Shared 5/5 ohne Widgets. Die vollständige Meta-Widget-Komponente wird
hier noch nicht installiert. **Zum Abschluss von 2.4 war der nächste Schritt 2.5:**
Widget-Komponente mit allgemeiner Ressourcen-/Settings-Anbindung verselbstständigen.


## 16. Abschluss von 2.5

MultiDocument::Widgets enthält jetzt den vollständigen MultiDocumentEditor,
OverallView/ImageView, Dateiaktionen, Navigation und lokale Wiederherstellung im
Namespace multidocument. MultiDocumentEditorOptions bündelt die Host-Vorgaben;
ohne Speicher gibt es keine lokalen Settings-Zugriffe. LocalStateStorage und
SettingsStateStorage entkoppeln Metadaten von ToyLisps Settings-Zuordnung.
Datei-Undo-/Redo-Icons haben einen eigenen Bibliotheks-RCC. Schriftvorgaben kommen
aus Qt oder dem ausdrücklich gewählten Host-/Renderprofil.

Die allgemeine Komposition, Paketressourcen und ImageDecoder gehören jetzt zur
installierbaren QtGui-Komponente Render. HtmlRenderer und ImageDecoder sind
öffentlich, Composer/CandidateDocument und interne Zustandsformate bleiben privat.
Widgets benötigt daher Sessions und Render; die unteren Komponenten bleiben
unabhängig. ToyLisp verwendet seine eigene Options-Funktion mit bisherigem Editor,
Sanskrit-Profil, Schrift und Settings-Zuordnung. Kein Bibliotheksteil bindet
ToyLisp-Services ein, bestehende ZIPs und lokale Profile bleiben lesbar.

Der [Widget-Vertrag](widgets.md) beschreibt Optionen, Besitz und Einbettung.
Beide Anwendungs-Builds sind erfolgreich. Alle 29 Root-CTest-Suiten bestehen;
eigenständige vollständige Widgets-Builds statisch und Shared je 9/9 einschließlich
installierter Fremdprogramme, aller 30 öffentlichen Header und verschobener
Prefixe. Die neue Widgets-Suite hat 8 Qt-Prüfungen; die Render-Vertragssuite 13.
Core+Render besteht statisch und Shared je 5/5 ohne Archive/Sessions/Widgets/QuaZip;
Core-only weiterhin 3/3 ohne QtGui/QuaZip. Die 1.4-Matrix wurde nicht vollständig
wiederholt. **Zum Abschluss von 2.5 war der nächste Schritt 2.6:** gemeinsame
Abschlussabnahme beider Betriebsarten. Qt 6 und Windows/macOS bleiben unbestätigt.


## 17. Abschluss von 2.6

Die [gemeinsame Abnahme](library-acceptance-2.md) schließt die Auslagerung von
Renderer und Meta-Widget ab. Ein installiertes Fremdprogramm kombiniert eigene
Editor-/Renderer-Erweiterungen und prüft aktuelle Quellstände, Fehlererhalt und
Reparatur. Die ToyLisp-End-to-End-Suite tauscht in zwei zusätzlichen Fällen dasselbe
ZIP zwischen neutralem und Sanskrit-Betrieb aus; Quellen, IDs, Rollen, CSS und
Binärbytes bleiben erhalten. Die Bibliotheks-API und Produktionsimplementierungen
sind gegenüber dem committed Stand 2.5 unverändert.

Die erweiterte Matrix besteht vollständig: 40 Builds für Core, Archive, Sessions,
Render und Widgets, jeweils Debug/Release, statisch/Shared und Tests ON/OFF;
104 bestandene CTest-Suiten. Installation, alle öffentlichen Header, externe
Erweiterungen, Abhängigkeitsgrenzen und verschobene Prefixe sind enthalten.
Beide vollständigen ToyLisp-Builds, alle 29 Root-Suiten und die separate Qt-freie
Sanskrit-Suite bestehen. Das Matrixskript ist gezielt wiederholbar; Logs und
Zusammenfassung bleiben unter den Build-Verzeichnissen.

**Vorhaben 1 und 2 sind abgeschlossen.** Eine eigenständige Beispielanwendung,
Veröffentlichung in einem eigenen Repository und spätere Qt-6-Unterstützung
bleiben getrennte Folgevorhaben. Windows/macOS und eine neue manuelle
Desktop-Abnahme sind nicht Teil dieses Nachweises.
