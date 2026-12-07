import { KokoroTTS } from "kokoro-js";
import { env } from "@huggingface/transformers";
import manifest from "./models.json";
// All code, voices and weights come from the same local Docker service.
env.allowRemoteModels = false;
env.allowLocalModels = true;
env.localModelPath = new URL("./models/", self.location.href).href;
env.backends.onnx.wasm.wasmPaths = new URL(
  "./runtime/",
  self.location.href,
).href;
env.useBrowserCache = true;
env.backends.onnx.wasm.numThreads = self.crossOriginIsolated
  ? Math.min(4, navigator.hardwareConcurrency || 2)
  : 1;
env.backends.onnx.wasm.proxy = false;
const model = `kokoro-${manifest.revision.slice(0, 12)}`;
let tts, backend, loading;
function progress(event) {
  if (event.status === "progress")
    self.postMessage({
      type: "status",
      message: `Preparing natural voice · ${event.file?.includes(".onnx") ? "model" : "assets"} ${Math.round(event.progress || 0)}%`,
    });
}
async function load(compute = "auto") {
  if (tts && (compute === "auto" || backend === compute)) return tts;
  if (loading) return loading;
  loading = (async () => {
    if (tts) {
      await tts.model.dispose();
      tts = null;
    }
    let gpu = false;
    if (compute !== "wasm" && navigator.gpu) {
      try {
        gpu = !!(await navigator.gpu.requestAdapter());
      } catch {}
    }
    backend = gpu ? "webgpu" : "wasm";
    if (compute === "webgpu" && !gpu)
      self.postMessage({
        type: "status",
        message: "WebGPU unavailable; using local WebAssembly speech.",
      });
    try {
      tts = await KokoroTTS.from_pretrained(model, {
        device: backend,
        dtype: backend === "webgpu" ? "fp32" : "q8",
        progress_callback: progress,
      });
    } catch (error) {
      if (backend !== "webgpu") throw error;
      self.postMessage({
        type: "status",
        message: "GPU speech unavailable; preparing local WebAssembly voice.",
      });
      backend = "wasm";
      tts = await KokoroTTS.from_pretrained(model, {
        device: "wasm",
        dtype: "q8",
        progress_callback: progress,
      });
    }
    self.postMessage({ type: "ready", backend });
    return tts;
  })().finally(() => (loading = null));
  return loading;
}
// Serialize model execution. The UI only queues the current and next phrase.
let tasks = Promise.resolve(),
  epoch = 0;
self.onmessage = ({ data }) => {
  if (data.type === "cancel") {
    epoch = data.epoch;
    return;
  }
  tasks = tasks.then(async () => {
    if (data.epoch !== epoch) return;
    try {
      const engine = await load(data.compute);
      if (data.epoch !== epoch) return;
      if (data.type === "init") {
        self.postMessage({ type: "initialized", id: data.id, backend });
        return;
      }
      const start = performance.now();
      const audio = await engine.generate(data.text, {
        voice: data.voice,
        speed: 1,
      });
      const samples = new Float32Array(audio.audio);
      self.postMessage(
        {
          type: "audio",
          id: data.id,
          backend,
          rate: audio.sampling_rate,
          samples,
          ms: performance.now() - start,
        },
        [samples.buffer],
      );
    } catch (error) {
      self.postMessage({
        type: "error",
        id: data.id,
        message: String(error.message || error),
      });
    }
  });
};
