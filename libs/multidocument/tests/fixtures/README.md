# Archive interoperability fixture

`zipinterop.py` is the independent Python-standard-library ZIP helper introduced
in ToyLisp's M02 archive tests and moved here with the library in extraction 1.2.
It compares every archive entry with expected bytes, checks CRCs and UTF-8 flags,
and writes archives with reversed ordering, directory records and ZIP64 headers.
It performs no network requests and reads no user documents.

The C++ tests generate synthetic text, HTML, CSS, PNG, opaque binary and audio
bytes in temporary directories, along with corrupt ZIP variants. Audio is
managed as bytes, without playback. Python is optional; when unavailable, only
the independent-reader test is skipped. Core and Sessions have no Python test
dependency. The recorded/synthetic Sanskrit reports remain in ToyLisp's separate
renderer fixtures.
