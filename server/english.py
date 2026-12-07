"""Public-domain English scripture matched to AELF references, never AI translated."""

import re
from urllib.parse import quote

BOOKS = dict(
    zip(
        "Gn Ex Lv Nb Dt Jos Jg Rt 1S 2S 1R 2R 1Ch 2Ch Esd Ne Tb Jdt Est 1M 2M Jb Ps Pr Qo Ct Sg Si Is Jr Lm Ba Ez Dn Os Jl Am Ab Jon Mi Na Ha So Ag Za Ml Mt Mc Lc Jn Ac Rm 1Co 2Co Ga Ep Ph Col 1Th 2Th 1Tm 2Tm Tt Phm He Jc 1P 2P 1Jn 2Jn 3Jn Jude Ap".split(),
        [
            "Genesis",
            "Exodus",
            "Leviticus",
            "Numbers",
            "Deuteronomy",
            "Joshua",
            "Judges",
            "Ruth",
            "1 Samuel",
            "2 Samuel",
            "1 Kings",
            "2 Kings",
            "1 Chronicles",
            "2 Chronicles",
            "Ezra",
            "Nehemiah",
            "Tobit",
            "Judith",
            "Esther",
            "1 Maccabees",
            "2 Maccabees",
            "Job",
            "Psalms",
            "Proverbs",
            "Ecclesiastes",
            "Song of Solomon",
            "Wisdom",
            "Sirach",
            "Isaiah",
            "Jeremiah",
            "Lamentations",
            "Baruch",
            "Ezekiel",
            "Daniel",
            "Hosea",
            "Joel",
            "Amos",
            "Obadiah",
            "Jonah",
            "Micah",
            "Nahum",
            "Habakkuk",
            "Zephaniah",
            "Haggai",
            "Zechariah",
            "Malachi",
            "Matthew",
            "Mark",
            "Luke",
            "John",
            "Acts",
            "Romans",
            "1 Corinthians",
            "2 Corinthians",
            "Galatians",
            "Ephesians",
            "Philippians",
            "Colossians",
            "1 Thessalonians",
            "2 Thessalonians",
            "1 Timothy",
            "2 Timothy",
            "Titus",
            "Philemon",
            "Hebrews",
            "James",
            "1 Peter",
            "2 Peter",
            "1 John",
            "2 John",
            "3 John",
            "Jude",
            "Revelation",
        ],
    )
)


def reference(ref):
    # Parenthesized Psalm number is the Hebrew/WEB numbering. Fail closed on
    # alternative readings or unrecognized syntax instead of guessing a passage.
    ref = re.sub(r"\s+", " ", ref.replace("–", "-")).strip()
    m = re.fullmatch(r"([123]?\s?[A-Za-z]+)\s+(\d+)(?:\s*\((\d+)\))?\s*,\s*(.+)", ref)
    if not m:
        raise ValueError("Reference requires manual verification")
    book, chapter, hebrew, verses = m.groups()
    book = BOOKS.get(book.replace(" ", ""))
    if not book or not re.fullmatch(r"[\dabcde f.,;\-]+", verses):
        raise ValueError("Reference requires manual verification")
    if ";" in verses:
        raise ValueError("Multi-chapter reference requires manual verification")
    verses = re.sub(r"[a-f\s]", "", verses).replace(".", ",")
    if not re.fullmatch(r"\d+(?:-\d+)?(?:,\d+(?:-\d+)?)*", verses):
        raise ValueError("Reference requires manual verification")
    for group in verses.split(","):
        bounds = [int(v) for v in group.split("-")]
        if min(bounds) < 1 or max(bounds) > 200 or bounds[-1] < bounds[0]:
            raise ValueError("Reference requires manual verification")
    return f"{book} {hebrew or chapter}:{verses}"


def translate(readings, retrieve):
    result = []
    for r in readings:
        if r.get("type") not in ("lecture_1", "lecture_2", "psaume", "evangile"):
            continue
        item = {"type": r["type"], "originalReference": r.get("ref", "")}
        try:
            psalm = r["type"] == "psaume"
            raw = ("Ps " if psalm and re.match(r"^\d", r["ref"]) else "") + r["ref"]
            # Douay-Rheims preserves Vulgate Psalm/heading numbering used by AELF.
            # Merely switching to the parenthesized Hebrew chapter shifts verses.
            if psalm:
                raw = re.sub(r"\s*\(\d+\)", "", raw)
            version = "dra" if psalm else "web"
            ref = reference(raw)
            url = (
                "https://bible-api.com/"
                + quote(ref, safe="")
                + "?translation="
                + version
            )
            data = retrieve(url)
            if (
                data.get("translation_id") != version
                or not data.get("verses")
                or not data.get("text")
            ):
                raise ValueError("English passage unavailable in this translation")
            chapter, selection = ref.rsplit(" ", 1)[1].split(":")
            expected = set()
            for group in selection.split(","):
                bounds = [int(v) for v in group.split("-")]
                expected.update(range(bounds[0], bounds[-1] + 1))
            actual = {(v.get("chapter"), v.get("verse")) for v in data["verses"]}
            if actual != {(int(chapter), v) for v in expected}:
                raise ValueError("English source returned a different verse selection")
            item.update(
                reference=ref,
                text=data["text"].strip(),
                source=url,
                translation=("Douay-Rheims 1899" if psalm else "World English Bible")
                + " · public domain",
                note="Full verses are read where the lectionary appoints partial verses. English study translation, not the approved English lectionary.",
            )
        except Exception:
            item["error"] = (
                "Verified English text unavailable for this reference. The original French text remains in the book."
            )
        result.append(item)
    return result
