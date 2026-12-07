# Lumen · A Baroque Chapel

A locally hosted, installable PWA built in the manner of **Erim-Strike**: a **C11 engine, embedded Lua, SDL2, and WebAssembly**, with a browser shell. Chapel geometry and lighting render on the **client GPU through WebGL2**. No runtime game-engine CDN or external model assets are required.

## Run with Docker

```sh
docker compose up -d --build --wait
```

Open **http://localhost:8088**. The port is bound to loopback. To use another port, set `CATHEDRAL_PORT=8090` in `.env`. Stop with `docker compose down`; the named data volume preserves calendar responses and model receipts. Re-run the build command after changing source files.

`Dockerfile` compiles the C/Lua engine with digest-pinned Emscripten 7.0.1, then serves the PWA and local API from an unprivileged Python container with a read-only root filesystem. The API and static assets share an origin. No Node runtime is needed.

If Safari stays on “Kindling the light…”, open **http://localhost:8088/recover.html** in that same browser. It unregisters Lumen’s worker, clears only Lumen’s offline app caches, refreshes startup scripts, and reloads. Preferences, dates and server-side reflection receipts are preserved. Startup errors now appear beneath the entry button instead of leaving a silent loading screen. Blocked browser storage and malformed saved settings no longer prevent GPU startup.

## The experience

- **Attend Mass:** a paced educational order with real date-specific readings, progressive scripture captions, Latin ordinary, contemplation, and a separately identified AI devotional reflection.
- **Wander:** walk through a small chapel, approach the altar, and look closely at the carved ceiling and gilded reredos.
- **Behold:** a slow cinematic camera through the chapel.
- **Book of hours:** select a date, a Mass where several are appointed, Vespers, Compline, or a Miserere listening meditation. Read complete official French scripture and office texts.
- **Soundscape:** five bundled, real recordings, volume, and adjustable chapel reverberation.
- **Light:** adjustable daylight, bloom, and GPU rendering resolution.
- **Mass audio:** a separate ceremony conductor, enabled by default. Kokoro neural voices read the priest, lector and assembly; real choir recordings sing the Kyrie and Pater noster at their assigned stages. No atmospheric music runs beneath scripture. Completion follows actual audio playback, with sentence-sized generation and one phrase prepared ahead. Pause, dialogs, leaving and hidden tabs cancel queued work and playback. Returning restarts the interrupted phrase.
- **Neural speech on the client:** a dedicated browser worker runs [Kokoro-82M](https://huggingface.co/onnx-community/Kokoro-82M-v1.0-ONNX) through locked `kokoro-js`, Transformers.js and ONNX Runtime Web dependencies. Automatic mode tries WebGPU with FP32 weights, then WebAssembly with Q8 weights. WebAssembly uses up to four threads when cross-origin isolation is available. Model code, weights and four voice packs are served by the local Docker container. No speech text is sent to a speech service; there is no system-voice fallback. Whisper is speech recognition and is not the synthesis model.
- **Voice controls:** Settings → Natural voice provides George, Fable, Michael and Heart, plus a preview button and automatic/WebGPU/WebAssembly processing selection. Cast mode uses George for the priest and Heart for the lector. Speech preserves model pitch and speed. Model weights are approximately 93 MB for Q8 or 326 MB for FP32, plus the speech runtime, transferred from localhost; browser caching supports offline reuse where storage permits. Large speech assets are loaded on demand and do not block chapel installation. First preparation and synthesis can take time; the HUD reports progress and captions stay available on error.
- **Visual presentation:** the primitive priest, lector and chorister meshes have been removed. Recorded choir audio and role captions remain. The C11/WebAssembly architecture and client GPU chapel renderer are preserved.
- **English scripture:** `/api/english?date=YYYY-MM-DD&mass=0` retrieves public-domain World English Bible passages matching the selected France-calendar references, using Douay-Rheims 1899 for Psalms to preserve Vulgate chapter/heading verse numbers. Partial verses expand to whole verses and are labeled. Unsupported/ambiguous references and unavailable books fail visibly, never using a model to invent scripture. Source URLs are retained; successful results are cached. The dated December 6 example is bundled offline.
- **Presentation scope:** English ordinary texts are Lumen study renderings of the accompanying Latin (traditional Lord’s Prayer), not the approved modern English Missal. The daily Collect, Eucharistic prayer and Communion are still contemplative pauses. This is a guided devotional presentation, not yet every spoken text of a complete Mass. The book links to the official English USCCB lectionary, whose regional calendar and translation differ.

WASD walks; drag looks; double-click captures the mouse; arrow keys look. **K** kneels, **V** changes viewpoint, **H** hides the interface, **F** requests fullscreen, **Space** continues the liturgy, and **Escape** pauses. Touch movement buttons are available on small screens. Opening the book or settings pauses movement and the liturgy. Backgrounding the page pauses the experience. Manual liturgical pacing is available in settings.

## Client rendering

The scene is an **original 10 × 18 × 11.5 metre Baroque chapel**, rebuilt from photographic study of [Würzburg’s Hofkirche](https://www.residenz-wuerzburg.de/deutsch/residenz/hofkirch.htm) and [Munich’s Asamkirche](https://commons.wikimedia.org/wiki/File:Altar_Asamkirche.JPG). Paired rose marble columns, deep charcoal/white/gold cornices, scalloped balustraded galleries, recessed side altars, sculpted acanthus panels, floral swags and cartouches replace the former plain room. A large painted vault and altar lunette complete the composition. The photographs guide the materials and architectural vocabulary; this is not a measured replica.

The chapel contains **223,134 triangles**. Exact attribute-based vertex sharing reduces the uploaded mesh to **13.64 MB**, preserving geometry, normals, material assignments and baked contact shading. Only unused UV coordinates are discarded for known world-mapped materials; painting, glass and relief UVs are preserved. The native regression reconstructs every indexed vertex against the original attributes.

Pews face the altar: seat backs sit on the entrance side and kneelers on the altar side. Side altars occupy genuine 64 cm deep half-cylinder niches with sculpted scallop-shell half-domes and swept ogee arch surrounds. Twenty-flute column shafts, acanthus capitals, upper pilasters, warm marble dado panels and projecting altar shelves deepen the walls. Recessed green-grey ceiling coffers, ivory-and-gold mouldings, floral bosses, gilded arabesques and a broad oval cornice surround the central fresco. The rear has a cased three-tower organ above a supported balustraded gallery, arched double doors and a painted tympanum.

Small railing blocks and distant relief meshes use less geometry to fund these architectural forms. The native mesh test enforces a 250,000 triangle ceiling, room bounds, finite geometry, surface winding, pew orientation, original quad indexing and lossless sharing of all used vertex attributes. The ray-traced contact bake and room probe are rebuilt from the same architecture.
Rendering costs are bounded as well as geometry:

- **Beautiful** preserves native CSS resolution and accounts for Retina displays up to 1.5×, capped at **1920 × 1200**, with up to 2× MSAA. **Radiant** uses up to 2× display density, capped at **2560 × 1600**, and adds floor screen-space reflections. **Gentle** uses 70% CSS resolution and no MSAA. The settings show the actual pixel dimensions.
- Visiting renders at most **30 fps**; the entrance and paused dialogs render at most **4 fps**. Hidden documents stop drawing.
- Static directional shadows use a **1024² map** fitted to the chapel, improving effective detail despite the smaller texture.
- Incense light integrates **8 samples at quarter resolution** in Balanced, rather than 32 at half resolution. Gentle uses 6 samples; Radiant uses 16. Bloom uses two half-resolution passes instead of four.
- Bevelled stone/wood edges catch highlights. GGX materials use a **64² six-face HDR room probe**, captured once after textures load, with parallax correction and roughness-dependent reflection blur. All profiles get room reflections; Radiant adds screen-space floor reflections.
- **Contact shading is baked during the build**: a native C BVH traces 20 cosine-weighted rays per sampled mesh vertex over a 1.25 m radius. The checked-in bake is reused when its geometry and baker hashes match. No runtime AO ray tracing or screen-space AO is needed. `python3 scripts/bake-occlusion.py --force` regenerates it.
- **Natural · stone & light** remains the default. Settings also offer **Illustrated · ink & gold**, with ink contours, stepped shading, hatching and a graphic-novel palette. This is a deliberate stylized alternative, not a claim of photorealism.
- Old saved cathedral settings migrate once to the Balanced chapel profile with revised lighting; audio and liturgical preferences persist.

These are measured mesh counts and explicit rendering limits, not a claim about frame rate or power on every device. Liturgy, official readings, sequential reflections, music and offline installation continue to use the C/Lua/WebAssembly engine.

## Liturgy and scripture

The server retrieves the selected day from the [official AELF API](https://api.aelf.org/) using the **France calendar**, retaining source, retrieval time, celebration choices, liturgical year, season, color, and the supplied scripture text. It caches each successful response. It never calculates a replacement lectionary or substitutes another day’s readings. French texts are displayed intact alongside separately sourced English study passages; reflection remains separately identified as AI-generated. The December 6, 2026 Mass, Vespers, and Compline are bundled as an explicitly dated starting point for offline access.

The calendar is the **contemporary Roman liturgy**, not a reconstruction of the medieval Parisian Use or a historical missal. The Mass order is an educational audiovisual representation, not a sacramental celebration. The Gloria’s seasonal omission is indicated; weekday second readings are not invented. Eucharistic prayer and Communion are represented by contemplation rather than generated sacramental speech. Recordings form an atmospheric collection, not a complete calendar-matched sung Mass. Vespers and Compline use actual office texts in the book; musical excerpts do not claim to be a complete performance of those offices.

Textes liturgiques **© AELF, Paris**. The [AELF API is offered for noncommercial use](https://www.aelf.org/page/abonnements). This local experience is for personal noncommercial use. Office hymns can carry additional author and publisher credits retained in the original API response. Obtain the appropriate permissions before commercial distribution. Latin ordinary texts are traditional texts; accompanying meditations are original.

## Progressive model preparation

Add your key to the checkout’s ignored `.env`:

```dotenv
OPENAI_API_KEY=your-key
OPENAI_MODEL=gpt-4.1-mini
```

Compose accepts `export OPENAI_API_KEY=...` as well. The **server only** reads the key. When a key is set, the default provider is the [OpenAI Responses API](https://developers.openai.com/api/reference/resources/responses/methods/create), with response storage disabled. The browser receives no credentials. Rebuild/recreate the service after editing environment configuration.

Each Mass creates a fresh session without making a model request. At successive liturgical stages, the browser asks the server to analyze **one reading per request**. One server worker serializes model work. Near the Gospel/homily, a separate final request combines the verified scripture, calendar context, and the preceding notes into a reflection. Changing the date or Mass starts new inputs. A session is never reused as the result for another model or date.

Every successful step records the full input, its SHA-256 hash, returned model version, timestamp, response ID, usage where supplied, and generated output in the persistent data volume. The Book of hours can export verified reflection inputs and any generated steps. The generated reflection is always labeled, and is not ecclesiastically approved. Models can make mistakes; source references remain available for review. Fresh runs can vary even with the same materials and model.

Without a reachable model or valid key, the liturgy still works and the preparation status reports the failure; there is no fabricated generated fallback. Retry from the book after correcting the provider. Requests have bounded output and timeouts; account quota and rate limits are reported. Only one worker performs generation at a time.

For Ollama instead, leave `OPENAI_API_KEY` empty and set:

```dotenv
MODEL_URL=http://host.docker.internal:11434/api/generate
MODEL_NAME=llama3.2:3b
```

For another OpenAI-compatible provider use its `/v1/chat/completions` URL, `MODEL_NAME`, and optional `MODEL_API_KEY`. The URL and key are server configuration, never browser input.

## PWA and offline use

After the first successful online visit, the service worker caches the complete static app, engine, fonts, icons, and recordings. Wait for the offline-ready message before disconnecting. Previously visited liturgical dates remain in browser storage, while the server also retains its calendar cache. A new date needs internet access. Model generation needs the Docker server and a reachable model provider. Installing is browser dependent: use the Install button when offered, or your browser’s Add to Home Screen / install menu. HTTPS or localhost is required for service workers.

## Physical materials and artwork

Marble color maps are **ambientCG Marble012 and Marble006 (CC0)**; the wood is **Poly Haven Wood Table (CC0)**. Marble columns use blended projections to avoid seams on curved surfaces. The original ceiling painting is at [`web/textures/chapel-fresco.jpg`](web/textures/chapel-fresco.jpg), with exact prompt in [`web/data/chapel-fresco.json`](web/data/chapel-fresco.json). The new original ornament atlas is [`web/textures/baroque-relief.png`](web/textures/baroque-relief.png); its exact prompt and photograph reference credit are in [`web/data/baroque-relief.json`](web/data/baroque-relief.json). The reference photograph is by **Bärwinkel,Klaus, CC BY 3.0**. Neither generated artwork is presented as a historical reproduction. The altarpiece is Carlo Saraceni’s *The Dormition of the Virgin*, ca. 1612, supplied as a public-domain image by **The Metropolitan Museum of Art**.

All asset source URLs, licenses, sizes and hashes are in [`web/data/materials.json`](web/data/materials.json); photographic architectural references are in [`web/data/architecture-references.json`](web/data/architecture-references.json), also linked in the experience. Run `uv run python scripts/fetch-materials.py` to refresh downloadable materials, preserving generated artwork. Run `uv run --with pillow python scripts/build-relief.py` to regenerate the compact ornamental height/coverage fields. All six textures join the PWA offline cache.

## Recording provenance

Unmodified source recordings are bundled in `web/audio/`. The in-app credits and [`web/data/recordings.json`](web/data/recordings.json) give original pages, artists, license links, byte counts, and file hashes. Playback reverberation is optional and applied in real time.

| Recording | Artist | License |
| --- | --- | --- |
| Miserere mei, Deus · Allegri | Ensamble Escénico Vocal | CC BY 3.0 |
| Rorate | Membeth | Public domain |
| Kyrie eleison | Schola Gregoriana | CC BY-SA 3.0 |
| Pater Noster | Schola Gregoriana | CC BY-SA 3.0 |
| Antiphona et Magnificat | Schola Gregoriana | CC BY-SA 3.0 |

Run `uv run python scripts/fetch-assets.py` to explicitly re-download recordings and rebuild their provenance file. Asset downloads are not part of normal container startup. Local fonts are Cormorant Garamond and Manrope, with their SIL Open Font Licenses in `web/fonts/`.

## Validation

With the Docker service running:

```sh
uv run python -m unittest discover -s tests -p 'test_*.py'
uv run --with playwright python tests/browser.py
```

The browser test uses installed Chromium or `PLAYWRIGHT_CHROMIUM_EXECUTABLE`; if none is installed, explicitly install one with `uv run --with playwright python -m playwright install chromium`. Tests cover mesh budgets, winding, real WASM/GPU startup, bounded canvas resolution, paused frame caps, hidden-document suspension, movement, kneeling, viewpoints, reading provenance, export, Mass and Vespers, mobile fit, and offline engine/music/reading access. Model tests use fixtures to verify incremental work, synthesis order, provenance, and failure behavior; they do not spend API credits. Browser screenshots are saved in `.build/`.

For host development with Emscripten installed: `bash scripts/build.sh`, then `BIND=127.0.0.1 PORT=8088 python3 server/app.py`. Production/local preview should use Compose.

## Source map

- `src/cathedral.c`: C geometry, camera, collision, and Lua-driven liturgy.
- `src/chapel.h`: compact chapel shell, ceiling, altar, reredos, windows, pews and chandelier.
- `src/ornament.h`: shared smooth surfaces, solid foliage, scrollwork and gilded frames.
- `src/mesh.h`: exact vertex sharing with material-aware UV preservation.
- `src/renderer.h`: WebGL2 materials, indexed mesh upload, shadow map, HDR, MSAA, and bloom.
- `src/shaders/`: readable GLSL for physical materials, shadows, volume integration, reflections, and postprocessing.
- `scripts/embed-shaders.py`: embeds GLSL into the C build without runtime shader downloads.
- `gameplay/liturgy.lua`: pacing for Mass, Vespers, Compline, and Miserere meditation.
- `web/`: PWA interface, recordings, fonts, bundled liturgy, and offline worker.
- `server/app.py`: local static host, calendar cache, model adapter, sequential work queue, and provenance.
- `scripts/build.sh`: C11/Lua to WebAssembly build and content-versioned offline manifest.
- `Dockerfile`, `compose.yml`: reproducible local build and service, port 8088.

Safari startup checks: `uv run --with playwright python tests/startup.py` uses an explicitly installed Playwright WebKit browser. It covers fresh startup, corrupt preferences, blocked storage, shader failure reporting and cache recovery with preference preservation. Install the test browser explicitly with `uv run --with playwright python -m playwright install webkit` if needed.

Rendering regression checks: `uv run --with playwright python tests/render.py`. Full browser flows can use Safari’s engine with `BROWSER=webkit uv run --with playwright python tests/browser.py`. The new ray-tracer tests compare known hits, misses and open/occluded hemispheres.

Mass verification: `uv run --with playwright python tests/mass.py` uses a deterministic neural-client fixture to check voice selection, sentence resume/cancellation, Advent omission, assigned choir audio, stage holds, English provenance, removal of placeholder figures and model-failure captions. `uv run --with playwright python tests/neural.py` performs real WebAssembly synthesis, verifies finite non-silent PCM, tests cancellation and proves offline voice reuse. `BROWSER=chromium uv run --with playwright python tests/neural.py` checks real WebGPU synthesis on an available adapter. These test browsers must be explicitly installed. `python3 -m unittest discover -s tests -p 'test_*.py'` also tests reference parsing and Psalm numbering.

Speech builds use `speech/package-lock.json` and a pinned model revision with SHA-256 verification for every downloaded asset in `speech/models.json`. Docker caches weights independently of application code. Generated weights and bundles are not committed. The distribution includes package licenses and `/speech/provenance.json`; Kokoro weights are Apache-2.0. The phonemizer uses eSpeak NG only to produce phonemes; its synthetic voice is never played.
