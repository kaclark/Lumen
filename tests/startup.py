"""Safari/WebKit startup regressions. Run: uv run --with playwright python tests/startup.py.
Uses an explicitly installed Playwright WebKit browser; does not install one.
"""
from playwright.sync_api import sync_playwright
import os

BASE = os.getenv('CATHEDRAL_TEST_URL', 'http://127.0.0.1:8088')
with sync_playwright() as p:
    browser = p.webkit.launch(headless=True)
    for case in ('normal', 'damaged-preferences', 'blocked-storage', 'shader-error'):
        context = browser.new_context()
        if case == 'damaged-preferences':
            context.add_init_script("localStorage.setItem('lumen-settings','undefined')")
        if case == 'blocked-storage':
            context.add_init_script("Object.defineProperty(window,'localStorage',{get(){throw new DOMException('Storage blocked','SecurityError')}})")
        if case == 'shader-error':
            context.add_init_script("WebGL2RenderingContext.prototype.getShaderParameter = () => false; WebGL2RenderingContext.prototype.getShaderInfoLog = () => 'Regression fixture: shader compilation failed'")
        page = context.new_page()
        page.goto(BASE, wait_until='domcontentloaded')
        if case == 'shader-error':
            page.wait_for_function("document.querySelector('#load-note').textContent.includes('shader compilation failed')")
            assert page.locator('#startup-recovery').is_visible()
            assert page.locator('#enter').is_disabled()
        else:
            page.wait_for_function("!document.querySelector('#enter').disabled", timeout=60000)
            assert page.evaluate('window.lumenStarted')
            assert page.evaluate('Module._cathedral_stat(3)') > 150000
        print('Passed WebKit:', case, flush=True)
        context.close()
    context = browser.new_context()
    page = context.new_page()
    page.goto(BASE, wait_until='domcontentloaded')
    page.wait_for_function('window.lumenStarted', timeout=60000)
    page.evaluate("navigator.serviceWorker.ready")
    page.wait_for_function('!!navigator.serviceWorker.controller')
    page.evaluate("localStorage.setItem('lumen-date','2026-12-06'); localStorage.setItem('lumen-settings',JSON.stringify({volume:0.31,quality:1}));")
    page.evaluate("caches.open('lumen-broken-fixture').then(c=>c.put('broken.js',new Response('broken')))")
    page.goto(BASE+'/recover.html', wait_until='domcontentloaded')
    page.wait_for_url('**/?recovered=*', timeout=60000)
    page.wait_for_function('window.lumenStarted', timeout=60000)
    assert page.evaluate("localStorage.getItem('lumen-date')") == '2026-12-06'
    assert page.evaluate("JSON.parse(localStorage.getItem('lumen-settings')).volume") == 0.31
    assert not page.evaluate("caches.has('lumen-broken-fixture')")
    print('Passed WebKit: cache recovery reloads engine and preserves preferences', flush=True)
    browser.close()
