// Service worker: open TinkerCAD designs, capture the canvas, loop over a list.

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function notify(msg) {
  // Popup may be closed; ignore "no receiver" errors.
  try {
    chrome.runtime.sendMessage(msg, () => void chrome.runtime.lastError);
  } catch (e) {}
}

// Resolve when the tab finishes loading (or after a timeout).
function waitComplete(tabId, timeout = 40000) {
  return new Promise((resolve) => {
    let done = false;
    const finish = (v) => {
      if (done) return;
      done = true;
      clearTimeout(to);
      chrome.tabs.onUpdated.removeListener(listener);
      resolve(v);
    };
    const to = setTimeout(() => finish(false), timeout);
    function listener(id, info) {
      if (id === tabId && info.status === "complete") finish(true);
    }
    chrome.tabs.onUpdated.addListener(listener);
    chrome.tabs.get(tabId, (t) => {
      if (!chrome.runtime.lastError && t && t.status === "complete") {
        // Give SPA a beat; the listener still handles the real navigation.
      }
    });
  });
}

// Best-effort: fit the circuit to the window so the whole mach is visible.
function fitViewInPage() {
  try {
    const btn = document.querySelector(
      '[aria-label*="fit" i],[title*="fit" i],[data-tooltip*="fit" i]'
    );
    if (btn) btn.click();
    const canvas = document.querySelector("canvas") || document.body;
    canvas.dispatchEvent(
      new KeyboardEvent("keydown", { key: "f", code: "KeyF", bubbles: true })
    );
  } catch (e) {}
}

async function tryFit(tabId) {
  try {
    await chrome.scripting.executeScript({ target: { tabId }, func: fitViewInPage });
  } catch (e) {}
}

async function captureActive(tab) {
  await chrome.tabs.update(tab.id, { active: true });
  try {
    await chrome.windows.update(tab.windowId, { focused: true });
  } catch (e) {}
  await sleep(350);
  return chrome.tabs.captureVisibleTab(tab.windowId, { format: "png" });
}

async function save(dataUrl, filename) {
  await chrome.downloads.download({ url: dataUrl, filename, saveAs: false });
}

function stamp() {
  const d = new Date();
  const p = (n) => String(n).padStart(2, "0");
  return (
    `${d.getFullYear()}${p(d.getMonth() + 1)}${p(d.getDate())}_` +
    `${p(d.getHours())}${p(d.getMinutes())}${p(d.getSeconds())}`
  );
}

async function getPrefix() {
  const s = await chrome.storage.local.get("prefix");
  return s.prefix || "tinkercad";
}

// Crop the full-tab screenshot to the canvas rectangle (device pixels).
async function cropToRect(dataUrl, rect, dpr) {
  const blob = await (await fetch(dataUrl)).blob();
  const bmp = await createImageBitmap(blob);
  if (!rect) return dataUrl;
  const sx = Math.max(0, Math.round(rect.x * dpr));
  const sy = Math.max(0, Math.round(rect.y * dpr));
  const sw = Math.min(bmp.width - sx, Math.round(rect.w * dpr));
  const sh = Math.min(bmp.height - sy, Math.round(rect.h * dpr));
  if (sw <= 0 || sh <= 0) return dataUrl;
  const oc = new OffscreenCanvas(sw, sh);
  oc.getContext("2d").drawImage(bmp, sx, sy, sw, sh, 0, 0, sw, sh);
  const outBlob = await oc.convertToBlob({ type: "image/png" });
  return await new Promise((res) => {
    const fr = new FileReader();
    fr.onload = () => res(fr.result);
    fr.readAsDataURL(outBlob);
  });
}

async function captureRect(tab, rect, dpr) {
  await chrome.tabs.update(tab.id, { active: true });
  try {
    await chrome.windows.update(tab.windowId, { focused: true });
  } catch (e) {}
  await sleep(250);
  const full = await chrome.tabs.captureVisibleTab(tab.windowId, { format: "png" });
  const cropped = await cropToRect(full, rect, dpr);
  const prefix = await getPrefix();
  await save(cropped, `${prefix}_${stamp()}.png`);
}

async function captureCurrent(prefix) {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab || !/tinkercad\.com/.test(tab.url || "")) {
    notify({ type: "status", text: "Tab hien tai khong phai tinkercad.com." });
    return;
  }
  await tryFit(tab.id);
  await sleep(700);
  const data = await captureActive(tab);
  await save(data, `${prefix || "tinkercad"}_current.png`);
  notify({ type: "status", text: "Da chup tab hien tai -> Downloads." });
}

async function runLoop({ urls, delay, prefix }) {
  const tab = await chrome.tabs.create({ url: urls[0], active: true });
  for (let i = 0; i < urls.length; i++) {
    if (i > 0) await chrome.tabs.update(tab.id, { url: urls[i], active: true });
    await waitComplete(tab.id);
    await sleep(delay); // let WebGL render the circuit
    await tryFit(tab.id);
    await sleep(900);
    try {
      const data = await captureActive(tab);
      const name = `${prefix || "tinkercad"}_${String(i + 1).padStart(2, "0")}.png`;
      await save(data, name);
      notify({ type: "progress", i: i + 1, total: urls.length });
    } catch (e) {
      notify({ type: "status", text: `Loi o design ${i + 1}: ${e.message}` });
    }
  }
  notify({ type: "done", total: urls.length });
}

chrome.runtime.onMessage.addListener((msg, _sender, sendResponse) => {
  (async () => {
    if (msg.type === "captureCurrent") await captureCurrent(msg.prefix);
    else if (msg.type === "runLoop") await runLoop(msg);
    else if (msg.type === "captureRect" && _sender.tab)
      await captureRect(_sender.tab, msg.rect, msg.dpr || 1);
    sendResponse({ ok: true });
  })();
  return true; // keep the message channel open for the async reply
});

// Keyboard shortcut (Ctrl+Shift+S): tell the page's content script to capture.
chrome.commands.onCommand.addListener(async (command) => {
  if (command !== "capture") return;
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (tab && /tinkercad\.com/.test(tab.url || "")) {
    chrome.tabs.sendMessage(tab.id, { type: "doCapture" }, () =>
      void chrome.runtime.lastError
    );
  }
});
