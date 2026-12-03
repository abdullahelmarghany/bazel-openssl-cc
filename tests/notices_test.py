from pathlib import Path
import json
import sys


def main():
    license_path, authors_path = (Path(path) for path in sys.argv[1:3])
    assert license_path.parent == authors_path.parent, "Notices must both come from the OpenSSL source repository"
    assert license_path.name == "LICENSE.txt"
    assert authors_path.name == "AUTHORS.md"
    assert "Apache License" in license_path.read_text()
    assert "OpenSSL authors" in authors_path.read_text()
    metadata = json.loads(Path(sys.argv[3]).read_text())
    license_metadata = json.loads(Path(sys.argv[4]).read_text())
    assert metadata["purl"] == "pkg:bazel/openssl@3.5.9"
    assert "build.bazel.attribute.license" in metadata["attributes"]
    assert license_metadata["kind"]["identifier"] == "Apache-2.0"
    assert license_metadata["text"].endswith("/LICENSE.txt")


if __name__ == "__main__":
    main()
