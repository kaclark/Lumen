const VERSION = "lumen-__VERSION__";
const ASSETS = __ASSETS__;
self.addEventListener("install", (event) => {
  event.waitUntil(
    (async () => {
      const c = await caches.open(VERSION);
      await c.addAll(ASSETS);
      await self.skipWaiting();
    })(),
  );
});
self.addEventListener("activate", (event) => {
  event.waitUntil(
    (async () => {
      for (const key of await caches.keys())
        if (key.startsWith("lumen-") && key !== VERSION)
          await caches.delete(key);
      await self.clients.claim();
      for (const client of await self.clients.matchAll())
        client.postMessage("offline-ready");
    })(),
  );
});
self.addEventListener("fetch", (event) => {
  const url = new URL(event.request.url);
  if (
    event.request.method !== "GET" ||
    url.origin !== location.origin ||
    url.pathname.startsWith("/api/")
  )
    return;
  event.respondWith(
    (async () => {
      const cache = await caches.open(VERSION),
        cached = await cache.match(event.request);
      if (cached) {
        const range = event.request.headers.get("range");
        if (range && url.pathname.endsWith(".ogg")) {
          const bytes = await cached.arrayBuffer(),
            m = /bytes=(\d+)-(\d*)/.exec(range);
          if (m) {
            const start = Number(m[1]),
              end = Math.min(
                m[2] ? Number(m[2]) : bytes.byteLength - 1,
                bytes.byteLength - 1,
              );
            if (start > end)
              return new Response(null, {
                status: 416,
                headers: { "Content-Range": `bytes */${bytes.byteLength}` },
              });
            return new Response(bytes.slice(start, end + 1), {
              status: 206,
              headers: {
                "Content-Type": "audio/ogg",
                "Content-Range": `bytes ${start}-${end}/${bytes.byteLength}`,
                "Content-Length": String(end - start + 1),
                "Accept-Ranges": "bytes",
              },
            });
          }
        }
        return cached;
      }
      try {
        const response = await fetch(event.request);
        // Speech assets are large: cache only after use, never delay chapel startup.
        if (
          url.pathname.includes("/speech/") &&
          !url.pathname.includes("/models/") &&
          response.ok
        )
          await cache.put(event.request, response.clone());
        return response;
      } catch {
        if (event.request.mode === "navigate")
          return await cache.match("./index.html");
        return new Response("Offline", { status: 503 });
      }
    })(),
  );
});
