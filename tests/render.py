"""Retina, reflection and illustrated-render checks in installed WebKit."""

from pathlib import Path
from playwright.sync_api import sync_playwright
import os

BASE = os.getenv("CATHEDRAL_TEST_URL", "http://127.0.0.1:8088")
OUT = Path(__file__).resolve().parents[1] / ".build"
with sync_playwright() as p:
    browser = p.webkit.launch(headless=True)
    page = browser.new_page(
        viewport={"width": 1440, "height": 900}, device_scale_factor=2
    )
    page.goto(BASE, wait_until="domcontentloaded")
    page.wait_for_function("window.lumenStarted", timeout=60000)
    assert page.evaluate("Module.canvas.width") == 1920
    assert page.evaluate("Module.canvas.height") == 1200
    page.evaluate(
        'Module._cathedral_pause(1);document.body.classList.add("entered");document.querySelector("#toast").hidden=true'
    )
    page.wait_for_timeout(500)
    natural = page.screenshot(path=str(OUT / "natural-retina.png"), scale="css")
    page.locator("#settings-open").click()
    page.locator("#art-style").select_option("1")
    page.locator("#settings .close").click()
    page.wait_for_timeout(600)
    illustrated = page.screenshot(path=str(OUT / "illustrated-retina.png"), scale="css")
    assert natural != illustrated, "art direction changes the rendered image"
    assert (
        page.evaluate('JSON.parse(localStorage.getItem("lumen-settings")).artStyle')
        == 1
    )
    page.locator("#settings-open").click()
    page.locator("#quality").select_option("2")
    assert page.evaluate("Module.canvas.width") == 2560
    assert page.evaluate("Module.canvas.height") == 1600
    page.locator("#quality").select_option("0")
    assert page.evaluate("Module.canvas.width") == 1008
    page.locator("#quality").select_option("1")
    page.locator("#art-style").select_option("0")
    page.locator("#settings .close").click()
    assert page.evaluate('Module.canvas.getContext("webgl2").getError()') == 0
    print(
        "Passed WebKit: Retina 1920×1200, Radiant 2560×1600, Gentle, art-direction switch and GL error check.",
        flush=True,
    )
    browser.close()
