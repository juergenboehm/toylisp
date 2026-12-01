# MultiDocument: Build-Abhängigkeiten

Stand: 1. Dezember 2026; M01–M14, Bibliotheksauslagerung 1.4 und Renderer-Vertrag 2.1.

ToyLisp verlangt jetzt Qt **5.15.13 oder neuer innerhalb von Qt5** und
**QuaZip 1.4 oder neuer aus der 1.x-Reihe für Qt5**. Markdown wird mit Qt
verarbeitet. Die eigenständige Qt-freie Sanskrit-Bibliothek braucht weder Qt
noch QuaZip.

`libs/multidocument/cmake/QuaZip.cmake` sucht für Archive das Config-Paket
`QuaZip-Qt5`, sofern kein kompatibles `QuaZip::QuaZip`-Target vorhanden ist.
`MultiDocument::Archive` verwendet dieses Target privat; die UI-Archivfixtures
deklarieren ihre direkte Testabhängigkeit zusätzlich im ToyLisp-Build.
Es gibt keinen FetchContent- oder Download-Fallback. Modell und Manifest liegen
separat im QtCore-only-Target `MultiDocument::Core`.

Die [eigenständige Bibliothek](../../libs/multidocument/README.md) lässt sich
ohne die ToyLisp-Abhängigkeiten konfigurieren. Mit
`MULTIDOCUMENT_BUILD_ARCHIVE=OFF` und `MULTIDOCUMENT_BUILD_SESSIONS=OFF` benötigt
sie nur QtCore, weder QuaZip noch QtGui. Nur Sessions abzuschalten erlaubt
Core plus Archive ohne QtGui. Tests lassen sich mit
`MULTIDOCUMENT_BUILD_TESTS=OFF` auch ohne Qt Test auslassen.

Seit 1.3 kann diese Bibliothek unabhängig installiert und mit
`find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS Sessions)` eingebunden
werden. Ohne Komponentenangabe wird nur Core geladen, auch aus einer vollständigen
Installation ohne Suche nach QtGui/QuaZip. Statisches Archive sucht QuaZip/zlib
für den Linkschritt; Shared-Archive benötigt beim Verbraucher kein QuaZip-
Entwicklungspaket. Laufzeitabhängigkeiten bleiben eigenständige Installationen.
Installations- und Verbraucherkommandos stehen im Bibliotheks-README.

`MULTIDOCUMENT_BUILD_RENDER=ON` aktiviert seit 2.1 die zusätzliche Komponente
`MultiDocument::Render`. Sie benötigt nur Core und QtGui, weder Archive/Sessions
noch QuaZip. Der Default ist noch OFF; ToyLisp aktiviert den Renderer-Vertrag
ausdrücklich. Die Komponente enthält allgemeine Schnittstellen und Ergebnistypen;
die konkrete Text-/Sanskrit-Komposition bleibt zunächst in ToyLisp.

## Vorhandenes Entwicklungspaket verwenden

Eine passende QuaZip-Installation muss für dasselbe Qt-Major gebaut sein.
Auf Ubuntu heißt das Entwicklungspaket üblicherweise `libquazip1-qt5-dev`;
zusätzlich braucht QuaZip die zlib-Entwicklungsdateien. Bei einem eigenen Präfix:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH="/pfad/zu/Qt5.15.13;/pfad/zu/quazip-qt5"
cmake --build build
ctest --test-dir build --output-on-failure
```

Bei einem externen zlib-Präfix kann zusätzlich `-DZLIB_ROOT=/pfad/zur/zlib`
nötig sein. Der Präfix enthält `include/zlib.h` und die passende Bibliothek.
Es wird weder eine globale LD_LIBRARY_PATH- noch eine Qt-Plugin-Pfadänderung
benötigt.

## Auf dieser Workstation eingerichtet

QuaZip **1.7.2** wurde gegen den vorhandenen Qt-5.15.13-Kit als statische Bibliothek
gebaut und ausschließlich unter dem ignorierten `build/dependencies/` abgelegt.
Systempakete und der private Qt-Kit wurden dabei nicht verändert.

| Bestandteil | Pfad |
| --- | --- |
| Download | build/dependencies/downloads/quazip-1.7.2.tar.gz |
| Quellen | build/dependencies/quazip-1.7.2 |
| Build | build/dependencies/quazip-build |
| Installationspräfix | build/dependencies/quazip-qt5 |
| Qt | /home/juergen/Qt/Qt5.15.13 |
| Vorhandene zlib-Entwicklungsdateien | /home/juergen/Qt/BuildDependencies/Qt5.15.13/usr |

Quelle: [QuaZip v1.7.2](https://github.com/stachenov/quazip/releases/tag/v1.7.2).
Der verwendete
[Quellarchiv-Download](https://codeload.github.com/stachenov/quazip/tar.gz/refs/tags/v1.7.2)
hat die SHA-256-Prüfsumme:

```text
5240f4a3475648773ba10af8b0ebe549cbfc5d6de00470a517330a80068a4f78
```

Manuelles, ausdrücklich getrenntes Einrichten vom Projektverzeichnis aus:

```bash
mkdir -p build/dependencies/downloads
curl --fail --location --output build/dependencies/downloads/quazip-1.7.2.tar.gz https://codeload.github.com/stachenov/quazip/tar.gz/refs/tags/v1.7.2
sha256sum build/dependencies/downloads/quazip-1.7.2.tar.gz
tar -xzf build/dependencies/downloads/quazip-1.7.2.tar.gz -C build/dependencies
cmake -S build/dependencies/quazip-1.7.2 -B build/dependencies/quazip-build -DCMAKE_PREFIX_PATH=/home/juergen/Qt/Qt5.15.13 -DCMAKE_INSTALL_PREFIX="$PWD/build/dependencies/quazip-qt5" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DQUAZIP_QT_MAJOR_VERSION=5 -DQUAZIP_FETCH_LIBS=OFF -DQUAZIP_FORCE_FETCH_LIBS=OFF -DQUAZIP_BZIP2=OFF -DQUAZIP_ENABLE_TESTS=OFF -DBUILD_SHARED_LIBS=OFF -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr
cmake --build build/dependencies/quazip-build
cmake --install build/dependencies/quazip-build
```

Die Prüfsumme ist vor dem Entpacken mit dem obigen Wert zu vergleichen. BZip2
und Abhängigkeitsdownloads sind beim lokalen QuaZip-Build ausgeschaltet.
Für das Projekt selbst:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;$PWD/build/dependencies/quazip-qt5" -DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Die Pfade in diesen Befehlen beschreiben nur diese Workstation. Das Projekt
enthält keine fest eingebauten Benutzerpfade für QuaZip. Beim Löschen des ganzen
build-Verzeichnisses verschwindet diese lokale Installation und muss neu
eingerichtet werden; der separate Qt-Kit bleibt erhalten.

CLions Debug-Profil benötigt denselben QuaZip-Präfix zusätzlich zum Qt-Präfix:
`-DCMAKE_PREFIX_PATH="/home/juergen/Qt/Qt5.15.13;/home/juergen/projects/toylisp/build/dependencies/quazip-qt5"`
und auf dieser Workstation gegebenenfalls
`-DZLIB_ROOT=/home/juergen/Qt/BuildDependencies/Qt5.15.13/usr`.
Der CMake-Cache kann das gefundene Paket behalten; nach einem Cache-Reset müssen
die Präfixe weiterhin zur Verfügung stehen.
