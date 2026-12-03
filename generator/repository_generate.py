"""Generate the external repository; all tools and paths are supplied by its rule."""

import hashlib
import json
import os
from pathlib import Path
import shutil
import sys

sys.path.insert(0, str(Path(__file__).parent))
from generate_constants import main


def generate():
    root = Path("/workspace")
    recipe = root / "_recipe"
    probe = root / "_configure-probe.sh"
    shutil.copyfile(recipe / "generator/configure_probe.sh.tpl", probe)
    probe.chmod(0o755)
    os.environ["CC"] = str(probe)
    inputs = json.loads((recipe / "inputs.json").read_text())
    inputs["launcher"] = hashlib.sha256((root / "_launcher.pl").read_bytes()).hexdigest()
    output = root / "_overlay"
    pregen = root / "_pregen"
    main(str(root), str(output), None, None, "", perl_path="/opt/perl/bin/perl", pregen_dir=str(pregen))
    shutil.copytree(output, root, dirs_exist_ok=True)
    files = sorted(
        [root / "BUILD.bazel", root / "MODULE.bazel"]
        + [p for folder in ("generated", "bazel/constants", "configdata") for p in (root / folder).rglob("*") if p.is_file()]
    )
    manifest = {
        "inputs": inputs,
        "files": {
            p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in files
        },
    }
    (root / "generation-manifest.json").write_text(json.dumps(manifest, sort_keys=True, indent=2) + "\n")
    for directory in (output, pregen, recipe):
        shutil.rmtree(directory)
    for name in ("config.conf", "configdata.pm", "Makefile", "_configure-probe.sh", "_launcher.pl"):
        path = root / name
        if path.exists():
            path.unlink()


if __name__ == "__main__":
    generate()
