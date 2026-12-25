(() => {
  const DEFAULTS = {
    hkMod: "Ctrl+Alt",
    clearOnly: "Ctrl+Alt+0",
    clearDel: "Shift+Backspace",
    theme: "light"
  };

  const api = typeof browser !== "undefined" ? browser : (typeof chrome !== "undefined" ? chrome : null);
  const elHk = document.getElementById("hk-mod");
  const elClearOnly = document.getElementById("clear-only");
  const elClearDel = document.getElementById("clear-del");
  const elTheme = document.getElementById("theme");
  const elStatus = document.getElementById("status");

  function applyTheme(t) {
    document.body.classList.toggle("dark", t === "dark");
  }

  function formatMods(e) {
    const parts = [];
    if (e.ctrlKey) parts.push("Ctrl");
    if (e.altKey) parts.push("Alt");
    if (e.shiftKey) parts.push("Shift");
    if (e.metaKey) parts.push("Super");
    return parts.join("+");
  }

  function attachCapture(input, modOnly) {
    input.addEventListener("keydown", (e) => {
      e.preventDefault();
      e.stopPropagation();
      const mods = formatMods(e);
      if (modOnly) {
        if (mods) input.value = mods;
        return;
      }
      if (["Control", "Alt", "Shift", "Meta"].includes(e.key)) return;
      const keyName = e.key.length === 1 ? e.key.toUpperCase() : e.key;
      input.value = mods ? `${mods}+${keyName}` : keyName;
    });
  }

  attachCapture(elHk, true);
  attachCapture(elClearOnly, false);
  attachCapture(elClearDel, false);

  function loadSettings() {
    if (api && api.storage && api.storage.local) {
      api.storage.local.get(DEFAULTS, (res) => {
        elHk.value = res.hkMod || DEFAULTS.hkMod;
        elClearOnly.value = res.clearOnly || DEFAULTS.clearOnly;
        elClearDel.value = res.clearDel || DEFAULTS.clearDel;
        elTheme.value = res.theme || DEFAULTS.theme;
        applyTheme(elTheme.value);
      });
    } else {
      elHk.value = localStorage.getItem("hkMod") || DEFAULTS.hkMod;
      elClearOnly.value = localStorage.getItem("clearOnly") || DEFAULTS.clearOnly;
      elClearDel.value = localStorage.getItem("clearDel") || DEFAULTS.clearDel;
      elTheme.value = localStorage.getItem("theme") || DEFAULTS.theme;
      applyTheme(elTheme.value);
    }
  }

  function saveSettings() {
    const data = {
      hkMod: elHk.value || DEFAULTS.hkMod,
      clearOnly: elClearOnly.value || DEFAULTS.clearOnly,
      clearDel: elClearDel.value || DEFAULTS.clearDel,
      theme: elTheme.value || DEFAULTS.theme
    };
    applyTheme(data.theme);
    if (api && api.storage && api.storage.local) {
      api.storage.local.set(data, () => {
        elStatus.textContent = "Saved!";
        setTimeout(() => (elStatus.textContent = ""), 2000);
      });
    } else {
      localStorage.setItem("hkMod", data.hkMod);
      localStorage.setItem("clearOnly", data.clearOnly);
      localStorage.setItem("clearDel", data.clearDel);
      localStorage.setItem("theme", data.theme);
      elStatus.textContent = "Saved!";
      setTimeout(() => (elStatus.textContent = ""), 2000);
    }
  }

  elTheme.addEventListener("change", () => applyTheme(elTheme.value));
  document.getElementById("save").addEventListener("click", saveSettings);
  document.getElementById("reset").addEventListener("click", () => {
    elHk.value = DEFAULTS.hkMod;
    elClearOnly.value = DEFAULTS.clearOnly;
    elClearDel.value = DEFAULTS.clearDel;
    elTheme.value = DEFAULTS.theme;
    saveSettings();
  });

  loadSettings();
})();
