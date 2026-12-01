# MultiDocument: Renderer-Vertrag 2.1

Stand: 1. Dezember 2026. **Etappe 2.1 ist implementiert.** Die wiederverwendbare
QtGui-Komponente `MultiDocument::Render` enthält den Renderer-Vertrag und
allgemeine Ergebnis-/Diagnosetypen. Die bestehenden Gesamt- und Inhaltsviews
verwenden ihn bereits. Seit [2.5](widgets.md) ist auch der allgemeine
Text-/HTML-Renderer Teil der Bibliothek. Seit [2.2](source-extensions.md) gehören der neutrale Parser und
Quellerweiterungen ebenfalls zu Render. Seit [2.3](profiles.md) sind RenderProfile
und ParagraphClassifier ergänzt; Sanskrit-Regeln und Initialisierung sind getrennt.

## Komponente und Typen

`MULTIDOCUMENT_BUILD_RENDER=ON` aktiviert die Komponente, einschließlich
HtmlRenderer und ImageDecoder seit 2.5. Der Default bleibt OFF.
ToyLisp aktiviert die Komponente ausdrücklich. Render benötigt nur Core und
QtGui: kein Archive, Sessions, Widgets, Network, Sanskrit oder Editor-Blockhelfer.
Core bleibt QtCore-only. Die bestehenden Komponentenoptionen behalten ihre
Bedeutung; Core-only benötigt weiterhin weder QtGui noch QuaZip.

Die Komponente ist ebenso statisch oder Shared baubar und installierbar wie die
bisherigen. Ein Verbraucher verwendet beispielsweise:

```cmake
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Render)
target_link_libraries(myapp PRIVATE MultiDocument::Render)
```

Die öffentlichen Header sind `multidocument/renderer.h`,
`multidocument/renderdata.h` und der generierte `multidocument/render_export.h`;
seit 2.2 zusätzlich `source.h`, `sourceparser.h` und `sourceextension.h`,
seit 2.3 `renderprofile.h`, seit 2.5 `htmlrenderer.h` und `imagedecoder.h`.
Alle Typen liegen im C++-Namespace `multidocument::render`.

| Typ | Vertrag |
| --- | --- |
| `RenderRequest` | Geliehener konstanter MultiDocument-Wertsnapshot und optionale Objekt-ID. Eine leere ID wählt das markierte Hauptdokument. |
| `Renderer` | Allgemeine Basisklasse. Öffentliches `render()` regelt transaktionale Veröffentlichung; eine Ableitung implementiert das geschützte `build()`. |
| `RenderResult` | Polymorpher Eigentümer eines fertigen QTextDocument samt benötigtem Ressourcenstand und Metadaten. |
| `SourceSpan`, `Diagnostic`, `SourceMapping` | Ursprünglicher interner Quellpfad, UTF-16-Positionen, Diagnose und bereichsweise HTML-Zuordnung. |
| `ReferenceKind`, `PackageReference` | Vorbereitete Referenzart, Ursprung, stabile Ziel-ID, besuchter Pfad und kanonische URL. |

Die Quell-/Referenztypen sind aus der bisherigen Render-Implementierung
übernommen. Ihr Layout und die Diagnoseformatierung bleiben erhalten.
Gespeicherte Auswertungen und Sanskrit-Daten sind keine Typen dieser öffentlichen
Schnittstelle. 2.2 ergänzt allgemeine Parserknoten und Erweiterungstypen. Eine
Installation mit Core/Archive/Sessions/Render enthält seit 2.5 insgesamt 22
öffentliche Header (2.1: 16, 2.2: 19, 2.3: 20); ohne Render bleiben es 13.
Widgets ergänzt acht weitere Header.

## Aufruf und Fehler

```cpp
std::unique_ptr<multidocument::render::RenderResult> result;
multidocument::render::Diagnostic error;
const multidocument::render::RenderRequest request{snapshot, objectId};
const bool ok = renderer.render(request, result, error);
```

Der Aufruf ist synchron im besitzenden QtGui-Thread; in ToyLisp ist dies der
GUI-Thread. Es werden weder Ereignisse verarbeitet noch Worker, Evaluatoren,
Makros oder Provider gestartet. Der Renderer liest allein den übergebenen
Bestand. Er öffnet keine Archiv-/Quelldateien und erhält keine Sitzung oder
Quell-QTextDocuments. `RenderRequest` und sein Snapshot dürfen nicht über den
Aufruf hinaus gespeichert werden.

`render()` verwirft eine alte Diagnose und baut zuerst ein lokales Ergebnis.
Eine konkrete Ableitung gibt bei einem Fehler kein Ergebnis und eine Diagnose
zurück. Auch ein Ergebnis zusammen mit einer Fehlerdiagnose wird verworfen.
Ein fehlendes Dokument, ein QObject-Parent am Dokument oder eine fehlende
Paketvalidierung werden als Vertragsfehler gemeldet. In all diesen Fällen bleibt
der bisherige Ausgabezeiger unverändert. Ohne konkrete Diagnose nennt ein
Vertragsfehler möglichst den gewählten Quellpfad.

Ein Erfolg überträgt das neue Ergebnis an den Aufrufer. Leere HTML-/Mapping-
Metadaten sind für einen Renderer ohne HTML-Zwischenstufe möglich. Vorbereitete
Links müssen dagegen mit dem tatsächlich dargestellten Inhalt übereinstimmen,
damit der Navigator sie verwenden kann.

## Eigentum und Ressourcen

`RenderResult::document()` ist ein stabiler geliehener Zeiger für die Lebensdauer
des Ergebnisses. Das Dokument hat keinen QObject-Parent. Der konkrete
Ergebnistyp besitzt es; ein Browser darf es anzeigen, aber nicht übernehmen.
Vor Freigabe des Ergebnisses wird es vom Browser abgehängt. Auswahl, Layout und
Ansichtsfont dürfen die Darstellung verändern, keine Quellen oder Quellhistorien.

Das Ergebnis hält auch sämtliche später benötigten Ressourcen selbst am Leben,
einschließlich verzögerter Qt-Anforderungen. Renderer, Snapshot, Resolver und
Archivgeräte dürfen danach verschwinden. Ressourcen verschiedener Ergebnisse
bleiben getrennt, auch bei verschiedenen Revisionen desselben Bestands.

`isPackageValidated()` ist die Zusicherung des konkreten Renderers, dass seine
Quellen, Referenzen, Ressourcen und tatsächliche Qt-Dokumenterzeugung erfolgreich
geprüft sind. Die Basisklasse führt keinen zweiten Parser oder Transport ein.
Ein Renderer muss insbesondere externes/Host-Nachladen seines QTextDocument
verhindern, einschließlich Qt-interner Bild-Fallbacks. Der bestehende Adapter
verwendet hierfür unverändert CandidateDocument und PackageResources aus M08/M11.
Automatische Linköffnung im Browser bleibt ausgeschaltet.

Für Navigation gelten weiterhin die ursprüngliche Herkunft, Dokument-UUID,
Objekt-ID und der kanonische interne Pfad aus dem Snapshot. Include-Referenzen
kennzeichnen enthaltene Objekte; Linkreferenzen bestimmen die Ziele. Das ist
keine erneute Auflösung relativ zur Gesamtansicht. Die Dokument-Basis-URL
bezeichnet den gewählten Einstieg im Paketnamensraum.

## ToyLisp-Adapter und Views

`HtmlRenderer` liegt seit 2.5 in `libs/multidocument/src/render/` und implementiert den
Vertrag durch Delegation an die Snapshot-Überladung von Composer. Ein privates
HtmlRenderResult hält den RenderCandidate mit dessen Ressourcenkatalog. Seit 2.3
verwendet er ein explizites neutrales RenderProfile; ToyLispRenderer ist eine
schmale Ableitung, die das Sanskrit-Anwendungsprofil auswählt. Die direkte
Composer-Vorschau ohne Snapshot bleibt für Sprachtests bestehen und ist kein
veröffentlichbares Paket-Ergebnis.

```mermaid
flowchart LR
    S["MultiDocumentSession"] --> V["Wertsnapshot"]
    V --> R["Renderer-Vertrag"]
    R --> T["HtmlRenderer / Composer mit explizitem Profil"]
    T --> E["RenderResult mit eigenem Dokument und Ressourcen"]
    E --> W["OverallView / QTextBrowser"]
```

MultiDocumentEditor nimmt seit 2.5 den Renderer über MultiDocumentEditorOptions
an. Ohne Angabe erzeugt die Bibliothek einen neutralen HtmlRenderer; ToyLisps
Host-Optionen wählen den ToyLispRenderer.
Er teilt denselben Renderer mit seiner Gesamtansicht und allen später erzeugten
Inhaltsviews. Die Views halten ihn ebenfalls über shared_ptr; Rückverweise auf
Widgets oder Sitzung sind im Vertrag nicht vorgesehen.

OverallView kennt keinen Composer oder RenderCandidate mehr. Sichtbarkeits-
Debounce, Fehler/Reparatur, letzter guter Stand, Leseposition und Revisionstest
bleiben dort. Überholte Ergebnisse und Fehler werden weiterhin nicht
veröffentlicht. Historien, Makrojobs, Navigation und lokale Wiederherstellung
bleiben Aufgaben der Widget-/Hostschicht und werden nicht in den Renderer verschoben.

## Nachweis für 2.1

Ausgeführt unter Linux mit Qt 5.15.13, CMake 3.28.3 und GCC 13.3:

- `multidocument_render_contract_tests`: neun bestandene Qt-Prüfungen, darunter
  Erfolg, Ergebnis-/Dokumentbesitz nach Ende von Renderer/Snapshot und sechs
  Fehlerformen mit Erhalt des alten Ergebnisses.
- Ein anderer Test-Renderer wird im echten MultiDocumentEditor injiziert und
  sowohl für Gesamt- als auch Inhaltsview verwendet. Unvalidierte Ergebnisse
  erhalten die sichtbare letzte gültige Fassung; Quellen/Undo bleiben erhalten.
  Die gemeinsame Renderer- und Dokumentlebensdauer wird geprüft.
- Die Ressourcensuite vergleicht den Adapter mit dem bestehenden Composer und
  lädt Bildpixel noch nach Ende von Snapshot, Renderer und Vergleichskandidat.
  Quellenzuordnung, Referenzen, explizite Einstiege und Fehlererhalt sind enthalten.
- Eigenständige Core+Render-Builds ohne Archive/Sessions/QuaZip:
  `build/multidocument-render` und `build/multidocument-render-shared`, jeweils
  4/4 CTest-Suiten bestanden. Dazu gehören tatsächliche externe Unterklassen,
  installierte Einzelheader, Prefix-Verschiebung und selektive Paketsuche.
- Core-only mit deaktivierter QtGui-/QuaZip-Suche: 3/3 Suiten bestanden.
  Beide vollständigen ToyLisp-Builds einschließlich CLion und alle 25 Root-
  CTest-Suiten sind bestanden. Die View-Suite hat jetzt 19, die Ressourcen-
  Suite 55 bestandene Qt-Prüfungen.

Windows und macOS sind weiterhin unbestätigt; Qt 6 bleibt vertagt. Die Abnahme
1.4 bleibt ein historischer Kernel-Nachweis. Ihr Matrixskript aktiviert Render
nicht; dessen neue Prüfungen sind oben separat ausgewiesen. Die anschließende
[Etappe 2.2](source-extensions.md) ist ebenfalls umgesetzt; ihr Nachweis ist dort
getrennt dokumentiert. Auch das [Sanskrit-Profil 2.3](profiles.md) ist umgesetzt.
