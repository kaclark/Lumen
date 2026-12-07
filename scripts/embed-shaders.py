"""Embed readable GLSL in the C/WebAssembly build; no runtime shader fetches."""

from pathlib import Path
import json

root = Path(__file__).resolve().parents[1]
shaders = root / "src/shaders"


def expand(name):
    s = (shaders / name).read_text()
    return s.replace('#include "common.glsl"', (shaders / "common.glsl").read_text())


mapping = {
    "vs": "scene.vert",
    "fs": "scene.frag",
    "postVS": "fullscreen.vert",
    "postFS": "post.frag",
    "shadowVS": "shadow.vert",
    "shadowFS": "shadow.frag",
    "blurFS": "blur.frag",
    "volumeFS": "volume.frag",
    "volumeBlurFS": "volume-blur.frag",
}
out = root / ".build/shaders.h"
out.parent.mkdir(exist_ok=True)
out.write_text(
    "\n".join(
        "static const char *" + key + "=" + json.dumps(expand(name)) + ";"
        for key, name in mapping.items()
    )
)
