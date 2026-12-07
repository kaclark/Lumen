/* Client speech only: no text, microphone, or credentials sent to a speech API. */
class MassVoice {
  constructor({ caption, role, hold, complete, status, volume }) {
    Object.assign(this, { caption, role, hold, complete, status, volume });
    this.serial = 0;
    this.queue = [];
    this.position = 0;
    this.running = false;
  }
  voices() {
    return (
      window.speechSynthesis
        ?.getVoices()
        .filter((v) => v.localService && /^en(?:-|_)/i.test(v.lang)) || []
    );
  }
  stop(clear = true) {
    ++this.serial;
    this.running = false;
    clearTimeout(this.timer);
    window.speechSynthesis?.cancel();
    this.role(0);
    this.hold(false);
    if (clear) {
      this.queue = [];
      this.position = 0;
    }
  }
  start(parts) {
    this.stop();
    this.queue = [];
    for (const part of parts) {
      // Short utterances avoid platform limits and make pause/resume precise.
      const chunks = part.text.match(/[^.!?]+[.!?]+|[^.!?]+$/g) || [];
      for (const chunk of chunks)
        this.queue.push({ ...part, text: chunk.trim() });
    }
    this.position = 0;
    this.resume();
  }
  pause() {
    this.stop(false);
  }
  resume() {
    if (!this.queue.length || this.position >= this.queue.length) return;
    const voices = this.voices();
    if (!voices.length) {
      this.caption(this.queue.map((p) => p.text).join(" "));
      this.status(
        "No installed English voice found. Enable an English system voice in your device’s speech settings; captions remain available.",
      );
      return;
    }
    this.running = true;
    this.hold(true);
    this.status("English ceremony · installed device voices");
    const token = this.serial;
    const speak = () => {
      if (token !== this.serial || !this.running) return;
      const part = this.queue[this.position];
      if (!part) {
        this.running = false;
        this.role(0);
        this.hold(false);
        this.complete();
        return;
      }
      this.caption(`${part.role} · ${part.text}`);
      this.role(part.role === "Lector" ? 2 : part.role === "Assembly" ? 3 : 1);
      const u = new SpeechSynthesisUtterance(part.text);
      const selected = voices.find(
        (v) => v.voiceURI === document.querySelector("#mass-voice")?.value,
      );
      u.voice =
        selected || voices[part.role === "Lector" && voices.length > 1 ? 1 : 0];
      u.lang = u.voice.lang;
      u.rate = 0.88;
      u.pitch = part.role === "Assembly" ? 1.02 : 0.94;
      u.volume = this.volume();
      u.onend = () => {
        if (token !== this.serial) return;
        this.position++;
        this.role(0);
        this.timer = setTimeout(speak, part.role === "Assembly" ? 650 : 350);
      };
      u.onerror = () => {
        if (token !== this.serial) return;
        this.running = false;
        this.role(0);
        this.hold(false);
        this.status(
          "Device speech was interrupted. Captions and manual advance are available.",
        );
      };
      window.speechSynthesis.speak(u);
    };
    speak();
  }
}
window.MassVoice = MassVoice;
