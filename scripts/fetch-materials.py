"""Reproduce the bundled public-domain PBR maps and Baroque painting."""

from pathlib import Path
import urllib.request, json, hashlib, concurrent.futures

ROOT = Path(__file__).resolve().parents[1] / "web"
SOURCES = [
    ("stone", "sandstone_blocks_08", "diff", "2K dressed sandstone ashlar albedo"),
    (
        "stone-normal",
        "sandstone_blocks_08",
        "nor_gl",
        "2K dressed stone OpenGL normal map",
    ),
    ("marble", "marble_01", "diff", "Photographed veined marble"),
    ("wood", "wood_table", "diff", "Photographed wood grain"),
]


def fetch(item):
    key, asset, kind, title = item
    resolution = "2k" if key.startswith("stone") else "1k"
    url = f"https://dl.polyhaven.org/file/ph-assets/Textures/jpg/{resolution}/{asset}/{asset}_{kind}_{resolution}.jpg"
    path = ROOT / "textures" / (key + ".jpg")
    data = urllib.request.urlopen(
        urllib.request.Request(url, headers={"User-Agent": "LumenCathedral/1.1"}),
        timeout=40,
    ).read()
    path.write_bytes(data)
    return {
        "id": key,
        "title": title,
        "provider": "Poly Haven",
        "source": "https://polyhaven.com/a/" + asset,
        "download": url,
        "license": "CC0 1.0",
        "licenseUrl": "https://creativecommons.org/publicdomain/zero/1.0/",
        "file": "textures/" + path.name,
        "sha256": hashlib.sha256(data).hexdigest(),
        "bytes": len(data),
    }


if __name__ == "__main__":
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        records = list(pool.map(fetch, SOURCES))
    url = "https://collectionapi.metmuseum.org/api/collection/v1/iiif/438690/1943990/main-image"
    data = urllib.request.urlopen(url, timeout=40).read()
    (ROOT / "textures/saraceni.jpg").write_bytes(data)
    records.append(
        {
            "id": "saraceni",
            "title": "The Dormition of the Virgin, ca. 1612",
            "provider": "Carlo Saraceni · The Metropolitan Museum of Art",
            "source": "https://www.metmuseum.org/art/collection/search/438690",
            "download": url,
            "license": "Public domain / Met Open Access",
            "licenseUrl": "https://www.metmuseum.org/policies/image-resources",
            "file": "textures/saraceni.jpg",
            "sha256": hashlib.sha256(data).hexdigest(),
            "bytes": len(data),
            "changes": "Original public-domain image used as an altarpiece in an imagined Baroque chapel; not a claim about a historical collection.",
        }
    )
    # The original generated fresco is a checked-in asset, not a reproducible
    # remote download. Retain its separate provenance when refreshing photos.
    manifest = ROOT / "data/materials.json"
    if manifest.exists():
        for record in json.loads(manifest.read_text()):
            if record["id"] == "chapel-fresco":
                data = (ROOT / record["file"]).read_bytes()
                record.update(sha256=hashlib.sha256(data).hexdigest(), bytes=len(data))
                records.append(record)
    (ROOT / "data/materials.json").write_text(
        json.dumps(records, ensure_ascii=False, indent=2)
    )
    print("Saved", len(records), "materials and artwork.")
