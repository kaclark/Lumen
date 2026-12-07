"""Refresh bundled CC0 materials and the public-domain painting from provenance.

Generated artwork remains checked in, with its separate prompt/reference record.
"""

from pathlib import Path
import concurrent.futures
import hashlib
import io
import json
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1] / "web"


def fetch(record):
    path = ROOT / record["file"]
    if record["id"] not in ("chapel-fresco", "baroque-relief"):
        request = urllib.request.Request(
            record["download"], headers={"User-Agent": "LumenChapel/1.2"}
        )
        data = urllib.request.urlopen(request, timeout=60).read()
        if record["provider"] == "ambientCG":
            with zipfile.ZipFile(io.BytesIO(data)) as archive:
                name = next(n for n in archive.namelist() if n.endswith("_Color.jpg"))
                data = archive.read(name)
        path.write_bytes(data)
    data = path.read_bytes()
    return dict(record, sha256=hashlib.sha256(data).hexdigest(), bytes=len(data))


if __name__ == "__main__":
    manifest = ROOT / "data/materials.json"
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        records = list(pool.map(fetch, json.loads(manifest.read_text())))
    manifest.write_text(json.dumps(records, ensure_ascii=False, indent=2) + "\n")
    print("Saved", len(records), "materials and artwork with provenance.")
