"""Bake contact shading from the C scene; reuse a matching checked-in bake.
Use --force to retrace even when all geometry/baker inputs are unchanged.
"""

from pathlib import Path
import hashlib
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/cathedral.c").read_text()
geometry = source[source.index("#define PI") : source.index('#include "shaders.h"')]
baker = (ROOT / "scripts/occlusion.c").read_text()
fingerprint = hashlib.sha256((geometry + baker).encode())
for name in ("chapel.h", "ornament.h", "relief-data.h", "mesh.h"):
    fingerprint.update((ROOT / "src" / name).read_bytes())
digest = fingerprint.hexdigest()
destination = ROOT / "gameplay/chapel-occlusion.bin"
manifest = destination.with_suffix(".json")
if "--force" not in sys.argv and manifest.exists() and destination.exists():
    prior = json.loads(manifest.read_text())
    if (
        prior["sourceDigest"] == digest
        and prior["sha256"] == hashlib.sha256(destination.read_bytes()).hexdigest()
    ):
        print("Using matching baked chapel contact shading.")
        raise SystemExit(0)
output = ROOT / ".build"
output.mkdir(exist_ok=True)
c = output / "occlusion-bake.c"
binary = output / "occlusion-bake"
c.write_text(
    "#include <math.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n"
    + geometry
    + baker
)
subprocess.run(
    [
        "cc",
        "-O3",
        "-std=c11",
        "-I",
        str(ROOT / "src"),
        str(c),
        "-lm",
        "-o",
        str(binary),
    ],
    check=True,
)
subprocess.run([str(binary), str(destination)], check=True)
data = destination.read_bytes()
manifest.write_text(
    json.dumps(
        dict(
            sourceDigest=digest,
            sha256=hashlib.sha256(data).hexdigest(),
            vertices=int.from_bytes(data[:4], "little"),
            raysPerVertex=20,
            bytes=len(data),
            method="Cosine-weighted hemisphere visibility, 1.25 metre radius, BVH triangle intersections; artistic static contact shading, not measured lighting.",
        ),
        indent=2,
    )
    + "\n"
)
