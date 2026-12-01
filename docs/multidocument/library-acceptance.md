# MultiDocument-Bibliothek: Abnahme 1.4

Stand: 1. Dezember 2026. **Etappen 1.1–1.4 sind abgeschlossen.** Core, Archive
und Sessions sind innerhalb von ToyLisp und als eigenständige installierbare
Bibliothek abgenommen. Die öffentliche Schnittstelle und Implementierungen aus
dem committed Stand 1.3 bleiben unverändert. Rendering und Widgets folgten in 2.x; die spätere gemeinsame
[Abnahme 2.6](library-acceptance-2.md) erweitert die Matrix auf alle fünf Komponenten.

Grundlage sind die Prüffälle K01–K11 im [Bibliotheksplan](library-extraction.md).
Die Produktabnahme M01–M14 und deren manuelle Desktop-Nachweise bleiben separat
im [Abnahmeprotokoll](acceptance.md).

## Ausgeführte Matrix

Ausgeführt unter Linux mit CMake 3.28.3, GCC 13.3, Qt 5.15.13 und QuaZip 1.7.2
für Qt5. Das Skript `acceptance-matrix.cmake` wird bei aktivierten Bibliothekstests
generiert; es ist wegen der sonst entstehenden Rekursion kein eigener CTest-Test.
Es konfiguriert unabhängige Build-Verzeichnisse mit gesperrter Widgets-/Network-
Suche, baut und führt die jeweilige CTest-Gruppe aus. Tests-OFF-Konfigurationen
sperren zusätzlich Qt Test und dürfen keinen CTest-Einstieg erzeugen.

| Komponenten | Konfiguration | Bibliothekstyp | Tests ON | Tests OFF ohne Qt Test |
| --- | --- | --- | --- | --- |
| Core | Debug | statisch | 3/3 bestanden | Build bestanden |
| Core | Debug | Shared | 3/3 bestanden | Build bestanden |
| Core + Archive | Debug | statisch | 4/4 bestanden | Build bestanden |
| Core + Archive | Debug | Shared | 4/4 bestanden | Build bestanden |
| Core + Archive + Sessions | Debug | statisch | 5/5 bestanden | Build bestanden |
| Core + Archive + Sessions | Debug | Shared | 5/5 bestanden | Build bestanden |
| Core | Release | statisch | 3/3 bestanden | Build bestanden |
| Core | Release | Shared | 3/3 bestanden | Build bestanden |
| Core + Archive | Release | statisch | 4/4 bestanden | Build bestanden |
| Core + Archive | Release | Shared | 4/4 bestanden | Build bestanden |
| Core + Archive + Sessions | Release | statisch | 5/5 bestanden | Build bestanden |
| Core + Archive + Sessions | Release | Shared | 5/5 bestanden | Build bestanden |

Ergebnis: **24 Builds und 48 CTest-Suiten bestanden.** Core-Konfigurationen
sperren QtGui und QuaZip, Archive-Konfigurationen QtGui. Die drei fachlichen
Regressionen behalten 91 Modell-, 50 Archiv- und 48 Session-Prüfungen ohne Skip.

## Öffentliche Schnittstelle und Paket

Die vollständige Installation enthält neun fachliche Header, drei generierte
Exportheader und `version.h`; Core allein sieben, Core plus Archive zehn.
Jeder dieser Header wird in einer eigenen Übersetzungseinheit geprüft. Die
fachlichen Typen, Besitzregeln, Dateiformate und Methoden bleiben wie in 1.3.

Die zwei technischen Testsuiten sind für 1.4 vervollständigt:

- Quellbaum-Verbraucher übernehmen jetzt `BUILD_SHARED_LIBS` aus dem geprüften
  Build. Zuvor bauten diese Unterprojekte selbst im Shared-Lauf statisch;
  installierte Shared-Verbraucher waren bereits in 1.3 tatsächlich geprüft.
  Die Tests kontrollieren nun den Typ jedes geladenen Targets und die
  weitergereichten statischen Exportdefinitionen. C++17 wird bei einem
  unveränderten Hostdefault von C++11 transitiv bereitgestellt; Qt Test bleibt
  für Verbraucher deaktiviert.
- Installierte Verbraucher verwenden nach Verschieben des Prefix ausschließlich
  `find_package` und die öffentlichen Targets. Der Testpfad enthält ein
  Leerzeichen. Neben der inkrementellen Suche im Hauptprojekt wird dieselbe
  Komponente aus zwei Unterverzeichnissen erneut gesucht.
- Die exakte Paketversion wird angenommen; eine höhere Patch- und eine andere
  Minor-Version werden zurückgewiesen. Fehlendes QuaZip bei statischem Archive
  und fehlendes QtGui bei Sessions werden auch bei nichtfataler Paketsuche über
  `MultiDocument_FOUND` und die Diagnose gemeldet.
- Bereits vorhandene Prüfungen bleiben enthalten: fehlende Pflicht-/optionale
  und unbekannte Komponenten, Core-Suche ohne QtGui/QuaZip auch aus dem vollen
  Paket, Shared-Archive ohne QuaZip-Suche, ZIP-/atomare I/O, aktuelle Snapshots,
  Text-Undo/Saved-Vergleich und QObject-Signale. Die Metadatenprüfung schließt
  jetzt zusätzlich die äußeren ToyLisp-Quell-/Build-Pfade aus.

## Zuordnung K01–K11

| Prüffall | Nachweis und Ergebnis |
| --- | --- |
| K01 | Eigenständige volle Builds für Debug/Release, statisch/Shared, ohne Widgets, Network, Sanskrit oder utf8proc: bestanden. |
| K02 | Core-only ohne QtGui/QuaZip, Tests ON/OFF und ohne Qt Test bei OFF: bestanden. |
| K03 | Core + Archive ohne QtGui; Sessions ON mit Archive OFF erklärt zurückgewiesen: bestanden. |
| K04 | ToyLisp baut dieselben drei Bibliotheken einmal und nutzt die öffentlichen Targets; bisherige CTest-Namen bleiben bestehen: bestätigt. |
| K05 | Getrennte installierte Verbraucher mit tatsächlichem Load/Save/Snapshot und atomarer Ausgabe: bestanden. |
| K06 | Alle öffentlichen Header einzeln übersetzbar; explizite Headerliste ohne private oder Anwendungsheader: bestanden. |
| K07 | Selektive, wiederholte und inkrementelle Komponentensuche, fehlende Komponenten/Abhängigkeiten: bestanden. |
| K08 | Tatsächlich statische und Shared-Verbraucher, passende Exportdefinitionen und erfolgreiche Link-/Laufzeitprüfung in Debug/Release: bestanden. |
| K09 | Modell-/Archiv-/Session-Regressionen mit Fehlern, Abbrüchen, Bytes, Identitäten und beiden Historien: bestanden. |
| K10 | Beide vollständigen ToyLisp-Builds; alle 24 Root-CTest-Suiten; separate Qt-freie Sanskrit-Suite 1/1: bestanden. |
| K11 | Paketverwendung nach Prefix-Verschiebung und Prüfung installierter Schnittstellen auf Quell-/Build-Pfade: bestanden. |

## Wiederholung und Artefakte

Aus dem ToyLisp-Root, nach Konfiguration der unabhängigen Bibliothek gemäß
[Entwicklungsreferenz](../development.md):

```bash
cmake -P build/multidocument/tests/acceptance-matrix.cmake
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build cmake-build-debug
cmake --build build/sanskrit-core
ctest --test-dir build/sanskrit-core --output-on-failure
git diff --check
```

Matrix-Builds, Installationen und Phasenlogs stehen unter
`build/multidocument/tests/acceptance matrix/`. Jeder Fall besitzt
`configure.log`, `build.log` und bei Tests ON `test.log`. Die Detailprotokolle
der Tests liegen wie üblich unter `Testing/Temporary/LastTest.log`.
Mit `-DMATRIX_CONFIGURATIONS=Release` vor `-P` lässt sich ein Teil der Matrix
ausführen; dies ersetzt nicht den hier dokumentierten vollständigen Lauf.

Die vollständige ToyLisp-Suite läuft offscreen und offline. Lokale TCP-Tests
und atomare Dateioperationen wurden außerhalb der eingeschränkten Sandbox
ausgeführt. Native Dateidialoge oder externe Browser wurden dabei nicht neu
manuell geprüft. Testdaten und Einstellungen bleiben in isolierten temporären
Verzeichnissen, Installationen unter den Build-Verzeichnissen. Dokumentationslinks,
Formatierung und Whitespace sind geprüft.

Windows und macOS sind nicht verifiziert; Qt 6 bleibt vertagt. Die Abnahme macht
keine neue langfristige ABI-Zusage für Version 0.1.0. Der nächste Abschnitt des
Vorhabens beginnt mit 2.1, dem allgemeinen Renderer-Vertrag.
