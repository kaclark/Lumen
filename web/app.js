"use strict";
const $ = (s) => document.querySelector(s),
  $$ = (s) => [...document.querySelectorAll(s)];
const canvas = $("#cathedral"),
  audio = $("#music");
let engine = false,
  entered = false,
  paused = false,
  hasSession = false,
  selectedMode = "mass",
  sessionMode = "mass",
  current = null,
  loadToken = 0,
  stage = -1,
  stageName = "",
  job = null,
  desiredSteps = 0,
  jobTimer = null,
  jobError = false,
  records = [],
  track = "rorate",
  audioContext,
  wet,
  dry,
  source,
  installPrompt,
  viewpoint = 0,
  kneeling = false,
  drag = null,
  loading = true;
let english = null,
  englishToken = 0;
let ordinary = {},
  subtitleTimer = null;
fetch("data/ordinary.json")
  .then((r) => r.json())
  .then((d) => (ordinary = d));
// Safari privacy settings or a damaged saved value must not stop GPU startup.
const settingsStore = {
  getItem(key) {
    try {
      return localStorage.getItem(key);
    } catch {
      return null;
    }
  },
  setItem(key, value) {
    try {
      localStorage.setItem(key, value);
    } catch {}
  },
};
function savedSettings() {
  try {
    const value = JSON.parse(settingsStore.getItem("lumen-settings") || "{}");
    return value && typeof value === "object" && !Array.isArray(value)
      ? value
      : {};
  } catch {
    return {};
  }
}
let selectedDate =
  settingsStore.getItem("lumen-date") || new Date().toLocaleDateString("en-CA");
const state = {
  volume: 0.65,
  reverb: 0.23,
  sun: 1,
  bloom: 0.35,
  exposure: 1.2,
  rays: 0.65,
  quality: 1,
  artStyle: 0,
  narration: false,
  massSpoken: true,
  speechCompute: "auto",
  auto: true,
  ...savedSettings(),
};
// A previous cathedral quality setting must not silently re-enable its
// expensive profile when the visitor opens this smaller chapel.
if (settingsStore.getItem("lumen-render-profile") !== "chapel-v2") {
  Object.assign(state, {
    quality: 1,
    sun: 1,
    bloom: 0.35,
    exposure: 1.2,
    rays: 0.65,
  });
  settingsStore.setItem("lumen-settings", JSON.stringify(state));
  settingsStore.setItem("lumen-render-profile", "chapel-v2");
}
const titles = {
  miserere: "Miserere mei, Deus",
  rorate: "Rorate cæli",
  kyrie: "Kyrie eleison",
  pater: "Pater noster",
  magnificat: "Antiphona et Magnificat",
};
const artists = {
  miserere: "Allegri · Ensamble Escénico Vocal",
  rorate: "Gregorian chant · Membeth",
  kyrie: "Schola Gregoriana",
  pater: "Schola Gregoriana",
  magnificat: "Schola Gregoriana",
};
const readingNames = {
  lecture_1: "First reading",
  lecture_2: "Second reading",
  psaume: "Responsorial psalm",
  evangile: "The Gospel",
  sequence: "Sequence",
};
const colors = {
  violet: [0.32, 0.09, 0.38],
  vert: [0.11, 0.3, 0.14],
  blanc: [0.79, 0.73, 0.56],
  rouge: [0.59, 0.08, 0.055],
  rose: [0.68, 0.31, 0.4],
};
function text(tag, value, cls) {
  const el = document.createElement(tag);
  el.textContent = value;
  if (cls) el.className = cls;
  return el;
}
function plain(html) {
  const doc = new DOMParser().parseFromString(html || "", "text/html");
  doc.querySelectorAll("br").forEach((n) => n.replaceWith("\n"));
  doc.querySelectorAll("p").forEach((n) => n.append("\n\n"));
  return doc.body.textContent.trim();
}
function save() {
  settingsStore.setItem("lumen-settings", JSON.stringify(state));
}
function toast(message) {
  $("#toast").textContent = message;
  $("#toast").hidden = false;
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => ($("#toast").hidden = true), 5500);
}
function runtime(name, ...args) {
  if (engine) return Module["_cathedral_" + name](...args);
}
window.Module = {
  canvas,
  print: () => {},
  printErr: (message) => console.warn(message),
  onAbort: (message) => window.engineFailed(message),
  onExit: (status) => {
    if (status) window.engineFailed("The renderer exited with code " + status);
  },
  onRuntimeInitialized: () => {},
};
window.engineReady = (vertices) => {
  if (engine) return;
  Module._cathedral_environment();
  engine = true;
  $("#enter").disabled = false;
  $("#enter-label").textContent = "Enter the chapel";
  $("#load-note").textContent = "A world to enter. A moment to stay.";
  $("#gpu-info").textContent =
    `Client GPU · ${Module._cathedral_stat(6) ? "WebGL2 / HDR" : "WebGL2"} · ${Math.round(vertices / 3).toLocaleString()} procedural triangles · C11 / WebAssembly`;
  runtime("setting", 0, state.sun);
  runtime("setting", 1, state.bloom);
  runtime("setting", 5, state.exposure);
  runtime("setting", 6, state.rays);
  runtime("setting", 2, state.quality);
  runtime("setting", 7, state.artStyle);
  runtime("setting", 4, state.auto ? 1 : 0);
  if (current) setVest();
  resize();
  window.lumenStarted = true;
  clearTimeout(window.lumenStartupTimer);
  document.body.classList.remove("engine-failed");
  $("#startup-recovery").hidden = true;
};
function resize() {
  if (engine) {
    const pixels = Math.min(
      devicePixelRatio || 1,
      state.quality === 0 ? 1 : state.quality === 2 ? 2 : 1.5,
    );
    runtime(
      "resize",
      Math.round(innerWidth * pixels),
      Math.round(innerHeight * pixels),
    );
    $("#render-resolution").textContent =
      `${canvas.width} × ${canvas.height} pixels · 30 fps limit`;
  }
}
addEventListener("resize", resize);
canvas.addEventListener("webglcontextlost", (e) => {
  e.preventDefault();
  pause();
  toast("GPU context lost. Reload to restore the chapel.");
});
$("#date").value = selectedDate;
const massIndex = () => Number($("#mass-choice").value || 0);
const massReadings = () => current?.data?.messes?.[massIndex()]?.lectures || [];
function setVest() {
  const c = colors[current?.data?.informations?.couleur] || colors.blanc;
  document.documentElement.style.setProperty(
    "--liturgical",
    `rgb(${c.map((x) => Math.round(x * 255)).join(",")})`,
  );
  runtime("vest", ...c);
}
function resetReflection() {
  job = null;
  desiredSteps = 0;
  jobError = false;
  clearTimeout(jobTimer);
  $("#homily-status").textContent =
    "A reflection session begins when you enter Mass.";
  $("#homily-text").textContent = "";
}
function officeKey() {
  return $("#office").value === "tenebrae" ? "messes" : $("#office").value;
}
async function loadLiturgy() {
  const token = ++loadToken;
  ++englishToken;
  english = null;
  loading = true;
  current = null;
  resetReflection();
  $("#calendar-status").textContent = "Opening the official calendar…";
  $("#readings").replaceChildren();
  $("#feast").textContent = "Opening the book of hours…";
  $("#book-feast").textContent = "";
  $("#aelf-link").removeAttribute("href");
  const date = $("#date").value,
    key = officeKey(),
    cacheKey = `lumen-${key}-${date}`;
  try {
    let result;
    try {
      const r = await fetch(
        `/api/liturgy?date=${encodeURIComponent(date)}&office=${key}`,
        { signal: AbortSignal.timeout(22000) },
      );
      const data = await r.json();
      if (!r.ok) throw Error(data.error || "Liturgy unavailable");
      result = data;
      try {
        settingsStore.setItem(cacheKey, JSON.stringify(result));
      } catch {}
    } catch (e) {
      const cached = settingsStore.getItem(cacheKey);
      if (cached) result = { ...JSON.parse(cached), cached: true };
      else {
        const r = await fetch(`data/${key}-${date}.json`);
        if (!r.ok) throw e;
        const raw = await r.json();
        result = {
          date,
          office: key,
          data: raw,
          cached: true,
          source: `https://www.aelf.org/${date}/romain`,
        };
      }
    }
    if (token !== loadToken) return;
    current = result;
    selectedDate = date;
    settingsStore.setItem("lumen-date", date);
    const info = result.data.informations;
    $("#season").textContent = info.temps_liturgique
      ? info.temps_liturgique.charAt(0).toUpperCase() +
        info.temps_liturgique.slice(1)
      : "The liturgical year";
    $("#feast").textContent = info.jour_liturgique_nom || info.ligne1;
    $("#book-feast").textContent = $("#feast").textContent;
    $("#calendar-status").textContent =
      `${info.annee ? "Year " + info.annee + " · " : ""}France · ${result.cached ? "Saved readings" : "Official daily readings"} · French`;
    $("#aelf-link").href = result.source;
    const masses = result.data.messes || [];
    $("#mass-field").hidden = masses.length < 2;
    $("#mass-choice").replaceChildren(
      ...masses.map((m, i) => {
        const o = text("option", m.nom);
        o.value = i;
        return o;
      }),
    );
    setVest();
    renderReadings();
    loadEnglish();
  } catch (e) {
    if (token !== loadToken) return;
    $("#calendar-status").textContent =
      e.message || "Readings unavailable. Reconnect or choose a saved date.";
    $("#feast").textContent =
      "Calendar unavailable · open the book to try another date";
  } finally {
    if (token === loadToken) loading = false;
  }
}
async function loadEnglish() {
  const token = ++englishToken;
  english = null;
  if (!current || officeKey() !== "messes") return;
  const date = current.date,
    mass = massIndex(),
    key = `lumen-english-v2-${date}-${mass}`;
  try {
    let data;
    try {
      const r = await fetch(`/api/english?date=${date}&mass=${mass}`, {
        signal: AbortSignal.timeout(90000),
      });
      if (!r.ok) throw Error("English unavailable");
      data = await r.json();
      settingsStore.setItem(key, JSON.stringify(data));
    } catch {
      data = JSON.parse(settingsStore.getItem(key) || "null");
      if (!data) {
        const r = await fetch(`data/english-${date}-${mass}.json`);
        if (!r.ok) throw Error("English unavailable");
        data = await r.json();
      }
    }
    if (token !== englishToken) return;
    english = data;
    renderReadings();
    if (
      entered &&
      sessionMode === "mass" &&
      [3, 4, 5, 7].includes(stage) &&
      !massVoice.running
    )
      massStage(stage);
  } catch {
    if (token === englishToken)
      $("#mass-voice-status").textContent =
        "English readings are unavailable for this date. Original French readings remain in the book; unavailable English passages will not be invented.";
  }
}
function officeSections() {
  if (!current) return [];
  const obj = current.data[$("#office").value];
  if (!obj) return [];
  let sections = [];
  function walk(node, key) {
    if (typeof node === "string") {
      if (node.length > 40)
        sections.push({
          type: key,
          titre: key.replaceAll("_", " "),
          contenu: node,
        });
    } else if (Array.isArray(node)) {
      node.forEach((n, i) => walk(n, key + " " + (i + 1)));
    } else if (node && typeof node === "object") {
      if (node.texte || node.contenu) {
        sections.push({
          type: key,
          titre: node.titre || key.replaceAll("_", " "),
          ref: node.reference || node.ref || "",
          auteur: node.auteur,
          editeur: node.editeur,
          contenu: node.texte || node.contenu,
        });
      } else Object.entries(node).forEach(([k, v]) => walk(v, k));
    }
  }
  walk(obj, "Office");
  return sections;
}
function renderReadings() {
  const root = $("#readings");
  root.replaceChildren();
  const office = $("#office").value;
  const readings =
    office === "messes" || office === "tenebrae"
      ? massReadings()
      : officeSections();
  for (const r of readings) {
    if (!r.contenu) continue;
    const d = document.createElement("details");
    d.className = "reading";
    const summary = document.createElement("summary");
    summary.append(
      text("span", readingNames[r.type] || r.titre || r.type),
      text("span", r.ref || "", "reference"),
    );
    d.append(summary);
    if (r.titre) d.append(text("p", r.titre, "reading-title"));
    if (r.auteur || r.editeur)
      d.append(
        text(
          "p",
          [r.auteur, r.editeur].filter(Boolean).join(" · "),
          "reading-title",
        ),
      );
    if (r.intro_lue) d.append(text("p", r.intro_lue, "reading-title"));
    if (r.refrain_psalmique)
      d.append(text("p", plain(r.refrain_psalmique), "scripture"));
    if (r.verset_evangile)
      d.append(text("p", plain(r.verset_evangile), "reading-title"));
    d.append(text("div", plain(r.contenu), "scripture"));
    const en = english?.readings?.find((e) => e.type === r.type);
    if (en) {
      d.append(
        text("h4", "English · " + (en.translation || "Study translation")),
      );
      d.append(text("p", en.reference || en.originalReference, "reference"));
      d.append(text("div", en.text || en.error, "scripture"));
      if (en.source) {
        const a = text("a", "English passage source");
        a.href = en.source;
        a.target = "_blank";
        a.rel = "noopener";
        d.append(a);
      }
      if (en.note) d.append(text("p", en.note, "small"));
    }
    root.append(d);
  }
  if (office === "messes") {
    if (english) {
      root.append(text("p", english.notice, "small"));
      const a = text("a", "Official English daily lectionary · USCCB");
      a.href = english.officialEnglishSource;
      a.target = "_blank";
      a.rel = "noopener";
      root.append(a);
    }
    const order = text(
      "a",
      "Official English Order of Mass · Irish Catholic Bishops (PDF)",
    );
    order.href =
      "https://www.catholicbishops.ie/wp-content/uploads/2011/02/Order-of-Mass.pdf";
    order.target = "_blank";
    order.rel = "noopener";
    root.append(text("p", "Approved English texts for reference:"), order);
    const heading = text("h3", "The ordinary of the Mass");
    root.append(heading);
    for (const item of Object.values(ordinary)) {
      const d = document.createElement("details");
      d.className = "reading";
      d.append(
        text("summary", item.title),
        text("p", item.meditation, "reading-title"),
        text("div", item.latin, "scripture"),
        text("div", item.english || "", "scripture"),
        text("p", item.englishProvenance || "", "small"),
      );
      root.append(d);
    }
  }
  if (!readings.length)
    root.append(
      text(
        "p",
        "No texts are available for this office on the selected date.",
        "muted",
      ),
    );
}
$("#date").onchange = () => {
  if (!$("#date").checkValidity()) return;
  if (entered) pause();
  hasSession = false;
  loadLiturgy();
};
$("#office").onchange = () => {
  if (entered) pause();
  hasSession = false;
  const name = {
    messes: "Attend Mass",
    vepres: "Vespers",
    complies: "Compline",
    tenebrae: "Miserere",
  }[$("#office").value];
  $(".choice[data-mode=mass] strong").textContent = name;
  loadLiturgy();
};
$("#mass-choice").onchange = () => {
  loadEnglish();
  if (entered) pause();
  hasSession = false;
  resetReflection();
  renderReadings();
};
$$(".choice").forEach(
  (b) =>
    (b.onclick = () => {
      if (selectedMode !== b.dataset.mode) {
        hasSession = false;
        resetReflection();
      }
      selectedMode = b.dataset.mode;
      $$(".choice").forEach((x) => x.classList.toggle("selected", x === b));
      $("#enter-label").textContent = "Enter the chapel";
    }),
);
function openDialog(id) {
  if (entered) {
    massVoice.pause();
    if (choirWaiting) audio.pause();
  }
  document.exitPointerLock?.();
  if (entered) {
    runtime("move", 0, 0);
    runtime("pause", 1);
  }
  $("#" + id).showModal();
}
for (const [button, id] of [
  ["book-open", "book"],
  ["today-open", "book"],
  ["settings-open", "settings"],
  ["sound-open", "sound"],
  ["credits-open", "credits"],
])
  $("#" + button).onclick = () => openDialog(id);
$$("dialog .close").forEach(
  (b) => (b.onclick = () => b.closest("dialog").close()),
);
$$("dialog").forEach((d) => {
  d.addEventListener("close", () => {
    if (entered && !$$("dialog").some((x) => x.open)) {
      runtime("pause", 0);
      if (sessionMode === "mass" && $("#office").value === "messes") {
        if (choirWaiting) {
          runtime("setting", 8, 1);
          runtime("ceremony", 3);
          playMusic();
        } else massVoice.resume();
      }
    }
  });
  d.addEventListener("click", (e) => {
    if (e.target === d && e.clientX < d.getBoundingClientRect().left) d.close();
  });
});
function modeNumber() {
  return selectedMode === "cinema"
    ? 2
    : selectedMode === "wander"
      ? 0
      : { messes: 1, vepres: 3, complies: 4, tenebrae: 5 }[$("#office").value];
}
$("#enter").onclick = async () => {
  if (!engine) return;
  if (selectedMode === "mass" && (!current || loading)) {
    openDialog("book");
    toast("Choose a date with verified liturgy before entering.");
    return;
  }
  entered = true;
  paused = false;
  document.body.classList.add("entered");
  $("#hud").hidden = false;
  $("#next-stage").hidden = selectedMode !== "mass";
  $("#experience-name").textContent =
    selectedMode === "mass"
      ? $(".choice[data-mode=mass] strong").textContent
      : selectedMode === "cinema"
        ? "A cinematic meditation"
        : "In contemplation";
  if (hasSession && sessionMode === selectedMode) runtime("pause", 0);
  else {
    sessionMode = selectedMode;
    stage = -1;
    runtime("start", modeNumber());
    hasSession = true;
    if (selectedMode !== "mass") {
      $("#stage-label").textContent = "A BAROQUE CHAPEL";
      $("#stage-title").textContent =
        selectedMode === "cinema"
          ? "A world held in light."
          : "Be still, and know.";
      $("#stage-caption").textContent =
        selectedMode === "cinema"
          ? "A slow passage beneath the vaults."
          : "Walk softly. Look up. Take your time.";
    }
    if (selectedMode === "mass" && $("#office").value === "messes")
      await startReflection();
  }
  if (selectedMode !== "mass" || $("#office").value !== "messes")
    await playMusic();
  else if (choirWaiting) {
    runtime("setting", 8, 1);
    runtime("ceremony", 3);
    await playMusic();
  } else if (massVoice.queue.length && !massVoice.running) massVoice.resume();
  if (selectedMode !== "mass") audio.loop = true;
  canvas.focus();
};
function pause() {
  if (!entered) return;
  paused = true;
  entered = false;
  runtime("pause", 1);
  document.body.classList.remove("entered", "immersive");
  $("#hud").hidden = true;
  $("#enter-label").textContent = "Return to the chapel";
  document.exitPointerLock?.();
  audio.pause();
  stopNarration();
}
$("#leave").onclick = pause;
$(".wordmark").onclick = (e) => {
  e.preventDefault();
  pause();
};
function toggleUI() {
  if (entered) {
    document.body.classList.toggle("immersive");
    if (document.body.classList.contains("immersive"))
      toast("Press H or Escape to bring back the interface.");
  }
}
$("#hide-ui").onclick = toggleUI;
function nextView() {
  viewpoint = (viewpoint + 1) % 5;
  runtime("view", viewpoint);
  toast(
    [
      "The chapel",
      "The altar & painted reredos",
      "The clerestory windows",
      "The entrance & small organ",
      "The gilded ceiling",
    ][viewpoint],
  );
}
$("#view-next").onclick = nextView;
function toggleKneel() {
  kneeling = !kneeling;
  runtime("setting", 3, kneeling ? 1 : 0);
  $("#kneel").textContent = kneeling ? "Stand · K" : "Kneel · K";
}
$("#kneel").onclick = toggleKneel;
function fullscreen() {
  if (!document.fullscreenElement)
    document.documentElement
      .requestFullscreen?.()
      .catch(() => toast("Fullscreen is unavailable in this browser."));
  else document.exitFullscreen?.();
}
$("#fullscreen").onclick = fullscreen;
$("#next-stage").onclick = () => {
  stopNarration();
  massVoice.stop();
  runtime("next");
};
addEventListener("keydown", (e) => {
  if ($$("dialog").some((x) => x.open)) return;
  if (e.code === "Escape") {
    pause();
    return;
  }
  if (!entered || e.repeat) return;
  if (e.code === "KeyH") toggleUI();
  if (e.code === "KeyK") toggleKneel();
  if (e.code === "KeyV") nextView();
  if (e.code === "KeyF") fullscreen();
  if (e.code === "Space") {
    e.preventDefault();
    runtime("next");
  }
  if (["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight"].includes(e.code))
    e.preventDefault();
});
addEventListener("blur", () => {
  if (entered) pause();
});
document.addEventListener("visibilitychange", () => {
  if (document.hidden && entered) pause();
});
canvas.addEventListener("pointerdown", (e) => {
  if (!entered) return;
  canvas.focus();
  drag = { id: e.pointerId, x: e.clientX, y: e.clientY };
  canvas.setPointerCapture(e.pointerId);
});
canvas.addEventListener("pointermove", (e) => {
  if (!entered) return;
  if (document.pointerLockElement === canvas)
    runtime("look", e.movementX, e.movementY);
  else if (drag?.id === e.pointerId) {
    runtime("look", e.clientX - drag.x, e.clientY - drag.y);
    drag.x = e.clientX;
    drag.y = e.clientY;
  }
});
canvas.addEventListener("pointerup", () => (drag = null));
canvas.addEventListener("pointercancel", () => (drag = null));
canvas.addEventListener("dblclick", () => {
  if (entered) canvas.requestPointerLock?.();
});
$$("#touch-pad button").forEach((b) => {
  b.onpointerdown = (e) => {
    e.preventDefault();
    b.setPointerCapture(e.pointerId);
    runtime("move", ...b.dataset.move.split(",").map(Number));
  };
  for (const ev of ["pointerup", "pointercancel", "lostpointercapture"])
    b.addEventListener(ev, () => runtime("move", 0, 0));
});
function setupAudio() {
  if (audioContext) return;
  const AC = window.AudioContext || window.webkitAudioContext;
  if (!AC) return;
  audioContext = new AC();
  source = audioContext.createMediaElementSource(audio);
  dry = audioContext.createGain();
  wet = audioContext.createGain();
  const convolver = audioContext.createConvolver();
  const rate = audioContext.sampleRate,
    length = Math.floor(rate * 4.8),
    impulse = audioContext.createBuffer(2, length, rate);
  for (let ch = 0; ch < 2; ch++) {
    const buf = impulse.getChannelData(ch);
    let seed = 3481 + ch;
    for (let i = 0; i < length; i++) {
      seed = (seed * 16807) % 2147483647;
      buf[i] =
        ((seed / 2147483647) * 2 - 1) * Math.pow(1 - i / length, 3) * 0.6;
    }
  }
  convolver.buffer = impulse;
  dry.gain.value = 1;
  wet.gain.value = state.reverb;
  source.connect(dry).connect(audioContext.destination);
  source.connect(convolver).connect(wet).connect(audioContext.destination);
}
async function playMusic() {
  if (
    entered &&
    sessionMode === "mass" &&
    $("#office").value === "messes" &&
    !choirWaiting
  ) {
    toast(
      "Mass soundtrack follows the ceremony. Use Wander or Behold for the soundscape.",
    );
    return;
  }
  const expectedStage = stage,
    expectedTrack = track,
    expectedSession = sessionMode;
  const wasEntered = entered;
  try {
    setupAudio();
    await audioContext?.resume();
    // Safari may resolve AudioContext.resume after the visitor has moved on.
    if (
      track !== expectedTrack ||
      sessionMode !== expectedSession ||
      (wasEntered && !entered) ||
      (entered &&
        sessionMode === "mass" &&
        $("#office").value === "messes" &&
        (!choirWaiting || stage !== expectedStage))
    )
      return;
    await audio.play();
  } catch {
    toast("Use the music button to begin the soundtrack.");
  }
}
function selectTrack(id, play = true) {
  if (!titles[id]) return;
  if (
    entered &&
    sessionMode === "mass" &&
    $("#office").value === "messes" &&
    choirWaiting &&
    id !== (stage === 1 ? "kyrie" : "pater")
  ) {
    toast("The choir follows the current Mass section.");
    return;
  }
  audio.loop = !(
    entered &&
    sessionMode === "mass" &&
    $("#office").value === "messes"
  );
  if (track !== id) {
    track = id;
    audio.src = `audio/${id}.ogg`;
  }
  $("#track-title").textContent =
    `${titles[id]} · ${id === "miserere" ? "Allegri" : "Gregorian chant"}`;
  $$(".track-choice").forEach((b) =>
    b.classList.toggle("selected", b.dataset.track === id),
  );
  if (play) playMusic();
}
$("#audio-toggle").onclick = () => (audio.paused ? playMusic() : audio.pause());
audio.onplay = () => {
  document.body.classList.add("music-playing");
  $("#audio-toggle").textContent = "Ⅱ";
  $("#audio-toggle").ariaLabel = "Pause sacred music";
};
audio.onpause = () => {
  document.body.classList.remove("music-playing");
  $("#audio-toggle").textContent = "♫";
  $("#audio-toggle").ariaLabel = "Play sacred music";
};
audio.onerror = () => {
  if (choirWaiting) {
    choirWaiting = false;
    runtime("setting", 8, 0);
    runtime("ceremony", 0);
  }
  toast("This recording could not be loaded. Continue when ready.");
};
for (const id of Object.keys(titles)) {
  const b = document.createElement("button");
  b.className = "track-choice" + (id === track ? " selected" : "");
  b.dataset.track = id;
  b.append(text("strong", titles[id]), text("span", artists[id]));
  b.onclick = () => selectTrack(id);
  $("#tracks").append(b);
}
for (const [id, name] of [
  ["volume", "volume"],
  ["reverb", "reverb"],
  ["sun", "sun"],
  ["bloom", "bloom"],
  ["exposure", "exposure"],
  ["rays", "rays"],
  ["quality", "quality"],
  ["art-style", "artStyle"],
]) {
  $("#" + id).value = state[name];
  $("#" + id).oninput = (e) => {
    state[name] = Number(e.target.value);
    save();
    if (id === "volume") audio.volume = state.volume;
    if (id === "reverb" && wet) wet.gain.value = state.reverb;
    if (id === "sun") runtime("setting", 0, state.sun);
    if (id === "bloom") runtime("setting", 1, state.bloom);
    if (id === "exposure") runtime("setting", 5, state.exposure);
    if (id === "rays") runtime("setting", 6, state.rays);
    if (id === "art-style") runtime("setting", 7, state.artStyle);
    if (id === "quality") {
      runtime("setting", 2, state.quality);
      resize();
    }
  };
}
audio.volume = state.volume;
$("#narration").checked = state.narration;
$("#narration").onchange = (e) => {
  state.narration = e.target.checked;
  save();
  if (!state.narration) stopNarration();
};
$("#auto-continue").checked = state.auto;
$("#auto-continue").onchange = (e) => {
  state.auto = e.target.checked;
  save();
  runtime("setting", 4, state.auto ? 1 : 0);
};
function unfold(content, duration, language = "fr-FR") {
  clearInterval(subtitleTimer);
  const words = content.replace(/\s+/g, " ").split(" ");
  const chunks = [];
  let chunk = "";
  for (const word of words) {
    if (chunk.length + word.length > 145) {
      chunks.push(chunk);
      chunk = "";
    }
    chunk += (chunk ? " " : "") + word;
  }
  if (chunk) chunks.push(chunk);
  let i = 0;
  $("#stage-caption").textContent = chunks[0] || "";
  subtitleTimer = setInterval(
    () => {
      if (!entered || $$("dialog").some((x) => x.open)) return;
      if (++i >= chunks.length) {
        clearInterval(subtitleTimer);
        return;
      }
      $("#stage-caption").textContent = chunks[i];
    },
    Math.max(4000, (duration * 1000) / Math.max(1, chunks.length)),
  );
  narrate(content, language);
}
function stopNarration() {
  massVoice.pause();
  audio.volume = state.volume;
}
function narrate(content, language = "fr-FR") {
  if (!state.narration || !entered || !language.startsWith("en")) return;
  massVoice.preview(content);
}
function findReading(type) {
  return massReadings().find((r) => r.type === type);
}
window.liturgyStage = (index, name, duration) => {
  massVoice.stop();
  stage = index;
  stageName = name;
  clearInterval(subtitleTimer);
  stopNarration();
  $("#stage-label").textContent =
    index < 0
      ? "IN THE PEACE OF THE CHAPEL"
      : $("#office").value === "messes"
        ? "THE ORDER OF MASS"
        : $("#office").selectedOptions[0].textContent.toUpperCase();
  $("#stage-title").textContent = name;
  $("#stage-caption").textContent = "";
  $("#next-stage").hidden = index < 0;
  if (index < 0) {
    choirWaiting = false;
    audio.pause();
    toast(
      "The liturgy is concluded. Remain in contemplation, or return to the entrance.",
    );
    return;
  }
  const office = $("#office").value;
  if (office === "messes") {
    massStage(index);
    return;
  } else if (office === "tenebrae") {
    if (index === 0) {
      selectTrack("miserere", entered);
      $("#stage-caption").textContent =
        "Have mercy upon me, O God. Allegri’s setting of Psalm 50 (51), offered as a musical meditation.";
    } else {
      audio.pause();
      $("#stage-caption").textContent = "Let the last note become silence.";
    }
  } else {
    const sections = officeSections();
    const match = sections.find((r) =>
      (r.type + " " + r.titre)
        .toLowerCase()
        .includes(
          index === 2
            ? "psaume"
            : index === 3
              ? "lecture"
              : index === 4
                ? "cantique"
                : "hymne",
        ),
    );
    if (match) {
      $("#stage-caption").textContent = match.ref || plain(match.titre);
      narrate(plain(match.contenu));
    }
    if (index === 4 && office === "vepres") selectTrack("magnificat", entered);
    if (index === 5 && office === "vepres") selectTrack("pater", entered);
  }
};
function highlightReading(type) {
  $$(".reading").forEach((d, i) => (d.open = massReadings()[i]?.type === type));
}
async function api(path, body) {
  const r = await fetch(path, {
    method: body ? "POST" : "GET",
    headers: body ? { "Content-Type": "application/json" } : {},
    body: body ? JSON.stringify(body) : undefined,
    signal: AbortSignal.timeout(25000),
  });
  const data = await r.json();
  if (!r.ok) throw Error(data.error || "Service unavailable");
  return data;
}
async function startReflection() {
  resetReflection();
  const date = selectedDate;
  try {
    const result = await api("/api/homily", { date, mass: massIndex() });
    if (date !== selectedDate || sessionMode !== "mass") return;
    job = result;
    $("#homily-status").textContent =
      `Ready to consider ${job.total - 1} readings in sequence · ${job.model}`;
    scheduleJob();
  } catch (e) {
    $("#homily-status").textContent = e.message;
  }
}
function scheduleJob() {
  clearTimeout(jobTimer);
  if (!job || jobError || job.status === "complete") return;
  jobTimer = setTimeout(pollJob, 1200);
}
async function pollJob() {
  const id = job?.id;
  if (!id || !entered) {
    scheduleJob();
    return;
  }
  try {
    let result = await api("/api/homily/" + id);
    if (job?.id !== id) return;
    job = result;
    $("#homily-status").textContent =
      result.status === "unavailable"
        ? result.error
        : `${result.completed} of ${result.total} preparation steps · ${result.status} · ${result.model}`;
    if (result.status === "unavailable") {
      jobError = true;
      return;
    }
    if (result.status === "complete") {
      showReflection();
      return;
    }
    if (
      result.status === "ready" &&
      result.completed < Math.min(desiredSteps, result.total)
    ) {
      result = await api("/api/homily/" + id + "/advance", {});
      if (job?.id !== id) return;
      job = result;
    }
    scheduleJob();
  } catch (e) {
    $("#homily-status").textContent = e.message;
    jobError = true;
  }
}
function showReflection(perform = true) {
  if (!job?.reflection) return;
  $("#homily-text").textContent = job.reflection;
  $("#homily-status").textContent =
    `AI-generated · ${job.model} · ${job.steps?.at(-1)?.createdAt || ""}`;
  if (
    perform &&
    state.massSpoken &&
    stage === 8 &&
    entered &&
    !massVoice.running &&
    job?.reflection
  ) {
    massVoice.start([
      {
        role: "Priest",
        text: "An AI-generated devotional reflection. " + job.reflection,
      },
    ]);
  }
  if (!state.massSpoken && stage === 8 && entered) {
    $("#stage-caption").textContent =
      "An AI-generated devotional reflection is ready in the Book of hours.";
    unfold(job.reflection, 240, "en-US");
  }
}
$("#homily-retry").onclick = () => {
  if (!current || $("#office").value !== "messes") {
    toast("Choose a Mass with verified readings.");
    return;
  }
  if (!job) {
    startReflection();
    return;
  }
  jobError = false;
  job.status = "ready";
  desiredSteps = Math.max(desiredSteps, job.completed + 1);
  api("/api/homily/" + job.id + "/advance", {})
    .then((result) => {
      job = result;
      scheduleJob();
    })
    .catch((e) => ($("#homily-status").textContent = e.message));
};
$("#export-prompt").onclick = () => {
  if (!current) {
    toast("Choose a date with verified readings first.");
    return;
  }
  const data = {
    date: selectedDate,
    source: current.source,
    calendar: current.data.informations,
    mass: current.data.messes?.[massIndex()]?.nom,
    readings: massReadings().map((r) => ({
      type: r.type,
      reference: r.ref,
      title: plain(r.titre || ""),
      text: plain(r.contenu),
    })),
    instruction:
      "Analyze each reading separately over time, then synthesize a sourced Catholic devotional reflection. Identify it as AI-generated; never substitute it for scripture or sacramental formulas.",
    session: job,
  };
  const blob = new Blob([JSON.stringify(data, null, 2)], {
      type: "application/json",
    }),
    url = URL.createObjectURL(blob),
    a = document.createElement("a");
  a.href = url;
  a.download = `lumen-reflection-${selectedDate}.json`;
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
};
fetch("data/recordings.json")
  .then((r) => r.json())
  .then((data) => {
    records = data;
    for (const r of records) {
      const p = document.createElement("div");
      p.className = "credit";
      p.append(
        text("strong", titles[r.id]),
        text("p", r.artist + " · " + r.license),
        text("p", r.changes),
      );
      const a = text("a", "Recording source"),
        l = text("a", r.license);
      a.href = r.source;
      l.href = r.licenseUrl;
      a.target = l.target = "_blank";
      a.rel = l.rel = "noopener";
      p.append(a, document.createTextNode(" · "), l);
      $("#recording-credits").append(p);
    }
  })
  .catch(() =>
    $("#recording-credits").append(
      text(
        "p",
        "Recording credits could not load. See web/data/recordings.json.",
      ),
    ),
  );
addEventListener("beforeinstallprompt", (e) => {
  e.preventDefault();
  installPrompt = e;
  $("#install").hidden = false;
});
$("#install").onclick = async () => {
  if (installPrompt) {
    await installPrompt.prompt();
    installPrompt = null;
    $("#install").hidden = true;
  }
};
if ("serviceWorker" in navigator)
  navigator.serviceWorker
    .register("sw.js")
    .then(() => navigator.serviceWorker.ready)
    .then(() => {
      toast("The chapel is being prepared for offline visits.");
    })
    .catch((e) => console.warn("Offline installation unavailable", e));
navigator.serviceWorker?.addEventListener("message", (e) => {
  if (e.data === "offline-ready")
    toast("The chapel and sacred recordings are ready offline.");
});
loadLiturgy();

fetch("data/materials.json")
  .then((r) => r.json())
  .then((items) => {
    const target = document.querySelector("#material-credits");
    for (const item of items) {
      const p = document.createElement("div");
      p.className = "credit";
      p.append(
        text("strong", item.title),
        text("p", item.provider + " · " + item.license),
      );
      if (item.changes) p.append(text("p", item.changes));
      const link = text("a", "Source & attribution");
      link.href = item.source;
      link.target = "_blank";
      link.rel = "noopener";
      p.append(link);
      target.append(p);
    }
  })
  .catch(() => {});
const lightPresets = {
  radiance: { sun: 1.1, bloom: 0.35, exposure: 1.2, rays: 0.65 },
  vespers: { sun: 0.1, bloom: 0.65, exposure: 1.5, rays: 0.25 },
  incense: { sun: 0.85, bloom: 0.65, exposure: 1.2, rays: 1.4 },
};
document.querySelectorAll("[data-light-preset]").forEach(
  (button) =>
    (button.onclick = () => {
      const preset = lightPresets[button.dataset.lightPreset];
      for (const [key, value] of Object.entries(preset)) {
        const input = document.getElementById(key);
        input.value = value;
        input.dispatchEvent(new Event("input"));
      }
      toast(button.textContent + " light");
    }),
);

// Mass has a separate conductor: recordings never run beneath the readings.
let choirWaiting = false;
const massVoice = new MassVoice({
  caption: (value) => ($("#stage-caption").textContent = value),
  role: (value) => runtime("ceremony", value),
  hold: (value) => runtime("setting", 8, value ? 1 : 0),
  complete: () => {
    if (entered && state.auto) runtime("next");
  },
  status: (value) => {
    $("#mass-voice-status").textContent = value;
    $("#voice-progress").textContent = value;
    $("#voice-progress").hidden =
      !entered || !/prepar|unavailable|took too long/i.test(value);
  },
  volume: () => state.volume,
});
function refreshMassVoices() {
  const select = $("#mass-voice"),
    value = select.value || state.massVoice;
  select.replaceChildren(new Option("Cast voices · George & Heart", ""));
  for (const v of massVoice.voices())
    select.add(new Option(`${v.name} · ${v.lang}`, v.voiceURI));
  if ([...select.options].some((o) => o.value === value)) select.value = value;
  if (
    entered &&
    sessionMode === "mass" &&
    state.massSpoken &&
    !massVoice.running &&
    massVoice.queue.length &&
    !$$("dialog").some((d) => d.open)
  )
    massVoice.resume();
}

refreshMassVoices();
$("#mass-voice").onchange = (e) => {
  state.massVoice = e.target.value;
  save();
};
$("#speech-compute").value = ["auto", "wasm", "webgpu"].includes(
  state.speechCompute,
)
  ? state.speechCompute
  : "auto";
$("#speech-compute").onchange = (e) => {
  state.speechCompute = e.target.value;
  save();
  massVoice.pause();
  massVoice.client.reset();
};
$("#voice-preview").onclick = () => massVoice.preview();
$("#mass-spoken").checked = state.massSpoken;
$("#mass-spoken").onchange = (e) => {
  state.massSpoken = e.target.checked;
  save();
  if (entered && sessionMode === "mass" && stage >= 0) massStage(stage);
};
audio.addEventListener("ended", () => {
  if (!choirWaiting || !entered || sessionMode !== "mass") return;
  choirWaiting = false;
  runtime("ceremony", 0);
  runtime("setting", 8, 0);
  if (state.auto) runtime("next");
});
function massStage(index) {
  massVoice.stop();
  choirWaiting = false;
  audio.pause();
  audio.loop = false;
  const targets = { 1: 1, 3: 2, 4: 3, 5: 4, 7: 5, 8: 99 };
  if (targets[index]) {
    desiredSteps = targets[index];
    scheduleJob();
  }
  const say = (role, text) => ({ role, text });
  const priest = (text) => say("Priest", text),
    assembly = (text) => say("Assembly", text);
  const en = english?.readings?.find(
    (r) =>
      r.type ===
      { 3: "lecture_1", 4: "psaume", 5: "lecture_2", 7: "evangile" }[index],
  );
  let parts = [];
  const season = current?.data?.informations?.temps_liturgique;
  if ([3, 4, 5, 7].includes(index)) {
    const type = { 3: "lecture_1", 4: "psaume", 5: "lecture_2", 7: "evangile" }[
      index
    ];
    const original = findReading(type);
    highlightReading(type);
    if (!original) {
      $("#stage-caption").textContent =
        "No reading is appointed at this place for the selected celebration.";
      return;
    }
    if (!en?.text) {
      $("#stage-caption").textContent =
        "English text is not yet available. Read the verified French text in the Book of hours, or continue when ready.";
      return;
    }
    const book = en.reference.replace(/\s+\d+:.*/, "");
    const introduction =
      index === 7
        ? `A reading from the holy Gospel according to ${book}.`
        : index === 4
          ? "A psalm."
          : `A reading from ${book}.`;
    parts = [
      say(index === 7 ? "Priest" : "Lector", `${introduction} ${en.text}`),
    ];
    if (index !== 4)
      parts.push(
        assembly(
          index === 7
            ? "Praise to you, Lord Jesus Christ."
            : "Thanks be to God.",
        ),
      );
  } else if (index === 0) {
    parts = [
      priest(
        "In the name of the Father, and of the Son, and of the Holy Spirit.",
      ),
      assembly("Amen."),
      priest("The Lord be with you."),
      assembly("And with your spirit."),
    ];
  } else if (index === 1 || index === 13) {
    const key = index === 1 ? "kyrie" : "pater";
    $("#stage-caption").textContent =
      `Choir · ${ordinary[key]?.english || ordinary[key]?.meditation || ""}`;
    if (state.massSpoken) {
      choirWaiting = true;
      runtime("setting", 8, 1);
      runtime("ceremony", 3);
      selectTrack(key, false);
      audio.currentTime = 0;
      if (entered) playMusic();
      return;
    }
  } else if (index === 2) {
    parts = ["avent", "careme", "carême"].includes(season)
      ? [priest("Let us pray.")]
      : [
          assembly(
            ordinary.gloria?.english ||
              "Glory to God in the highest. Peace on earth to people of good will.",
          ),
          priest("Let us pray."),
        ];
    $("#mass-voice-status").textContent =
      "The daily Collect is a silent pause; its approved English text has not been supplied.";
  } else if (index === 6) {
    parts = [
      assembly(
        ["careme", "carême"].includes(season)
          ? "Praise to you, O Christ, king of eternal glory."
          : "Alleluia. Alleluia.",
      ),
    ];
  } else if (index === 8) {
    showReflection(false);
    if (!job?.reflection) {
      $("#stage-caption").textContent =
        "A time for reflection. The AI devotional reflection is being prepared from the readings.";
      return;
    }
    parts = [
      say("Priest", "An AI-generated devotional reflection. " + job.reflection),
    ];
  } else if (index === 9) {
    const sunday = new Date(`${current.date}T12:00:00`).getDay() === 0;
    if (sunday)
      parts.push(assembly(ordinary.creed?.english || "I believe in one God."));
    parts.push(
      priest(
        "Let us pray for the Church, for peace in the world, for those who suffer, and for this community.",
      ),
      assembly("Lord, hear our prayer."),
    );
  } else if (index === 10) {
    parts = [
      priest(
        "Let us offer our work, our joys, and our burdens to God in prayer.",
      ),
    ];
  } else if (index === 11) parts = [assembly(ordinary.sanctus?.english || "")];
  else if (index === 12)
    parts = [
      priest(
        "We enter a time of silent contemplation of the Eucharistic prayer.",
      ),
    ];
  else if (index === 14) parts = [assembly(ordinary.agnus?.english || "")];
  else if (index === 15)
    parts = [
      priest("Remain in quiet prayer during this communion meditation."),
    ];
  else if (index === 16)
    parts = [priest("Go in peace."), assembly("Thanks be to God.")];
  $("#stage-caption").textContent = parts
    .map((p) => `${p.role} · ${p.text}`)
    .join(" ");
  // Silent portions retain their contemplative duration after the spoken invitation.
  if ([2, 10, 12, 15].includes(index)) {
    massVoice.complete = () => {};
  } else
    massVoice.complete = () => {
      if (entered && state.auto) runtime("next");
    };
  if (state.massSpoken && parts.length) massVoice.start(parts);
}
