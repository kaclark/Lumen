# Lumen · A Baroque Chapel

A locally hosted, installable PWA built in the manner of **Erim-Strike**: a **C11 engine, embedded Lua, SDL2, and WebAssembly**, with a browser shell. Chapel geometry and lighting render on the **client GPU through WebGL2**. No runtime game-engine CDN or external model assets are required.

## Run with Docker

```sh
docker compose up -d --build --wait
```

Open **http://localhost:8088**. The port is bound to loopback. To use another port, set `CATHEDRAL_PORT=8090` in `.env`. Stop with `docker compose down`; the named data volume preserves calendar responses and model receipts. Re-run the build command after changing source files.

`Dockerfile` compiles the C/Lua engine with digest-pinned Emscripten 7.0.1, then serves the PWA and local API from an unprivileged Python container with a read-only root filesystem. The API and static assets share an origin. No Node runtime is needed.

## The experience

- **Attend Mass:** a paced educational order with real date-specific readings, progressive scripture captions, Latin ordinary, contemplation, and a separately identified AI devotional reflection.
- **Wander:** walk through a small chapel, approach the altar, and look closely at the carved ceiling and gilded reredos.
- **Behold:** a slow cinematic camera through the chapel.
- **Book of hours:** select a date, a Mass where several are appointed, Vespers, Compline, or a Miserere listening meditation. Read complete official French scripture and office texts.
- **Soundscape:** five bundled, real recordings, volume, and adjustable chapel reverberation.
- **Light:** adjustable daylight, bloom, and GPU rendering resolution.
- **Narration:** optional device speech synthesis for scripture (French), the ordinary (Latin, voice availability varies), and reflection (English).

WASD walks; drag looks; double-click captures the mouse; arrow keys look. **K** kneels, **V** changes viewpoint, **H** hides the interface, **F** requests fullscreen, **Space** continues the liturgy, and **Escape** pauses. Touch movement buttons are available on small screens. Opening the book or settings pauses movement and the liturgy. Backgrounding the page pauses the experience. Manual liturgical pacing is available in settings.

## Client rendering

The experience is now an **original 10 × 18 metre Baroque chapel**, with warm stucco, dark marble, paired twisted gilded columns, carved foliage, a painted reredos, a broken pediment, a small chandelier, amber windows, and a coffered barrel ceiling. The altar and ceiling receive most of the detail. The room is imagined; it does not reproduce a particular historic church.

The chapel contains **172,650 triangles**, compared with 3,121,868 in the previous cathedral: **94.5% fewer**. Indexed geometry occupies about **20.0 MB** of GPU buffers instead of 362 MB. The native mesh regression test enforces a 250,000 triangle ceiling, room bounds, finite geometry, correct surface winding, and quad indexing. The previous cathedral remains in Git history.

Rendering costs are bounded as well as geometry:

- **Balanced** uses 85% viewport resolution, capped at 1440 × 900, with up to 2× MSAA; Gentle uses 65% and no MSAA. Radiant uses at most native resolution and enables floor reflections.
- Visiting renders at most **30 fps**; the entrance and paused dialogs render at most **4 fps**. Hidden documents stop drawing.
- Static directional shadows use a **1024² map** fitted to the chapel, improving effective detail despite the smaller texture.
- Incense light integrates **8 samples at quarter resolution** in Balanced, rather than 32 at half resolution. Gentle uses 6 samples; Radiant uses 16. Bloom uses two half-resolution passes instead of four.
- Materials retain GGX shading, photographed marble/wood/stone, HDR where supported and tone mapping. Costly stone parallax, depth-derived ambient occlusion, and layered procedural noise have been removed. Floor reflections are reserved for Radiant.
- Old saved cathedral settings migrate once to the lighter Balanced chapel profile; audio and liturgical preferences persist.

These are measured mesh counts and explicit rendering limits, not a claim about frame rate or power on every device. Liturgy, official readings, sequential reflections, music and offline installation continue to use the C/Lua/WebAssembly engine.

## Liturgy and scripture

The server retrieves the selected day from the [official AELF API](https://api.aelf.org/) using the **France calendar**, retaining source, retrieval time, celebration choices, liturgical year, season, color, and the supplied scripture text. It caches each successful response. It never calculates a replacement lectionary or substitutes another day’s readings. French texts are displayed intact; English reading labels and reflections are distinct. The December 6, 2026 Mass, Vespers, and Compline are bundled as an explicitly dated starting point for offline access.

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

Bundled photographic textures come from **Poly Haven**, licensed CC0 1.0: Sandstone Blocks 08 (2K albedo and OpenGL normal), Marble 01, and Wood Table. The ceiling medallion is original imagined artwork made with the built-in imagegen tool, stored at [`web/textures/chapel-fresco.jpg`](web/textures/chapel-fresco.jpg). Its exact generation prompt, tool, and provenance are in [`web/data/chapel-fresco.json`](web/data/chapel-fresco.json); it is not a photograph or reproduction of an existing fresco. It is mapped onto a curved oval with only 48 triangles. The framed altarpiece is Carlo Saraceni’s *The Dormition of the Virgin*, ca. 1612, provided as a public-domain image by **The Metropolitan Museum of Art**. Original downloads, license links, file sizes and hashes are recorded in [`web/data/materials.json`](web/data/materials.json), and the sources are credited in the experience. Run `uv run python scripts/fetch-materials.py` to reproduce the photographic downloads while preserving the generated fresco and its provenance. All maps and artwork join the PWA’s offline cache.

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
- `src/ornament.h`: shared carved capitals, solid foliage, scrollwork, statues, gilded frames and twisted columns.
- `src/renderer.h`: WebGL2 materials, indexed mesh upload, shadow map, HDR, MSAA, and bloom.
- `src/shaders/`: readable GLSL for physical materials, shadows, volume integration, reflections, and postprocessing.
- `scripts/embed-shaders.py`: embeds GLSL into the C build without runtime shader downloads.
- `gameplay/liturgy.lua`: pacing for Mass, Vespers, Compline, and Miserere meditation.
- `web/`: PWA interface, recordings, fonts, bundled liturgy, and offline worker.
- `server/app.py`: local static host, calendar cache, model adapter, sequential work queue, and provenance.
- `scripts/build.sh`: C11/Lua to WebAssembly build and content-versioned offline manifest.
- `Dockerfile`, `compose.yml`: reproducible local build and service, port 8088.
