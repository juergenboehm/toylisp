# MultiDocument: eigenständiges Widget 2.5

Stand: 1. Dezember 2026. **Etappe 2.5 ist implementiert.** Der vollständige
`multidocument::MultiDocumentEditor` und seine Ansichten gehören jetzt zur
installierbaren Bibliothek. ToyLisp verwendet dieselben Implementierungen über
seine eigenen Editor-, Profil- und Tabadapter. Das ZIP-Format bleibt Version 1.

## Komponenten und Grenze

| Komponente | Inhalt / Abhängigkeiten |
| --- | --- |
| `MultiDocument::Render` | Allgemeiner Text-/HTML-Renderer, Includes, Markdown, CSS, Paketressourcen und Bilddecoder. Nur Core/QtGui; ohne Archive, Sessions oder Widgets verwendbar. |
| `MultiDocument::Widgets` | Meta-Widget, Dateiliste und lokale Aktionen, Quellseiten, Gesamt-/Inhaltsansichten, Bilder, Navigation und Anzeigezustand. Benötigt Sessions, Render und Qt Widgets. |
| ToyLisp | MultiDocumentTab, ToyLispEditorFactory/-Adapter, Registry-/Makrodienste sowie das Sanskrit-Profil mit ToyLispRenderer. |

Beide optionalen Komponenten bleiben standardmäßig OFF. Für das vollständige
Widget werden beide ausdrücklich aktiviert; Widgets ohne Sessions oder Render
wird vor der Abhängigkeitssuche zurückgewiesen. Core, Archive und Sessions
bekommen keine zusätzliche Abhängigkeit. Kein Bibliotheksteil benötigt Network,
Python, Sanskrit, utf8proc oder ToyLisps Editor-Blockhelfer.

Im Bibliotheksordner:

```bash
cmake -S . -B build-widgets -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/quazip" -DMULTIDOCUMENT_BUILD_RENDER=ON -DMULTIDOCUMENT_BUILD_WIDGETS=ON
cmake --build build-widgets
ctest --test-dir build-widgets --output-on-failure
cmake --install build-widgets --prefix /path/to/multidocument-install
```

Ein Fremdprogramm benötigt nur das Paket:

```cmake
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Widgets)
target_link_libraries(myapp PRIVATE MultiDocument::Widgets)
```

Die vollständige Installation enthält 30 öffentliche Header: 13 des Kernels,
9 von Render und 8 von Widgets einschließlich Exportheadern. Core+Render allein
enthält 16. Neu öffentlich sind `htmlrenderer.h` und `imagedecoder.h` unter
`multidocument/`, sowie `multidocumenteditor.h`, `editoroptions.h`,
`localstatestorage.h`, `overallview.h` und `imageview.h`. Render-Typen liegen in
`multidocument::render`, Widget-Typen in `multidocument`.

Composer, CandidateDocument, Paketkataloge, ObjectView, Navigationseinträge und
das lokale JSON-Schema bleiben private Implementierung unter `src/render/`
bzw. `src/widgets/`. Das Meta-Widget hält seinen Zustand in einer privaten
Implementierung; deren Header werden nicht installiert. Gezielte interne Tests
im ToyLisp-Repository dürfen sie gezielt einbinden, installierte Verbraucher nicht.

## Konstruktion und Host-Vorgaben

```cpp
#include <multidocument/multidocumenteditor.h>
#include <multidocument/localstatestorage.h>

multidocument::MultiDocumentEditorOptions options;
options.localStateStorage =
    std::make_shared<multidocument::SettingsStateStorage>("MyOrg", "MyApp");
auto *editor = new multidocument::MultiDocumentEditor(parent, options);
```

| Optionsfeld | Default / Aufgabe |
| --- | --- |
| `initialDocument` | Neutrales neues MultiDocument mit main.txt/style.css; alternativ validierter Anfangsbestand. |
| `archiveStore` | Regulärer ArchiveStore; injizierbare atomare Ausgabe bleibt testbar. |
| `editorFactory` | Ohne Vorgabe PlainTextEditorFactory mit QPlainTextEdit. |
| `renderer` | Ohne Vorgabe neutraler HtmlRenderer; dieselbe Instanz bedient Gesamt- und Inhaltsansichten. |
| `localStateStorage` | Ohne Vorgabe keine lokale Persistenz. Ein gemeinsamer Speicher kann mehrere Widgets bedienen. |
| `viewFont` | Ohne Vorgabe Qt-Schrift; optionale Vorgabe für QTextBrowser-Ansichten. |

Die Text-/Adapter-APIs geben QPlainTextEdit bzw. SourceEditorAdapter zurück.
Die [Factory-Besitzregeln](editor-factories.md) gelten weiter: direkte Bindung an
die vorhandene Inhaltsfassung, getrennte Texthistorien, Abbruch bei Invalidierung
und Freigabe verworfener Redo-Zweige. Das Widget besitzt seine Session. Renderer,
Factory und lokaler Speicher werden über geteilte Zeiger gehalten; ein eigener
Factory-Service muss länger leben als seine Adapter.

`documentStateChanged`, `activeEditorChanged`, `editorCreated`, `diagnostic`
und `navigationChanged` verbinden das Widget mit dem Host. `load`/`save` betreffen
das ganze ZIP. MainWindow und Haupttoolbar gehören zum Host; globale
Zurück/Vorwärts-Aktionen rufen die entsprechenden Widget-Methoden über dessen
Tabadapter auf. Externe Links verwenden weiter den injizierbaren Url-Opener.

## Anzeigezustand und Ressourcen

`LocalStateStorage` transportiert nur einen Schlüssel und begrenzte Metadatenbytes.
`SettingsStateStorage` bietet entweder ausdrücklich benannte Organisation/Anwendung
oder eine ausdrücklich benannte Settings-Datei mit Format. Es verwendet frische
QSettings-Instanzen je Operation, sodass auch umgeleitete Testpfade gelten.
Es wählt keinen ToyLisp-Namensraum und verändert keine globalen Qt-Settings.

Das bisherige [Anzeigeformat](display-state.md) einschließlich Schlüsselbildung,
Größengrenzen und Validierung bleibt erhalten. Das Widget erfasst Metadaten nach
erfolgreichem Speichern und auf `saveDisplayState()`; der Host ruft diese Methode
erst nach angenommenem Tab-/Anwendungsschließen auf. Fehler des Metadatenspeichers
gehen an `diagnostic`, machen aber keinen erfolgreichen ZIP-Save nachträglich
fehlerhaft. Fehlende, beschädigte und unpassende Metadaten werden ignoriert.
Quellen, Undo, Jobs und gerenderte Ergebnisse werden dort nie gespeichert.

Die beiden Datei-Undo-/Redo-SVGs gehören zum Widgets-RCC unter
`:/multidocument/icons/`. Statische Verbraucher bekommen die Registrierung beim
Erzeugen des Widgets; Shared-Builds verwenden die RCC-Initialisierung. Andere
Symbole kommen wie bisher aus QStyle. Keine Bibliothek erwartet ToyLisps icons.qrc.

Die allgemeine Komposition enthält keine feste Schriftfamilie/-größe mehr.
`RenderProfile::defaultFont` ist eine optionale Dokumentvorgabe; Benutzer-HTML/CSS
behält seine Qt-Auflösung. ToyLisps Host-Optionen und Sanskrit-Profil wählen die
bisherige DejaVu Sans mit 12 Punkt ausdrücklich. Das neutrale Profil verwendet
Qt-Vorgaben. Der öffentliche ImageDecoder behält sämtliche SVG-Prüfungen und
Pixelgrenzen; Bildansicht und eingebettete Ressourcen verwenden denselben Decoder.

## ToyLisp-Integration

`toylisp::multiDocumentEditorOptions(registry, store, renderer)` stellt
ToyLispEditorFactory, Sanskrit-Initialbestand, ToyLispRenderer, Ansichtsschrift
und `SettingsStateStorage("ToyLisp", "ToyLisp")` zusammen. Alle Erzeugungsstellen
verwenden diese Host-Funktion. Der frühere Registry-Konstruktor entfällt; die
Bibliothek kennt EvaluatorRegistry nicht. Bestehende lokale Profile bleiben
wegen identischer Settings-Zuordnung und Schlüssel lesbar.

`src/ui/multidocument/` enthält nur den Tabadapter, ToyLisp-Editoranbindung und
einen anwendungsinternen Weiterleitungsheader. `src/multidocument/render/`
enthält die ToyLisp-Quellerweiterung, gespeicherte Blockerkennung und literal
formatierte Ausgaben sowie ToyLispRenderer. Der allgemeine Renderer wird einmal
in MultiDocument::Render gebaut; das frühere toylisp_multidocument_render-Target
entfällt. Sanskrit-Regeln bleiben in `src/multidocument/sanskrit/`.

## Prüfung und nächster Schritt

Die neue `multidocument_widget_tests`-Suite prüft ohne ToyLisp neutralen Editor,
Dateispeicherung und RCC-Symbole, Gesamt-/Inhalts-/Bildansichten, interne/externe
Navigation, letzte gültige Ansicht bei Renderfehlern, Reparatur durch Text-Undo,
Anzeigezustand über einen injizierten Speicher sowie nicht fatale Schreibfehler.
Die Render-Vertragssuite prüft zusätzlich den öffentlichen HtmlRenderer und
ImageDecoder, Ressourcenlebensdauer und unveränderte Ergebnisse bei Fehlern.

Eigenständige statische und Shared-Builds prüfen zusätzlich installierte
Fremdprogramme mit vollständigem Widget, ZIP-Roundtrip und Settings, einzelne
öffentliche Header, externe Factories und verschobene Installationsprefixe.
Core-only und Core+Render bleiben getrennte Konfigurationen. Die bestehende
ToyLisp-End-to-End-Suite prüft die Anwendungsadapter weiter einschließlich echter
Makro-Worker, Sanskrit-Ausgabe und lokaler Wiederherstellung.

Die konkrete Abnahme dieses Schritts steht im
[Auslagerungsplan](library-extraction.md#16-abschluss-von-25). Die anschließende
[Abnahme 2.6](library-acceptance-2.md) prüft beide Betriebsarten gemeinsam und
wiederholt die erweiterte Matrix. Der historische Nachweis für 2.5 behauptet
keinen damaligen vollständigen Matrixlauf. Qt 6,
Windows/macOS und eine eigene veröffentlichte Beispielanwendung bleiben spätere
Arbeit. Eine neue manuelle Desktop-Abnahme gehört nicht zu diesem Schritt.
