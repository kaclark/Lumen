"""Reproduce the bundled public-domain PBR maps and Baroque painting."""

from pathlib import Path
import urllib.request, json, hashlib, concurrent.futures

ROOT = Path(__file__).resolve().parents[1] / "web"
SOURCES = [
    ("stone", "white_sandstone_bricks", "diff", "Photographed white sandstone blocks"),
    ("stone-normal", "white_sandstone_bricks", "nor_gl", "OpenGL sandstone normal map"),
    ("marble", "marble_01", "diff", "Photographed veined marble"),
    ("wood", "wood_table", "diff", "Photographed wood grain"),
]


def fetch(item):
    key, asset, kind, title = item
    url = f"https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/{asset}/{asset}_{kind}_1k.jpg"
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
            "changes": "Original public-domain image used in an imagined Baroque setting; not a claim about the historical furnishings of Notre-Dame.",
        }
    )
    (ROOT / "data/materials.json").write_text(
        json.dumps(records, ensure_ascii=False, indent=2)
    )
    print("Saved", len(records), "materials and artwork.")
