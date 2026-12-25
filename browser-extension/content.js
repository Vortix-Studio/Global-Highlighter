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

  function asElement(node) {
    if (!node) return null;
    return node.nodeType === Node.ELEMENT_NODE ? node : node.parentElement;
  }

  function getEditableRoot(node) {
    const element = asElement(node);
    if (!element) return null;

    const root = element.closest(
      '[contenteditable]:not([contenteditable="false"])'
    );

    return root?.isContentEditable ? root : null;
  }

  function getSelectedEditor() {
    const selection = window.getSelection();

    if (!selection || selection.rangeCount === 0 || selection.isCollapsed) {
      return null;
    }

    const range = selection.getRangeAt(0);
    const startEditor = getEditableRoot(range.startContainer);
    const endEditor = getEditableRoot(range.endContainer);

    if (!startEditor || startEditor !== endEditor) return null;

    return { editor: startEditor, selection, range };
  }

  function highlightSelection(colorIndex) {
    const selected = getSelectedEditor();
    if (!selected) return false;

    const mark = document.createElement("mark");
    mark.className = "gh-mark";
    mark.style.backgroundColor = PALETTE[colorIndex].bg;
    mark.style.outline = `2px solid ${PALETTE[colorIndex].border}`;
    mark.style.borderRadius = "4px";
    mark.style.padding = "0 2px";

    try {
      selected.range.surroundContents(mark);
    } catch {
      try {
        const fragment = selected.range.extractContents();
        mark.appendChild(fragment);
        selected.range.insertNode(mark);
      } catch {
        return false;
      }
    }

    selected.selection.removeAllRanges();
    return true;
  }

  function clearHighlights() {
    const selected = getSelectedEditor();

    // If there is a selection inside the editor, clear that one.
    // Otherwise use the active editor, if it is contenteditable.
    const editor =
      selected?.editor || getEditableRoot(document.activeElement);

    if (!editor) return false;

    editor.querySelectorAll("mark.gh-mark").forEach((mark) => {
      const parent = mark.parentNode;
      if (!parent) return;

      while (mark.firstChild) {
        parent.insertBefore(mark.firstChild, mark);
      }

      parent.removeChild(mark);
    });

    return true;
  }

  function deleteSelectedText() {
    const selected = getSelectedEditor();
    if (!selected) return false;

    selected.range.deleteContents();
    selected.selection.removeAllRanges();
    return true;
  }

  browser.runtime.onMessage.addListener((message) => {
    if (message?.action === "highlight") {
      return Promise.resolve(
        highlightSelection(message.colorIndex)
          ? { ok: true }
          : { ok: false, error: "Select text in a rich text editor." }
      );
    }

    if (message?.action === "clear") {
      return Promise.resolve(
        clearHighlights()
          ? { ok: true }
          : { ok: false, error: "No active rich text editor found." }
      );
    }

    if (message?.action === "delete-selection") {
      return Promise.resolve(
        deleteSelectedText()
          ? { ok: true }
          : { ok: false, error: "Select text in a rich text editor." }
      );
    }

    return undefined;
  });

  window.addEventListener("keydown", (e) => {
    if (e.shiftKey && e.key === "Backspace") {
      const marks = document.querySelectorAll("mark.gh-mark");
      if (marks.length > 0) {
        e.preventDefault();
        marks[marks.length - 1].remove();
      }
    }
  }, true);
})();
