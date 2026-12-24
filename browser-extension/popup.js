async function sendToPage(message) {
  const status = document.getElementById("status");
  const [tab] = await browser.tabs.query({
    active: true,
    currentWindow: true
  });

  if (!tab?.id) {
    status.textContent = "Nessuna scheda attiva.";
    return;
  }

  try {
    const result = await browser.tabs.sendMessage(tab.id, message);
    status.textContent = result?.ok
      ? "Fatto."
      : (result?.error || "Operazione non riuscita.");
  } catch {
    status.textContent = "Questa pagina non supporta l’estensione.";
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
