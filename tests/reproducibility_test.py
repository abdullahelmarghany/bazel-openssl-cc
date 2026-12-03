import hashlib
import json
from pathlib import Path
import sys


def main():
    left, right = (json.loads(Path(path).read_text()) for path in sys.argv[1:3])
    launcher_hash = hashlib.sha256(Path(sys.argv[3]).read_bytes()).hexdigest()
    assert left["inputs"].get("launcher") == launcher_hash, "Launcher changes did not invalidate generation"
    if left != right:
        differing = sorted(
            path for path in left["files"].keys() | right["files"].keys()
            if left["files"].get(path) != right["files"].get(path)
        )
        raise AssertionError(f"Independent generated repositories differ: {differing}")
    assert len(left["files"]) > 100, "Generation manifest unexpectedly empty"
    assert any(path.startswith("generated/asm/elf/") for path in left["files"])
    assert any(path.startswith("generated/asm/linux64/") for path in left["files"])
    print(f"PASS: {len(left['files'])} identical generated files in independent repositories")


if __name__ == "__main__":
    main()
