// What people do on the page and how far they get in the game, for Umami (the script in index.html).
// Without it (blocked, or not on devchew.github.io) nothing is sent and everything else works the same.
window.stats = (() => {
  "use strict";

  function track(name, data) {
    try { window.umami?.track(name, data)?.catch?.(() => {}); } catch { /* never in the way of the game */ }
  }

  // ---- The page: links, and the sections somebody scrolled to ----

  // Not Umami's own data-umami-event: that one holds a link back until its server answers.
  document.addEventListener("click", (e) => {
    const link = e.target.closest("a[data-link]");
    if (link) track("link", { to: link.dataset.link });
  });

  const seen = new IntersectionObserver((entries) => {
    for (const { isIntersecting, target } of entries) {
      if (!isIntersecting) continue;
      seen.unobserve(target);
      track("section", { name: target.dataset.section });
    }
  }, { rootMargin: "0px 0px -40% 0px" });
  for (const section of document.querySelectorAll("[data-section]")) seen.observe(section);

  // ---- The game: the time played, and the progress in its save ----

  const SAVE_FILE = "/chgame/saves/DiamondMine.sav";
  // The newest record in the save file: magic "DMIN", u8 version, u8 flag, u16 seq, then SaveData, which starts with
  // GameState (Game.h). Another SAVE_VERSION (SaveGame.cpp) is not read: check the offsets, then change it here too.
  const SAVE_VERSION = 5;
  const CONTRACTS_DONE = 8 + 34, MAP_HEIGHT = 8 + 36, FLAGS = 8 + 37;
  const FLAG_SHOP = 1, FLAG_WON = 2;
  const NEW_GAME = { shop: false, won: false, contracts: 0, rows: 6 };

  function readProgress(FS) {
    let file;
    try { file = FS.readFile(SAVE_FILE); } catch { return null; } // not saved yet
    const view = new DataView(file.buffer, file.byteOffset, file.byteLength);
    let newest = -1, seq = 0;
    for (let at = 0; at + 256 <= file.length; at += 4) {
      if (view.getUint32(at, false) !== 0x444d494e || file[at + 4] !== SAVE_VERSION) continue;
      const its = view.getUint16(at + 6, true);
      if (newest < 0 || ((its - seq) << 16) > 0) { newest = at; seq = its; } // seq wraps around
    }
    if (newest < 0) return null;
    const flags = file[newest + FLAGS];
    return {
      shop: !!(flags & FLAG_SHOP),
      won: !!(flags & FLAG_WON),
      contracts: file[newest + CONTRACTS_DONE],
      rows: file[newest + MAP_HEIGHT],
    };
  }

  const MINUTES = [1, 5, 10, 20, 30, 60, 120];
  const TICK = 5; // seconds

  // Once the game runs. playing(): whether it is on and on the screen right now. Only the story has progress to report.
  function watch(FS, playing, story) {
    const saved = story ? readProgress(FS) : null;
    let last = saved || NEW_GAME, seconds = 0, next = 0;
    setInterval(() => {
      if (!playing()) return;
      seconds += TICK;
      const minutes = Math.round(seconds / 60);
      if (seconds >= MINUTES[next] * 60) track("game-time", { minutes: MINUTES[next++] });

      const now = story ? readProgress(FS) : null;
      if (!now) return;
      // Less than before is a new game: only what goes up counts. The minutes are of this visit.
      if (now.shop && !last.shop) track("game-shop-open", { minutes });
      for (let n = last.contracts + 1; n <= now.contracts; n++) track("game-contract-done", { contract: n, minutes });
      if (now.rows > last.rows) track("game-land", { rows: now.rows, minutes });
      if (now.won && !last.won) track("game-won", { minutes });
      last = now;
    }, TICK * 1000);
    return !!saved;
  }

  return { track, watch };
})();
