"use strict";
// This runs before the app and WASM loader, so even an early failure is visible.
window.engineFailed = (message) => {
  if (window.lumenStarted || window.lumenStartupError) return;
  window.lumenStartupError = String(message || "Unknown renderer error");
  document.body.classList.add("engine-failed");
  document.querySelector("#enter").disabled = true;
  document.querySelector("#enter-label").textContent = "Chapel could not start";
  document.querySelector("#load-note").textContent =
    "Startup error: " + String(message || "Unknown renderer error").slice(0, 500);
  document.querySelector("#startup-recovery").hidden = false;
};
addEventListener("error", (event) => {
  const resource = event.target?.src;
  if (resource && /\/(app|engine)\.js(?:\?|$)/.test(resource))
    window.engineFailed("The engine download failed. Reset cached app files and retry.");
  else if (event.message) window.engineFailed(event.message);
}, true);
addEventListener("unhandledrejection", (event) => {
  window.engineFailed(event.reason?.message || event.reason);
});
window.lumenStartupTimer = setTimeout(() => {
  if (window.lumenStarted || window.lumenStartupError) return;
  document.querySelector("#load-note").textContent =
    "Startup is taking longer than expected. You can reset cached app files and retry; your preferences will be kept.";
  document.querySelector("#startup-recovery").hidden = false;
}, 30000);
