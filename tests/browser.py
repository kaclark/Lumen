"""Run: uv run --with playwright python tests/browser.py
Uses an installed Chromium or PLAYWRIGHT_CHROMIUM_EXECUTABLE.
No browser is installed implicitly. The Docker service must be running.
"""

from pathlib import Path
from playwright.sync_api import sync_playwright
import os, json, urllib.request, time

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / ".build"
OUT.mkdir(exist_ok=True)
BASE = os.getenv("CATHEDRAL_TEST_URL", "http://127.0.0.1:8088")
candidates = [
    os.getenv("PLAYWRIGHT_CHROMIUM_EXECUTABLE", ""),
    str(
        Path.home()
        / "Library/Caches/ms-playwright/chromium-1187/chrome-mac/Chromium.app/Contents/MacOS/Chromium"
    ),
]
exe = next((x for x in candidates if x and Path(x).exists()), None)
with sync_playwright() as p:
    browser_type = p.webkit if os.getenv("BROWSER") == "webkit" else p.chromium
    browser = browser_type.launch(
        headless=True,
        **({} if os.getenv("BROWSER") == "webkit" else {"executable_path": exe}),
        args=[] if os.getenv("BROWSER") == "webkit" else [
            "--enable-webgl",
            "--use-angle=swiftshader",
            "--enable-unsafe-swiftshader",
        ],
    )
    context = browser.new_context(
        viewport={"width": 1440, "height": 900}, accept_downloads=True
    )
    context.add_init_script("localStorage.setItem('lumen-date','2026-12-06')")
    page = context.new_page()
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.goto(BASE)
    page.wait_for_function(
        'window.Module?._cathedral_stat && !document.querySelector("#enter").disabled',
        timeout=120000,
    )
    page.wait_for_function(
        'document.querySelector("#calendar-status").textContent.includes("Year")',
        timeout=30000,
    )
    page.evaluate("navigator.serviceWorker.ready")
    page.wait_for_function("!!navigator.serviceWorker.controller")
    page.wait_for_timeout(1000)
    assert page.evaluate("Module.canvas.width") == 1440, (
        "balanced mode preserves native CSS resolution"
    )
    assert 150000 < page.evaluate("Module._cathedral_stat(3)") < 750000, (
        "detailed chapel stays inside its geometry budget"
    )
    assert page.evaluate(
        "Object.values(window.materialStatus).length===6 && Object.values(window.materialStatus).every(x=>x==='ready')"
    ), "all physical materials loaded"
    assert page.evaluate("Module._cathedral_stat(6)") == 1, (
        "HDR buffer on supported GPU"
    )
    assert page.evaluate("Module._cathedral_stat(8)") < page.evaluate(
        "Module._cathedral_stat(3)"
    ), "indexed mesh reduces vertex storage"
    assert (
        page.evaluate(
            "document.querySelector('canvas').getContext('webgl2').getError()"
        )
        == 0
    ), "WebGL2 rendering has no GL error"
    assert page.evaluate("Module._cathedral_stat(9)") < 25_000_000, (
        "GPU mesh below 25 MB"
    )
    # The entrance and paused dialogs should not run the GPU at full frame rate.
    before = page.evaluate("Module._cathedral_stat(10)")
    page.wait_for_timeout(1100)
    idle_frames = page.evaluate("Module._cathedral_stat(10)") - before
    assert 0 < idle_frames <= 5, f"paused frame cap: {idle_frames}"
    page.evaluate(
        "Object.defineProperty(document,'hidden',{configurable:true,get:()=>true})"
    )
    before = page.evaluate("Module._cathedral_stat(10)")
    page.wait_for_timeout(500)
    assert page.evaluate("Module._cathedral_stat(10)") == before, (
        "hidden document stops drawing"
    )
    page.evaluate("delete document.hidden")
    page.screenshot(path=str(OUT / "chapel-welcome.png"))
    page.evaluate(
        "Module._cathedral_setting(2,0);Module._cathedral_resize(innerWidth,innerHeight)"
    )
    page.locator("[data-mode=wander]").click()
    page.locator("#enter").click()
    page.wait_for_function("Module._cathedral_stat(2)===1")
    before = page.evaluate("Module._cathedral_stat(10)")
    page.wait_for_timeout(600)
    visit_frames = page.evaluate("Module._cathedral_stat(10)") - before
    assert 0 < visit_frames <= 20, f"visiting frame cap: {visit_frames}"
    page.locator("#cathedral").focus()
    z = page.evaluate("Module._cathedral_stat(1)")
    page.keyboard.down("w")
    page.wait_for_timeout(900)
    page.keyboard.up("w")
    assert page.evaluate("Module._cathedral_stat(1)") > z + 0.1, "walk forward"
    page.locator("#kneel").click()
    page.wait_for_function("Module._cathedral_stat(5)<1.65", timeout=30000)
    page.locator("#view-next").click()
    page.wait_for_timeout(400)
    assert page.evaluate("Module._cathedral_stat(1)") > 10, "chapel altar viewpoint"
    page.keyboard.press("h")
    page.wait_for_timeout(600)
    page.screenshot(path=str(OUT / "chapel-altar.png"))
    page.keyboard.press("h")
    page.locator("#view-next").click()
    page.wait_for_timeout(600)
    page.keyboard.press("h")
    page.screenshot(path=str(OUT / "chapel-window.png"))
    page.keyboard.press("h")
    page.locator("#book-open").click()
    assert page.evaluate("Module._cathedral_stat(2)") == 0, (
        "book pauses movement and ritual"
    )
    assert page.locator(".reading").count() >= 4
    page.locator(".reading summary").first.click()
    assert "Consolez" in page.locator(".scripture").first.text_content()
    with page.expect_download() as download:
        page.locator("#export-prompt").click()
    data = json.loads(Path(download.value.path()).read_text())
    assert data["readings"][0]["reference"] == "Is 40, 1-5.9-11"
    assert "Consolez" in data["readings"][0]["text"]
    page.locator("#book .close").click()
    page.wait_for_function("Module._cathedral_stat(2)===1")
    page.keyboard.press("Escape")
    assert page.evaluate("Module._cathedral_stat(2)") == 0
    page.locator("[data-mode=mass]").click()
    page.locator("#enter").click()
    page.wait_for_function(
        'document.querySelector("#stage-title").textContent==="Introit"'
    )
    assert page.evaluate("Module._cathedral_stat(4)") == 0
    # Advance only presentation stages; no paid generation is triggered by this test.
    page.locator("#leave").click()
    page.locator("#book-open").click()
    page.locator("#office").select_option("vepres")
    page.wait_for_function(
        'document.querySelector("#readings").textContent.includes("psaume")',
        timeout=30000,
    )
    assert page.locator(".reading").count() > 5
    page.locator("#book .close").click()
    page.locator("#enter").click()
    page.wait_for_function(
        'document.querySelector("#stage-title").textContent==="Deus, in adiutorium"'
    )
    page.locator("#leave").click()
    page.locator("#sound-open").click()
    page.locator("[data-track=miserere]").click()
    page.wait_for_function(
        '!document.querySelector("#music").paused && document.querySelector("#music").currentSrc.endsWith("miserere.ogg")'
    )
    assert page.evaluate(
        'document.querySelector("#music").currentSrc.endsWith("miserere.ogg")'
    )
    page.locator("#sound .close").click()
    page.set_viewport_size({"width": 390, "height": 844})
    page.wait_for_timeout(500)
    page.screenshot(path=str(OUT / "chapel-mobile.png"))
    assert (
        page.locator("#enter").bounding_box()["x"]
        + page.locator("#enter").bounding_box()["width"]
        <= 390
    )
    page.locator("#settings-open").click()
    page.locator("[data-light-preset=incense]").click()
    assert float(page.locator("#rays").input_value()) > 1, (
        "incense preset controls the volume pass"
    )
    page.locator("[data-light-preset=radiance]").click()
    page.locator("#settings .close").click()
    # Offline reload loads the WASM engine, previously saved liturgy, all fonts, and recordings.
    context.set_offline(True)
    page.reload()
    page.wait_for_function(
        'window.Module?._cathedral_stat && !document.querySelector("#enter").disabled',
        timeout=120000,
    )
    page.wait_for_function(
        'document.querySelector("#calendar-status").textContent.includes("Saved")',
        timeout=10000,
    )
    assert page.evaluate(
        "Object.values(window.materialStatus).every(x=>x==='ready')"
    ), "material textures load offline"
    page.locator("#sound-open").click()
    page.locator("[data-track=miserere]").click()
    page.wait_for_function(
        '!document.querySelector("#music").paused && document.querySelector("#music").readyState>=2',
        timeout=20000,
    )
    assert not errors, errors
    print(
        json.dumps(
            {
                "result": "passed",
                "checks": [
                    "GPU boot, bounded resolution, <25 MB mesh, 30 fps visit cap, idle cap and hidden-tab suspension",
                    "walking and kneeling",
                    "viewpoints",
                    "modal pause",
                    "official scripture and prompt export",
                    "Mass and Vespers",
                    "licensed music",
                    "mobile layout",
                    "offline WASM, readings and audio",
                ],
                "screenshots": str(OUT),
            },
            indent=2,
        )
    )
    browser.close()
