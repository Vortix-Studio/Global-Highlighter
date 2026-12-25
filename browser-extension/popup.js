async function sendToPage(message) {
  const status = document.getElementById("status");
  const [tab] = await browser.tabs.query({
    active: true,
    currentWindow: true
  });

  if (!tab?.id) {
    status.textContent = "No active tab.";
    return;
  }

  try {
    const result = await browser.tabs.sendMessage(tab.id, message);
    status.textContent = result?.ok
      ? "Done."
      : (result?.error || "Operation failed.");
  } catch {
    status.textContent = "This page does not support the extension.";
  }
}

document.querySelectorAll("[data-color]").forEach((button) => {
  button.addEventListener("click", () => {
    sendToPage({
      action: "highlight",
      colorIndex: Number(button.dataset.color)
    });
  });
});

document.getElementById("clear").addEventListener("click", () => {
  sendToPage({ action: "clear" });
});

document.getElementById("delete").addEventListener("click", () => {
  sendToPage({ action: "delete-selection" });
});

document.getElementById("options").addEventListener("click", () => {
  browser.runtime.openOptionsPage();
});

(async () => {
  let t = localStorage.getItem("theme") || "light";
  if (typeof browser !== "undefined" && browser.storage?.local) {
    const res = await browser.storage.local.get({ theme: t });
    t = res.theme || t;
  }
  document.body.classList.toggle("dark", t === "dark");
})();
