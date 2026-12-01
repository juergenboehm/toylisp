# MultiDocument Core, Archive and Sessions

MultiDocument is a C++17 / Qt5 library for a collection of named text and binary
objects, stored as an ordinary ZIP with a version-1 manifest. It provides value
snapshots, atomic archive I/O and widget-independent editing sessions with separate
text and file-action histories. The C++ namespace is `multidocument`.

The library builds independently of ToyLisp. It needs no Widgets, Network,
Sanskrit library, evaluators, Python runtime or utf8proc. Python 3 is optional for
one independent ZIP-reader test. Qt 6 support comes later.

| Target | Requirements | Purpose |
| --- | --- | --- |
| `MultiDocument::Core` | Qt 5.15.13+ Core | Objects, manifest, paths, limits and complete value snapshots. |
| `MultiDocument::Archive` | Core, QuaZip 1.4+ for Qt5 and zlib | Transactional loading, atomic saves and individual export. |
| `MultiDocument::Sessions` | Archive, QtGui | Editable sources, retained content incarnations, file undo/redo and saved-state comparison. |

Rendering, widgets and the ToyLisp adapters remain in the application for now.
Build-tree targets are available; installation, exported symbols and
`find_package(MultiDocument)` follow in extraction step 1.3. The current development
version is 0.1.0. The archive format remains version 1, including its historical
`toylisp-multidocument` identifier and the existing initial main.txt/style.css data.

## Independent build

Run these commands from this directory. CMake 3.16+ and a C++17 compiler are
required. Set dependency prefixes to your own Qt and QuaZip installations; there
is no automatic download. Add `ZLIB_ROOT` if zlib is in a separate prefix.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/qt;/path/to/quazip" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The options `MULTIDOCUMENT_BUILD_ARCHIVE` and `MULTIDOCUMENT_BUILD_SESSIONS` default
to ON. Sessions requires Archive. To build only Core:

```bash
cmake -S . -B build-core -DCMAKE_PREFIX_PATH=/path/to/qt -DMULTIDOCUMENT_BUILD_ARCHIVE=OFF -DMULTIDOCUMENT_BUILD_SESSIONS=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

For Core plus Archive, set only `MULTIDOCUMENT_BUILD_SESSIONS=OFF`. These two
configurations do not discover QtGui. Core-only also does not discover QuaZip.
`BUILD_SHARED_LIBS` controls the library type; CMake defaults to static libraries.
Windows and shared-library packaging have not been verified by this step.

`MULTIDOCUMENT_BUILD_TESTS` defaults to ON for a standalone build, OFF when
embedded. Set it to OFF explicitly to omit tests and the Qt Test requirement.
ToyLisp sets it from its own `BUILD_TESTING` option. Test switches and C++17/MOC
requirements are applied without changing the embedding project's compiler defaults.

## Embedding from source

```cmake
add_subdirectory(path/to/multidocument multidocument-build)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE MultiDocument::Sessions)
```

Include public headers through `multidocument/`, for example
`#include <multidocument/multidocumentsession.h>`. The public include directory
contains nine headers. The two `_p.h` headers and QuaZip include directories are
private. An embedding project can provide a compatible pre-existing
`QuaZip::QuaZip` target instead of having the dependency discovered again.

## Tests and contracts

The three existing regression suites retain their CTest names:
`toylisp_multidocument_tests`, `toylisp_multidocument_archive_tests` and
`toylisp_multidocument_session_tests`. Only suites for enabled components are
built. Session tests use the offscreen Qt platform. Atomic saves may require
running tests outside a restricted sandbox; direct-write fallback is never enabled.

`multidocument_build_configuration_tests` configures separate build-tree consumers
for Core and each enabled higher component, builds and runs them. It checks C++17
propagation, disabled component boundaries, lack of application/Widgets/Network
dependencies, archive roundtrips and current session snapshots. A separate
configuration must reject Sessions ON with Archive OFF. These consumers disable
nested library tests, so the check does not recurse.

See the [extraction contract](../../docs/multidocument/library-extraction.md),
[format contract](../../docs/multidocument/format-v1.md) and
[session contract](../../docs/multidocument/sessions.md) in the ToyLisp repository.
The [fixture notes](tests/fixtures/README.md) document the synthetic data and ZIP
helper. Those contracts and their documentation accompany the later repository
extraction; they are not build-time dependencies.
