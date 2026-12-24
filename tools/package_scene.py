"""Include local scene assets in Linux and Windows releases when available."""

import json
from pathlib import Path
import shutil


def copy_scene(root: Path, bundle: Path) -> None:
    environment = Path("assets/ibl/canary_wharf_4k.ktx2")
    if (root / environment).is_file():
        shutil.copy2(root / environment, bundle / environment)

    model = Path("assets/models/porsche_911")
    source = (root / model).resolve()
    scene = source / "scene.gltf"
    if not scene.is_file():
        return

    # Point only the packaged model at the same textures the renderer prefers.
    data = json.loads(scene.read_text(encoding="utf-8"))
    files = [Path("license.txt")]
    for item in data["buffers"] + data["images"]:
        path = (source / item["uri"]).resolve().relative_to(source)
        if path.suffix == ".png" and (source / path.with_suffix(".ktx2")).is_file():
            path = path.with_suffix(".ktx2")
            item["uri"] = path.as_posix()
        files.append(path)

    for path in files:
        target = bundle / model / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source / path, target)
    (bundle / model / "scene.gltf").write_text(json.dumps(data, indent=2), encoding="utf-8")
