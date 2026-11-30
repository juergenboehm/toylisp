# MultiDocument: Abnahme der ersten Ausbaustufe

Stand: 30. November 2026. M01–M14 sind implementiert. Die automatisierte
Gesamtabnahme ist abgeschlossen. Native Dateidialoge und den tatsächlichen
externen Browserstart hat der Benutzer erfolgreich geprüft und bestätigt.
Eine Windows-Abnahme wurde nicht durchgeführt.

## Zusammenhängender Ablauf — X01 und X02

`tests/multidocumentacceptancetests.h/.cpp` ergänzt die bisherigen fokussierten
Suiten um zwei vollständige Abläufe: einmal mit einer Text-Hauptdatei und einmal
mit einer vollständigen HTML-Hauptdatei. Beide verwenden reale MainWindow-,
MultiDocument-, Editor- und Viewer-Widgets und die normalen Actions/Dialoge.

1. Ein einfacher Texttab berechnet eine Zuweisung mit dem Arithmetik-Evaluator
   und führt das lokale Auswahlmakro aus. Der Texttab bleibt neben der
   Arbeitsmappe geöffnet und wird separat gespeichert.
2. Die neue Arbeitsmappe erhält über den Dateidialog einen Text-Subeditor.
   Dieser greift auf dieselbe Arithmetik-Umgebung zu und führt einen Macro-Block
   mit demselben Python-Dienst aus. Text-Undo/Redo bleibt funktionsfähig.
3. Text, HTML, CSS, SVG, WAV und Binärbytes werden importiert. Die vorhandene
   style.css wird über die Konfliktabfrage ersetzt; ihre Identität bleibt erhalten.
   Hilfsdatei und Bild erhalten per Umbenennen interne Unterverzeichnisse.
   Hauptdokument und Stylesheet werden über die lokalen Actions gewählt.
4. Hilfstext und CSS werden in vollständigen Subeditoren bearbeitet. Die
   Gesamtansicht zeigt verschachtelte relative Includes, Devanagari, vorhandene
   Versausgabe mit sämtlichen Bedeutungen und die eingebettete Grafik.
   Der Text-Haupteinstieg enthält zusätzlich Absatzautomatik, lines und Markdown.
   Das Komponieren verändert weder Quellen noch Historien und startet keine Jobs.
5. Das Bild wird ersetzt und durch Datei-Undo/Redo gewechselt. Anschließendes
   Löschen macht den View-Build fehlerhaft; die letzte gute Darstellung bleibt
   erhalten und der Output nennt den fehlenden Pfad. Datei-Undo und Refresh
   reparieren die Gesamtansicht.
6. Interne Links erreichen Bild, Audio-/Binärdateizeile und eine separate
   HTML-Inhaltsansicht mit Anker. Ein Link aus der eingebundenen Unterdatei
   behält seine relative Basis. Globale Back-/Forward-Actions funktionieren,
   während die Hauptmarkierung erhalten bleibt. Audioexport ist bytegleich.
   Der externe Link wird ausschließlich einem aufzeichnenden Fake-Öffner übergeben.
7. Im schmalen Fenster bleibt das Navigationsmenü über den Toolbarüberlauf
   erreichbar; Datei-Undo/Redo hat weiterhin keine Shortcuts.
8. Nach Speichern, Schließen und Wiederöffnen stimmen Manifest, Objektfolge,
   IDs, Typen und alle Payloadbytes. Die aktive Inhaltsansicht mit Zoom,
   Auswahl und Lesestelle sowie der zuvor verborgene CSS-Editor mit Zoom und
   Wrap werden wiederhergestellt. Historien beginnen frisch; reine Ansicht
   schreibt das ZIP nicht neu. Der einfache Texttab bleibt verwendbar.

Die Daten unter `tests/fixtures/multidocument/acceptance/` sind synthetische
Beispiele. Die vorhandene M09-Versfixture wird wiederverwendet. WAV und
Binärpayload werden temporär erzeugt. Der Test benötigt Python 3 auf PATH,
aber keine zusätzlichen Python-Pakete, Zugangsdaten oder Providerkontakte.
Der tatsächliche native/INI-Settings-Pfad wird vor dem ersten Clear/Save auf
das temporäre Verzeichnis geprüft. Private Sanskrit-Dateien werden nicht gelesen
oder verändert.

## Ausgeführte Prüfungen

| Prüfung | Ergebnis |
| --- | --- |
| CMake-Konfiguration und vollständiger Build in `build` | Erfolgreich mit Qt 5.15.13, GCC 13.3 und QuaZip 1.7.2. |
| Vollständiger CLion-Build in `cmake-build-debug` | Erfolgreich mit demselben Qt-Kit. |
| Vollständiges Offline-CTest | 22/22 Suiten bestanden. Die neue Abnahmesuite hat zwei Szenarien bzw. vier Qt-Testprüfungen einschließlich Setup/Abbau, ohne Skips. |
| Separater Qt-freier Sanskrit-Build | Konfiguration/Build erfolgreich; 1/1 Test bestanden. |
| Neuer Gesamtdurchlauf auf dem X11-Desktop (`xcb`) | Beide Szenarien bestanden; vier Qt-Testprüfungen ohne Warnungen/Skips. |
| Sichtprüfung erzeugter X11-Screenshots | Gesamtansicht, Verse-Tabelle, schmales Fenster/Überlauf, Fehlerzustand und wiederhergestellte Inhaltsansicht geprüft. |
| Unabhängiger Python-`zipfile`-Leser | Beide erzeugten Arbeitsmappen inklusive CRC, Manifestzuordnung und Ressourceneinträgen geprüft. |
| Formatierung und Whitespace | clang-format-Prüfung der neuen C++-Dateien und `git diff --check` erfolgreich. |

Die bisherigen optionalen Skips bleiben eine Live-Providerprobe und acht
Paketproben des Transliteration-Makros, wenn indic-transliteration im gewählten
Probe-Interpreter fehlt. Die neue Standardbibliothek-Makroprüfung läuft vollständig.
Liveabfragen gehören nicht zu dieser Offline-Abnahme.

Die fokussierten Suiten aus M01–M13 decken weiterhin die Gruppen F/A/U/G/E/P/I/C/V/R/B/N/S
des [Testplans](test-plan.md) ab. Dazu gehören auch atomare I/O-Fehler,
Discard/Cancel, defekte Archive/Settings, verspätete Jobs und Lebensdauergrenzen,
die der zusammenhängende Normalablauf nicht alle erneut injiziert.

## Artefakte und Wiederholen

CTest erzeugt im jeweiligen Build-Verzeichnis:

- `toylisp-multidocument-acceptance-text.zip` und `...-html.zip`;
- `...-text-overall.png` und `...-html-overall.png`;
- `...-verse.png`, `...-narrow.png` und `...-error.png`;
- `...-text-reopened.png` und `...-html-reopened.png`.

Alle mit `...` abgekürzten Namen beginnen ebenfalls mit
`toylisp-multidocument-acceptance`. Der zusätzliche X11-Lauf legt seine Artefakte
und `results.txt` separat unter `build/acceptance-x11/` ab. Generierte Dateien
werden nicht eingecheckt. Ein frischer Build kann sie wieder erzeugen:

```bash
ctest --test-dir build --output-on-failure -R toylisp_multidocument_acceptance_tests
```

Zum Ausprobieren das Text-ZIP in ToyLisp öffnen und **Overall view** wählen.
Das Beispiel bleibt ein normales editierbares MultiDocument. Das kopierte ZIP
hat zunächst keinen zum neuen Pfad passenden lokalen Darstellungsstand.
Der absichtlich ausgelöste Fehler ist im fertigen Archiv bereits repariert.

## Desktop-Nachweise und Plattformgrenze

Die zusätzlichen X11-Tests bedienen echte Qt-Fenster und Qt-Widget-Dateidialoge
automatisch. Sie sind kein manueller Nachweis für native Betriebssystemdialoge
oder den Start eines Desktop-Browsers.

- **Native Öffnen-/Speichern-Dialoge:** vom Benutzer am 29. November 2026
  erfolgreich geprüft und für dieses Protokoll bestätigt.
- **Schließen, Save/Discard/Cancel und Toolbarüberlauf:** automatisiert durch
  die bestehenden Suiten und den neuen X11-Durchlauf geprüft.
- **Externer Browserstart:** Übergabe und Fehlerverhalten sind mit Fake-Diensten
  geprüft. Den tatsächlichen Desktop-Start über den externen Testlink hat der
  Benutzer am 30. November 2026 erfolgreich geprüft und bestätigt. Im Beispiel
  führt **Externer Testlink** zur [Qt-Webseite](https://www.qt.io/).
- **Windows:** weder Build noch Desktop-Integration verifiziert.

M14 ergänzt Tests, Fixtures, Screenshots und die Benutzerdokumentation. Es ändert
keine Produktlogik und kein Archivformat. Die später vorgesehenen Fähigkeiten
wie Audiowiedergabe, Grafikbefehle, weitere Fachviews oder LaTeX/PDF bleiben
außerhalb dieser Ausbaustufe.
