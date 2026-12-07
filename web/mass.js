/* Natural neural voices, generated in a worker on this device. */
class MassVoice {
  constructor({ caption, role, hold, complete, status, volume }) {
    Object.assign(this, { caption, role, hold, complete, status, volume });
    this.client = new NeuralSpeech(status);
    this.serial = 0;
    this.queue = [];
    this.position = 0;
    this.running = false;
  }
  voices() {
    return [
      { voiceURI: "bm_george", name: "George · British English" },
      { voiceURI: "bm_fable", name: "Fable · British English" },
      { voiceURI: "am_michael", name: "Michael · American English" },
      { voiceURI: "af_heart", name: "Heart · American English" },
    ];
  }
  voice(part) {
    const selected = document.querySelector("#mass-voice")?.value;
    if (this.voices().some((v) => v.voiceURI === selected)) return selected;
    return part.role === "Lector" ? "af_heart" : "bm_george";
  }
  compute() {
    return document.querySelector("#speech-compute")?.value || "auto";
  }
  stop(clear = true) {
    ++this.serial;
    this.running = false;
    clearTimeout(this.timer);
    this.client.cancel();
    this.role(0);
    this.hold(false);
    if (clear) {
      this.queue = [];
      this.position = 0;
    }
  }
  start(parts) {
    this.stop();
    for (const part of parts) {
      // Preserve punctuation and natural phrasing; bound input below the model limit.
      const sentences = part.text.match(/[^.!?]+[.!?]+|[^.!?]+$/g) || [];
      for (const sentence of sentences) {
        const words = sentence.trim().split(/\s+/);
        let chunk = "";
        for (const word of words) {
          if (chunk.length + word.length > 260) {
            this.queue.push({ ...part, text: chunk.trim() });
            chunk = "";
          }
          chunk += word + " ";
        }
        if (chunk.trim()) this.queue.push({ ...part, text: chunk.trim() });
      }
    }
    this.position = 0;
    this.resume();
  }
  pause() {
    this.stop(false);
  }
  async resume() {
    if (
      this.running ||
      !this.queue.length ||
      this.position >= this.queue.length
    )
      return;
    const token = ++this.serial;
    this.client.cancel();
    this.running = true;
    this.hold(true);
    try {
      await this.client.unlock();
      while (token === this.serial && this.position < this.queue.length) {
        const part = this.queue[this.position];
        this.caption(`${part.role} · ${part.text}`);
        this.role(0);
        this.status("Preparing natural speech on your device…");
        const clip = await this.client.generate(
          part.text,
          this.voice(part),
          this.compute(),
        );
        if (token !== this.serial) return;
        // One phrase ahead, on the same serialized worker; bounded memory.
        const next = this.queue[this.position + 1];
        if (next)
          this.client
            .generate(next.text, this.voice(next), this.compute())
            .catch(() => {});
        this.status(
          `Natural voice · ${clip.backend === "webgpu" ? "client GPU" : "WebAssembly"} · Kokoro`,
        );
        this.role(
          part.role === "Lector" ? 2 : part.role === "Assembly" ? 3 : 1,
        );
        const finished = await this.client.play(clip, this.volume());
        if (token !== this.serial || !finished) return;
        this.role(0);
        this.position++;
        await new Promise((resolve) =>
          setTimeout(resolve, part.role === "Assembly" ? 450 : 220),
        );
      }
      if (token !== this.serial) return;
      this.running = false;
      this.hold(false);
      this.complete();
    } catch (error) {
      if (token !== this.serial) return;
      this.running = false;
      this.role(0);
      this.hold(false);
      this.status(
        `Natural voice unavailable: ${error.message} Captions remain available; no system voice will replace it.`,
      );
    }
  }
  async preview(
    content = "Let us take a moment of quiet, and listen with open hearts.",
  ) {
    this.stop(false);
    const token = this.serial;
    try {
      await this.client.unlock();
      this.status("Preparing your voice preview…");
      const clip = await this.client.generate(
        content,
        this.voice({ role: "Priest" }),
        this.compute(),
      );
      if (token !== this.serial) return;
      this.status(
        `Voice preview · ${clip.backend === "webgpu" ? "client GPU" : "WebAssembly"} · Kokoro`,
      );
      await this.client.play(clip, this.volume());
    } catch (error) {
      if (token === this.serial)
        this.status(`Voice preview unavailable: ${error.message}`);
    }
  }
}
window.MassVoice = MassVoice;
