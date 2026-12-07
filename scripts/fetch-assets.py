"""Pinned, attributable recordings; run explicitly to refresh bundled media."""

from pathlib import Path
import json, urllib.request, hashlib, re, html, concurrent.futures

ROOT = Path(__file__).resolve().parents[1] / "web"
FILES = {
    "miserere": "Allegri - Miserere Mei, Deus - Ensamble Escénico Vocal (audio).ogg",
    "rorate": "Rorate.ogg",
    "kyrie": "Schola Gregoriana-Kyrie eleison.ogg",
    "pater": "Schola Gregoriana-Pater Noster.ogg",
    "magnificat": "Schola Gregoriana-Antiphona et Magnificat.ogg",
}


def get(url):
    return urllib.request.urlopen(
        urllib.request.Request(
            url,
            headers={"User-Agent": "LumenCathedral/1.0 (local educational experience)"},
        ),
        timeout=90,
    ).read()


def fetch(item):
    key, title = item
    from urllib.parse import urlencode

    url = "https://commons.wikimedia.org/w/api.php?" + urlencode(
        {
            "action": "query",
            "format": "json",
            "prop": "imageinfo",
            "iiprop": "url|extmetadata",
            "titles": "File:" + title,
        }
    )
    j = json.loads(get(url))
    info = next(iter(j["query"]["pages"].values()))["imageinfo"][0]
    meta = info["extmetadata"]
    path = ROOT / "audio" / (key + ".ogg")
    path.parent.mkdir(exist_ok=True)
    data = (
        path.read_bytes()
        if path.exists() and path.stat().st_size > 5000
        else get(info["url"].split("?")[0])
    )
    path.write_bytes(data)
    clean = lambda s: html.unescape(re.sub("<[^>]+>", "", s))
    return {
        "id": key,
        "title": title.removesuffix(".ogg"),
        "file": "audio/" + key + ".ogg",
        "artist": clean(meta["Artist"]["value"]),
        "license": meta["LicenseShortName"]["value"],
        "licenseUrl": meta.get("LicenseUrl", {}).get(
            "value", "https://creativecommons.org/publicdomain/mark/1.0/"
        ),
        "source": info["descriptionurl"],
        "sha256": hashlib.sha256(data).hexdigest(),
        "bytes": len(data),
        "changes": "Original recording, unmodified. Optional playback reverberation is applied in real time.",
    }


if __name__ == "__main__":
    with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
        records = list(pool.map(fetch, FILES.items()))
    (ROOT / "data" / "recordings.json").write_text(
        json.dumps(records, ensure_ascii=False, indent=2)
    )
    print(
        "Downloaded",
        sum(r["bytes"] for r in records),
        "bytes in",
        len(records),
        "recordings.",
    )
