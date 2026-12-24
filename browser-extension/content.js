(() => {
  const PALETTE = [
    { bg: "rgba(255, 243, 163, 0.55)", border: "#c9a227" },
    { bg: "rgba(200, 247, 197, 0.55)", border: "#2f9e44" },
    { bg: "rgba(197, 239, 247, 0.55)", border: "#0c8599" },
    { bg: "rgba(255, 217, 160, 0.55)", border: "#e8590c" },
    { bg: "rgba(255, 201, 222, 0.55)", border: "#d6336c" },
    { bg: "rgba(220, 208, 255, 0.55)", border: "#6741d9" },
    { bg: "rgba(255, 179, 179, 0.55)", border: "#c92a2a" },
    { bg: "rgba(201, 220, 255, 0.55)", border: "#1c7ed6" }
  ];

  function highlightSelection(idx) {
    const sel = window.getSelection();
    if (!sel || sel.rangeCount === 0 || sel.isCollapsed) return;
    const range = sel.getRangeAt(0);
    const mark = document.createElement("mark");
    mark.className = "gh-mark";
    mark.style.backgroundColor = PALETTE[idx].bg;
    mark.style.outline = `2px solid ${PALETTE[idx].border}`;
    mark.style.borderRadius = "4px";
    mark.style.padding = "0 2px";
    try {
      range.surroundContents(mark);
    } catch {
      const frag = range.extractContents();
      mark.appendChild(frag);
      range.insertNode(mark);
    }
    sel.removeAllRanges();
  }

  function clearMarks(deleteText) {
    document.querySelectorAll("mark.gh-mark").forEach((m) => {
      if (deleteText) {
        m.remove();
      } else {
        const parent = m.parentNode;
        while (m.firstChild) parent.insertBefore(m.firstChild, m);
        parent.removeChild(m);
      }
    });
  }

  window.addEventListener("keydown", (e) => {
    if (e.ctrlKey && e.altKey && e.key >= "1" && e.key <= "8") {
      e.preventDefault();
      highlightSelection(parseInt(e.key, 10) - 1);
      return;
    }
    if (e.ctrlKey && e.altKey && e.key === "0") {
      e.preventDefault();
      clearMarks(false);
      return;
    }
    if (e.shiftKey && e.key === "Backspace") {
      if (document.querySelector("mark.gh-mark")) {
        e.preventDefault();
        clearMarks(true);
      }
    }
  }, true);
})();
