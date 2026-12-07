"""WebKit ceremony, local-voice orchestration, cancellation and English provenance."""

from pathlib import Path
from playwright.sync_api import sync_playwright
import json, os

ROOT = Path(__file__).resolve().parents[1]
BASE = os.getenv("CATHEDRAL_TEST_URL", "http://127.0.0.1:8088")
with sync_playwright() as p:
    browser = p.webkit.launch(headless=True)
    page = browser.new_page(viewport={"width": 1440, "height": 900})
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.add_init_script("""
      localStorage.setItem('lumen-date','2026-12-06');
      window.testSpeech={calls:[], current:null, cancels:0};
      window.SpeechSynthesisUtterance=class {constructor(text){this.text=text;}};
      Object.defineProperty(window,'speechSynthesis',{value:{
        getVoices:()=>[
          {name:'Device English',lang:'en-US',localService:true,voiceURI:'device-en'},
          {name:'Online English',lang:'en-US',localService:false,voiceURI:'remote-en'}],
        addEventListener:()=>{},
        speak:u=>{testSpeech.calls.push({text:u.text, voice:u.voice.voiceURI});testSpeech.current=u;},
        cancel:()=>{testSpeech.cancels++;testSpeech.current=null;}
      }});
    """)
    # No model calls or paid generation: exercise only the ceremony conductor.
    page.route(
        "**/api/homily**",
        lambda route: route.fulfill(
            status=503, json={"error": "Model disabled in test"}
        ),
    )
    page.goto(BASE)
    page.wait_for_function("window.lumenStarted", timeout=120000)
    page.wait_for_function("english?.readings?.length === 4", timeout=90000)
    assert page.evaluate("english.readings.every(r=>r.text && r.source)")
    assert page.locator("#mass-voice option").count() == 2, "remote voice excluded"
    page.locator("#enter").click()
    page.wait_for_function("testSpeech.calls.length>0")
    assert "Father" in page.evaluate("testSpeech.calls[0].text")
    assert page.evaluate("Module._cathedral_stat(13)") == 1, "speech holds stage clock"
    assert page.evaluate("document.querySelector('#music').paused"), (
        "no ambient under speech"
    )
    page.wait_for_function("Module._cathedral_stat(11)>0")
    assert page.evaluate("Module._cathedral_stat(11)") < 60000, (
        "bounded separate character mesh"
    )
    page.evaluate("testSpeech.current.onend()")
    page.wait_for_function("testSpeech.current?.text === 'Amen.'")
    page.locator("#book-open").click()
    assert page.evaluate("testSpeech.current===null"), "dialog cancels device speech"
    assert page.evaluate("Module._cathedral_stat(2)") == 0
    page.locator("#book .close").click()
    page.wait_for_function("testSpeech.current!==null")
    page.locator("#next-stage").click()
    page.wait_for_function("Module._cathedral_stat(4)===1")
    page.wait_for_function("!document.querySelector('#music').paused")
    assert page.evaluate("document.querySelector('#music').src.endsWith('kyrie.ogg')")
    assert not page.evaluate("document.querySelector('#music').loop"), (
        "choir sings once"
    )
    assert page.evaluate("Module._cathedral_stat(12)") == 3
    page.evaluate("document.querySelector('#music').dispatchEvent(new Event('ended'))")
    page.wait_for_function("Module._cathedral_stat(4)===2")
    assert "Glory to God" not in page.locator("#stage-caption").text_content(), (
        "Advent omits Gloria"
    )
    page.locator("#next-stage").click()
    page.wait_for_function("Module._cathedral_stat(4)===3")
    page.wait_for_function("testSpeech.current?.text.includes('Isaiah')")
    assert page.evaluate("testSpeech.current.voice.voiceURI") == "device-en"
    assert page.evaluate("document.querySelector('#music').paused")
    page.evaluate(
        'Module._cathedral_view(1);Module._cathedral_look(0,150);document.querySelector("#toast").hidden=true;document.body.classList.add("immersive")'
    )
    page.wait_for_timeout(600)
    page.screenshot(path=str(ROOT / ".build/mass-priest.png"), scale="css")
    page.evaluate(
        'Module._cathedral_view(3);document.querySelector("#toast").hidden=true'
    )
    page.wait_for_timeout(500)
    page.screenshot(path=str(ROOT / ".build/mass-choir.png"), scale="css")
    assert page.evaluate('Module.canvas.getContext("webgl2").getError()') == 0
    page.evaluate('document.body.classList.remove("immersive")')
    # A delayed Safari audio-context resume must not start choir over a reading.
    page.evaluate("""() => {
      window.originalResume = audioContext.resume.bind(audioContext);
      audioContext.resume = () => new Promise(resolve => window.releaseChoir = resolve);
      window.liturgyStage(1, 'Kyrie eleison', 48);
      window.liturgyStage(3, 'First reading', 120);
      window.releaseChoir();
    }""")
    page.wait_for_timeout(300)
    assert page.evaluate("document.querySelector('#music').paused"), (
        "late choir request canceled"
    )
    page.evaluate("audioContext.resume = window.originalResume")
    page.locator("#leave").click()
    assert page.evaluate("testSpeech.current===null")
    # Missing voices must fall back to captions, not select a remote synthesizer.
    page.evaluate("speechSynthesis.getVoices=()=>[]")
    page.locator("#enter").click()
    assert page.evaluate("testSpeech.current===null")
    assert (
        "No installed English voice"
        in page.locator("#mass-voice-status").text_content()
    )
    assert not errors, errors
    print(
        "Passed WebKit: local English voices, scripture provenance, speech cancellation/resume, stage clock, seasonal omission, choir placement, animated mesh budget, GL and no-voice fallback."
    )
    browser.close()
