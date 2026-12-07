/* Local neural synthesis. No browser/system voice and no remote speech API. */
class NeuralSpeech {
  constructor(status) {
    this.status = status;
    this.pending = new Map();
    this.cache = new Map();
    this.inflight = new Map();
    this.id = 0;
    this.epoch = 0;
  }
  unlock() {
    if (!this.context) {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (!AC) throw Error("Audio playback is unavailable in this browser.");
      this.context = new AC();
      this.gain = this.context.createGain();
      this.gain.connect(this.context.destination);
    }
    return this.context.resume();
  }
  connect() {
    if (this.worker) return;
    this.worker = new Worker("speech/worker.js", { type: "module" });
    this.worker.onmessage = ({ data }) => {
      if (data.type === "status") {
        this.status(data.message);
        return;
      }
      if (data.type === "ready") {
        this.backend = data.backend;
        return;
      }
      const request = this.pending.get(data.id);
      if (!request) return;
      clearTimeout(request.timer);
      this.pending.delete(data.id);
      if (data.type === "error") request.reject(Error(data.message));
      else request.resolve(data);
    };
    this.worker.onerror = () => {
      for (const r of this.pending.values()) {
        clearTimeout(r.timer);
        r.reject(
          Error("The local voice worker stopped. Try the WebAssembly option."),
        );
      }
      this.pending.clear();
      this.worker.terminate();
      this.worker = null;
    };
    this.worker.postMessage({ type: "cancel", epoch: this.epoch });
  }
  generate(text, voice, compute = "auto") {
    const key = JSON.stringify([text, voice, compute]);
    if (this.cache.has(key)) return Promise.resolve(this.cache.get(key));
    if (this.inflight.has(key)) return this.inflight.get(key);
    this.connect();
    const id = ++this.id;
    const promise = new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.pending.delete(id);
        reject(
          Error(
            "Voice preparation took too long. Try WebAssembly in Voice settings.",
          ),
        );
      }, 180000);
      this.pending.set(id, {
        timer,
        reject,
        resolve: (data) => {
          if (data.samples) {
            this.backend = data.backend;
            this.cache.set(key, data);
            // Keep a few recent sentences; never cache an entire Mass in RAM.
            let samples = [...this.cache.values()].reduce(
              (n, c) => n + c.samples.length,
              0,
            );
            while (this.cache.size > 8 || samples > 24000 * 90) {
              const first = this.cache.keys().next().value;
              samples -= this.cache.get(first).samples.length;
              this.cache.delete(first);
            }
          }
          resolve(data);
        },
      });
      this.worker.postMessage({
        type: "synthesize",
        id,
        epoch: this.epoch,
        text,
        voice,
        compute,
      });
    });
    this.inflight.set(key, promise);
    promise.then(
      () => {
        if (this.inflight.get(key) === promise) this.inflight.delete(key);
      },
      () => {
        if (this.inflight.get(key) === promise) this.inflight.delete(key);
      },
    );
    return promise;
  }
  async play(clip, volume) {
    const epoch = this.epoch;
    await this.unlock();
    if (epoch !== this.epoch) return false;
    const buffer = this.context.createBuffer(1, clip.samples.length, clip.rate);
    buffer.copyToChannel(clip.samples, 0);
    this.gain.gain.setValueAtTime(volume, this.context.currentTime);
    const node = this.context.createBufferSource();
    node.buffer = buffer;
    node.connect(this.gain);
    this.node = node;
    return new Promise((resolve) => {
      this.finish = resolve;
      node.onended = () => {
        if (this.node === node) {
          this.node = null;
          this.finish = null;
        }
        node.disconnect();
        resolve(true);
      };
      node.start();
    });
  }
  reset() {
    this.cancel();
    this.worker?.terminate();
    this.worker = null;
  }
  cancel() {
    ++this.epoch;
    if (this.node) {
      this.node.onended = null;
      try {
        this.node.stop();
      } catch {}
      this.node.disconnect();
      this.node = null;
    }
    this.finish?.(false);
    this.finish = null;
    for (const r of this.pending.values()) {
      clearTimeout(r.timer);
      r.reject(new DOMException("Voice canceled", "AbortError"));
    }
    this.pending.clear();
    this.inflight.clear();
    this.worker?.postMessage({ type: "cancel", epoch: this.epoch });
  }
}
window.NeuralSpeech = NeuralSpeech;
