const $ = (id) => document.getElementById(id);

chrome.storage.local.get(["urls", "delay", "prefix"], (s) => {
  if (s.urls) $("urls").value = s.urls;
  if (s.delay) $("delay").value = s.delay;
  if (s.prefix) $("prefix").value = s.prefix;
});

function save() {
  chrome.storage.local.set({
    urls: $("urls").value,
    delay: +$("delay").value,
    prefix: $("prefix").value,
  });
}

function status(t) {
  $("status").textContent = t;
}

$("capture").onclick = () => {
  save();
  status("Đang chụp...");
  chrome.runtime.sendMessage({ type: "captureCurrent", prefix: $("prefix").value });
};

$("run").onclick = () => {
  save();
  const urls = $("urls").value.split("\n").map((s) => s.trim()).filter(Boolean);
  if (!urls.length) return status("Chưa có URL nào.");
  status(`Đang chạy ${urls.length} design...`);
  chrome.runtime.sendMessage({
    type: "runLoop",
    urls,
    delay: +$("delay").value,
    prefix: $("prefix").value,
  });
};

chrome.runtime.onMessage.addListener((m) => {
  if (m.type === "progress") status(`Đã chụp ${m.i}/${m.total}`);
  else if (m.type === "done") status(`Xong ${m.total} ảnh — xem thư mục Downloads.`);
  else if (m.type === "status") status(m.text);
});
