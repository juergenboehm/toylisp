"""Independent, standard-library-only ZIP interoperability check for M02."""

import base64
import json
from pathlib import PurePosixPath
import sys
import zipfile


def main():
    mode, archive_path, expected_path = sys.argv[1:]
    with open(expected_path, encoding="utf-8") as stream:
        expected = {
            name: base64.b64decode(data) for name, data in json.load(stream).items()
        }

    if mode == "check":
        with zipfile.ZipFile(archive_path) as archive:
            assert archive.testzip() is None
            assert sorted(archive.namelist()) == sorted(expected)
            for name, data in expected.items():
                assert archive.read(name) == data, name
                assert archive.getinfo(name).flag_bits & 0x800, name
    elif mode == "create":
        with zipfile.ZipFile(
            archive_path, "w", compression=zipfile.ZIP_DEFLATED
        ) as archive:
            parents = set()
            for name in expected:
                parents.update(
                    str(parent) + "/"
                    for parent in PurePosixPath(name).parents
                    if str(parent) != "."
                )
            for parent in sorted(parents):
                archive.writestr(parent, b"")
            # Different ordering, explicit directory records, and ZIP64 local
            # headers exercise reading independently of QuaZip's writer.
            for name, data in reversed(list(expected.items())):
                with archive.open(name, "w", force_zip64=True) as entry:
                    entry.write(data)
    else:
        raise ValueError(mode)


if __name__ == "__main__":
    main()
