// Injected on tinkercad.com: a floating "Chup" button + capture-on-command.
// Lets you build the circuit by hand, then grab a clean screenshot of the canvas.

(function () {
  if (window.__tcCaptureInjected) return;
  window.__tcCaptureInjected = true;

  function biggestCanvas() {
    let best = null,
      area = 0;
    for (const c of document.querySelectorAll("canvas")) {
      const r = c.getBoundingClientRect();
      const a = r.width * r.height;
      if (a > area) {
        area = a;
        best = r;
      }
    }
    return best;
  }

  function flash(text) {
    btn.textContent = text;
    setTimeout(() => (btn.textContent = "📸 Chụp mạch"), 1500);
  }

  function capture() {
    const r = biggestCanvas();
    const rect = r
      ? { x: r.left, y: r.top, w: r.width, h: r.height }
      : null; // null -> background chụp cả tab
    chrome.runtime.sendMessage(
      { type: "captureRect", rect, dpr: window.devicePixelRatio || 1 },
      (res) => {
        if (chrome.runtime.lastError) return flash("Lỗi ✕");
        flash("Đã lưu ✓");
      }
    );
  }

  // Floating button
  const btn = document.createElement("button");
  btn.textContent = "📸 Chụp mạch";
  Object.assign(btn.style, {
    position: "fixed",
    right: "16px",
    bottom: "16px",
    zIndex: 2147483647,
    padding: "10px 14px",
    background: "#0b8a4a",
    color: "#fff",
    border: "0",
    borderRadius: "8px",
    fontFamily: "Arial, sans-serif",
    fontSize: "13px",
    fontWeight: "bold",
    cursor: "pointer",
    boxShadow: "0 2px 8px rgba(0,0,0,.3)",
  });
  btn.title = "Chụp vùng mạch (phím tắt Ctrl+Shift+S)";
  btn.addEventListener("click", capture);
  document.documentElement.appendChild(btn);

  // Capture triggered by the keyboard command (background relays it here)
  chrome.runtime.onMessage.addListener((m) => {
    if (m && m.type === "doCapture") capture();
  });
})();
