# MultiDocument-Bibliothek: Abnahme 2.6

Stand: 1. Dezember 2026. **Etappen 2.1–2.6 sind abgeschlossen.** Abgenommen sind Renderer,
Quellerweiterungen, Anwendungsprofile, Editor-Factory und vollständiges Widget.
Die historische [Kernelabnahme 1.4](library-acceptance.md) und die
[Produktabnahme M01–M14](acceptance.md) bleiben eigene Nachweise.

## Umfang der gemeinsamen Abnahme

| ID | Prüfung |
| --- | --- |
| E01 | Core, Archive und Sessions bleiben ohne Widgets/Network verwendbar; Core ohne QtGui/QuaZip, Archive ohne QtGui. |
| E02 | Core+Render baut und läuft ohne Archive, Sessions, Widgets, Network und QuaZip; der allgemeine Renderer kennt keine ToyLisp-/Sanskrit-Regeln. |
| E03 | Das vollständige neutrale Widget bearbeitet Quellen mit QPlainTextEdit, stellt Text/HTML/Bilder dar und bietet Dateiaktionen, Navigation und optionale lokale Wiederherstellung. |
| E04 | Ein Fremdprogramm verwendet eigene Renderer, Quellerweiterungen, Absatzklassifikatoren und Editor-Factories über öffentliche installierte Schnittstellen. |
| E05 | Eigener Editor und eigener Renderer funktionieren gemeinsam im Meta-Widget; der Renderer liest den aktuellen ungespeicherten Quellstand. Ein Fehler erhält die letzte gültige Ansicht, Reparatur aktualisiert sie. |
| E06 | Dasselbe ZIP wird vom neutralen Editor nach ToyLisp und zurück bearbeitet; Darstellung unterscheidet sich wie konfiguriert, Quellen, IDs, Rollen, CSS und Binärpayloads bleiben erhalten. |
| E07 | ToyLisp behält Editor-Makros, Auswertungen, gespeicherte Sanskrit-Darstellung, Job-Abbruch, beide Undo-Arten, Navigation und lokale Wiederherstellung. |
| E08 | Debug/Release, statische/Shared-Bibliotheken und Tests ON/OFF bauen; ohne Tests wird Qt Test nicht gesucht. |
| E09 | Installation, Verschieben des Prefix, selektive/wiederholte Komponentensuche, fehlende Komponenten/Abhängigkeiten und einzeln übersetzbare öffentliche Header funktionieren. |

Die Bibliotheks-API und Produktionsimplementierung bleiben gegenüber dem
committed Stand 2.5 unverändert. 2.6 erweitert die wiederholbaren Prüfungen und
dokumentiert deren gemeinsame Abnahme; eine Beispielanwendung oder ein neues
GitHub-Repository gehört nicht zu diesem Schritt.

## Matrix und Wiederholung

`acceptance-matrix.cmake` umfasst jetzt fünf Komponentenkonfigurationen, jeweils
Debug/Release, statisch/Shared und Tests ON/OFF: **40 Builds**. Die 20 Builds mit
Tests führen insgesamt **104 CTest-Suiten** aus; die 20 anderen sperren Qt Test.
Network ist überall gesperrt; Widgets wird nur in der vollständigen
Widgets-Konfiguration zugelassen. Render allein sperrt Archive/Sessions/QuaZip.

| Komponentenkonfiguration | Suiten je Tests-ON-Fall | Tests-OFF-Fall |
| --- | --- | --- |
| Core | 3 | Build ohne QtGui/QuaZip/Qt Test |
| Core + Archive | 4 | Build ohne QtGui/Qt Test |
| Core + Archive + Sessions | 5 | Build ohne Widgets/Qt Test |
| Core + Render | 5 | Build ohne Archive/Sessions/Widgets/QuaZip/Qt Test |
| Core + Archive + Sessions + Render + Widgets | 9 | Build ohne Qt Test |

Das Skript wird mit aktivierten Bibliothekstests generiert und bleibt außerhalb
von CTest, damit die Matrix nicht rekursiv gestartet wird. Aus dem ToyLisp-Root
mit den lokal eingerichteten Abhängigkeiten:

```bash
cmake -S libs/multidocument -B build/multidocument -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr
cmake --build build/multidocument
cmake -DMATRIX_PARALLEL=4 -P build/multidocument/tests/acceptance-matrix.cmake
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build cmake-build-debug
cmake --build build/sanskrit-core
ctest --test-dir build/sanskrit-core --output-on-failure
git diff --check
```

Portable Präfixe und Voraussetzungen stehen im
[Bibliotheks-README](../../libs/multidocument/README.md).
`MATRIX_PARALLEL` begrenzt die Build-Parallelität je Fall (Default 2);
`MATRIX_CONFIGURATIONS` und `MATRIX_COMPONENTS` wählen Teilmengen.
`MATRIX_ROOT` wählt ein anderes Ergebnisverzeichnis. Teilmengen ersetzen keine
vollständige Abnahme. Beispiel für die bisherige Kernelmatrix:

```bash
cmake '-DMATRIX_COMPONENTS=Core;Archive;Sessions' -P build/multidocument/tests/acceptance-matrix.cmake
```

Default-Artefaktpfad ist `build/multidocument/tests/acceptance matrix/`, mit
`configure.log`, `build.log` und bei Tests ON `test.log` pro Fall. `summary.cmake`
listet nach erfolgreichem Abschluss die Fallnamen, Build- und Suitenanzahl.
Installationen, Verbraucher, ZIPs und Screenshots bleiben unter Build- oder
Temporärverzeichnissen, außerhalb der versionierten Quellen.

## Zusätzliche Betriebsprüfungen

Der installierte Widgets-Verbraucher kompiliert seine eigenen FixtureRenderer,
FixtureEditorFactory, FixtureSourceExtension und FixtureParagraphClassifier ohne
ToyLisp oder Qt Test. Im selben Meta-Widget bearbeitet sein eigener Editor eine
geladene Quelle; der eigene Renderer bekommt die aktuelle ungespeicherte Fassung.
Erzwungener Renderfehler und Reparatur prüfen den letzten gültigen Stand. Die
Quellerweiterung und der Klassifikator werden außerdem durch den tatsächlichen
HtmlRenderer ausgeführt. Diese Prüfung läuft sowohl aus dem Quellbaum als auch
nach Installation und Prefix-Verschiebung, statisch und Shared.

`neutralToyLispInterchange` erweitert die ToyLisp-End-to-End-Suite um zwei Fälle:
Text- und HTML-Hauptdokument. Ein neutrales Widget speichert ein Paket mit
Include, gespeichertem Versbericht, CSS, SVG sowie Audio-/Binärbytes. ToyLisp
öffnet genau dieses Archiv und zeigt die Sanskrit-Tabelle, während der neutrale
Renderer die Marker als Text behandelt. Keine Ansicht startet Analysejobs.
Nach Quellbearbeitung in beiden Betriebsarten öffnet ein neues neutrales Widget
das ZIP erneut. Snapshotvergleich, Text-Undo und Datei-Undo prüfen dabei aktuelle
Bytes, Identitäten, Rollen und erhaltene Editorbindung. Die zusätzlichen Daten
sind synthetisch; Audio wird nur als unveränderliche Bytes verwaltet.

Die bisherigen vollständigen M14-Fälle prüfen weiterhin reale Qt-Dateidialoge,
Konflikte, Include-/Buildfehler, Bildwechsel, Navigation, lokale Wiederherstellung
und den echten Python-Makroworker neben einem gewöhnlichen Editortab. Der
neutrale Bibliotheksbetrieb benötigt weder Python noch Evaluator-/Makrodienste.

## Ausführung und Grenzen

Ausgeführt unter Linux mit Qt 5.15.13, QuaZip 1.7.2 für Qt5, CMake 3.28.3
und GCC 13.3. **Alle 40 Builds und 104 CTest-Suiten sind bestanden.** Die
vollständige Matrix enthält auch die erneut ausgeführten Kernelkonfigurationen.
Die bestehende Abnahme 1.4 bleibt deren historischer Nachweis.

| Konfiguration | Debug statisch / Shared | Release statisch / Shared | Tests-OFF-Builds |
| --- | --- | --- | --- |
| Core | jeweils 3/3 Suiten | jeweils 3/3 Suiten | 4/4 bestanden |
| Core + Archive | jeweils 4/4 | jeweils 4/4 | 4/4 bestanden |
| Core + Archive + Sessions | jeweils 5/5 | jeweils 5/5 | 4/4 bestanden |
| Core + Render | jeweils 5/5 | jeweils 5/5 | 4/4 bestanden |
| Vollständige Widgets-Komponente | jeweils 9/9 | jeweils 9/9 | 4/4 bestanden |

Die Bibliothekssuiten zählen 99 Modell-, 50 Archiv-, 49 Session-, 8 Widget-,
14 Factory-, 37 Quellerweiterungs- und 13 Render-Vertragsprüfungen, jeweils ohne
Skip. Paket-/Verbraucherprüfungen sind zusätzlich in den CTest-Anzahlen enthalten.
Die vollständigen Builds in build und cmake-build-debug sind erfolgreich;
alle **29 ToyLisp-CTest-Suiten** und die separate **Qt-freie Sanskrit-Suite 1/1**
bestehen. Die erweiterte End-to-End-Suite hat sechs bestandene Qt-Prüfungen,
einschließlich der zwei bisherigen M14- und zwei neuen Austauschfälle.

| Kriterien | Konkreter bestandener Nachweis |
| --- | --- |
| E01/E02/E08 | 40-Fälle-Matrix mit gesperrten unbenötigten Abhängigkeiten, Tests-OFF und tatsächlichen statischen/Shared-Verbrauchern. |
| E03 | multidocument_widget_tests, editor_factory_tests sowie die bestehenden View-, Medien-, Navigations- und Wiederherstellungssuiten. |
| E04/E05 | Build-tree- und installierte Widgets-Verbraucher mit gemeinsam injizierter externer Factory/Renderer, Fehler/Reparatur und fremden Quellerweiterungen/Klassifikatoren. |
| E06 | neutralToyLispInterchange(text-main/html-main), vollständig bestanden. |
| E07 | Beide Anwendungs-Builds und alle 29 Root-Suiten, darunter Makro-/Editor-/Profiltests und vollständige M14-Abläufe. |
| E09 | Installationstests in jedem Tests-ON-Fall, alle 30 öffentlichen Header des vollen Pakets, Prefix-Verschiebung und Komponenten-/Versions-/Abhängigkeitsfehler. |

Tests mit atomaren Dateioperationen und lokalen TCP-Verbindungen wurden
außerhalb der eingeschränkten Sandbox ausgeführt. Whitespace und lokale
Dokumentationslinks sind geprüft. Produktionsquellen und öffentliche Header
haben gegenüber 2.5 keine Änderungen.

Offscreen-Tests bestätigen keine neue manuelle native Dialog- oder Browserprüfung.
Die bisherigen Benutzerbestätigungen bleiben im Produkt-Abnahmeprotokoll.
Windows/macOS und Qt 6 bleiben unbestätigt; Version 0.1.0 erhält keine neue
langfristige ABI-Zusage. Eine eigene Beispielanwendung und Veröffentlichung
bleiben spätere Vorhaben nach gesondertem Auftrag.
