"""Real local neural inference, PCM integrity, WebGPU probe, and offline replay.
Run: uv run --with playwright python tests/neural.py
BROWSER=chromium tests the WebGPU backend on the available adapter.
"""

from pathlib import Path
from playwright.sync_api import sync_playwright
import json, os

BASE = os.getenv("CATHEDRAL_TEST_URL", "http://127.0.0.1:8088")
with sync_playwright() as p:
    gpu = os.getenv("BROWSER") == "chromium"
    browser = (p.chromium if gpu else p.webkit).launch(
        headless=True,
        **({"args": ["--enable-unsafe-webgpu", "--use-angle=metal"]} if gpu else {}),
    )
    context = browser.new_context()
    page = context.new_page()
    errors = []
    external = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.on(
        "console",
        lambda m: (
            print(m.type, m.text[:200], flush=True) if m.type == "error" else None
        ),
    )
    context.on(
        "request",
        lambda r: (
            external.append(r.url)
            if not (r.url.startswith(BASE) or r.url.startswith("blob:" + BASE))
            else None
        ),
    )
    page.add_init_script("localStorage.setItem('lumen-date','2026-12-06')")
    page.route(
        "**/api/homily**",
        lambda route: route.fulfill(
            status=503, json={"error": "No model calls in voice test"}
        ),
    )
    page.goto(BASE)
    page.wait_for_function("window.lumenStarted", timeout=120000)
    page.evaluate("navigator.serviceWorker.ready")
    page.wait_for_function("!!navigator.serviceWorker.controller")
    assert page.evaluate("crossOriginIsolated"), "shared-memory WASM available"
    page.locator("#settings-open").click()
    page.locator("#speech-compute").select_option("auto" if gpu else "wasm")
    page.locator("#voice-preview").click()
    page.wait_for_function(
        """massVoice.client.cache.size>0 || document.querySelector('#mass-voice-status').textContent.includes('unavailable')""",
        timeout=180000,
    )
    assert page.evaluate("massVoice.client.cache.size>0"), page.locator(
        "#mass-voice-status"
    ).text_content()
    stats = page.evaluate(
        """()=>{const c=[...massVoice.client.cache.values()][0];return {backend:c.backend,rate:c.rate,duration:c.samples.length/c.rate,inferenceMs:c.ms,finite:c.samples.every(Number.isFinite),rms:Math.sqrt(c.samples.reduce((n,v)=>n+v*v,0)/c.samples.length)};}"""
    )
    assert stats["rate"] == 24000 and 1 < stats["duration"] < 15
    assert stats["finite"] and 0.005 < stats["rms"] < 0.5
    if gpu:
        assert stats["backend"] == "webgpu", stats
    # Cancel playback, then prove current+prefetched work is canceled promptly.
    page.evaluate("massVoice.stop()")
    page.locator("#settings .close").click()
    page.locator("#enter").click()
    page.wait_for_function("massVoice.running")
    page.locator("#leave").click()
    assert not page.evaluate("massVoice.running")
    assert page.evaluate("massVoice.client.pending.size") == 0
    assert page.evaluate(
        "massVoice.client.node===null || massVoice.client.node===undefined"
    )
    if not gpu:
        context.set_offline(True)
        page.reload()
        page.wait_for_function("window.lumenStarted", timeout=120000)
        page.locator("#settings-open").click()
        page.locator("#voice-preview").click()
        page.wait_for_function(
            """massVoice.client.cache.size>0 || document.querySelector('#mass-voice-status').textContent.includes('unavailable')""",
            timeout=180000,
        )
        assert page.evaluate("massVoice.client.cache.size>0"), page.locator(
            "#mass-voice-status"
        ).text_content()
        assert page.evaluate(
            "document.querySelector('#mass-voice-status').textContent.includes('Voice preview')"
        )
    assert not external, external
    assert not errors, errors
    print(
        json.dumps(
            {
                "result": "passed",
                "realNeuralInference": stats,
                "offline": not gpu,
                "externalRequests": len(external),
            },
            indent=2,
        )
    )
    browser.close()
