browser.commands.onCommand.addListener(async (command) => {
  let message;

  if (command.startsWith("color-")) {
    const colorIndex = Number(command.slice("color-".length)) - 1;

    if (!Number.isInteger(colorIndex) || colorIndex < 0 || colorIndex > 7) {
      return;
    }

    message = { action: "highlight", colorIndex };
  } else if (command === "clear-highlights") {
    message = { action: "clear" };
  } else {
    return;
  }

  const [tab] = await browser.tabs.query({
    active: true,
    currentWindow: true
  });

  if (!tab?.id) return;

  try {
    await browser.tabs.sendMessage(tab.id, message);
  } catch {
    // Alcune pagine interne di Firefox non accettano script dell’estensione.
  }
});

