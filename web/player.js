// The game on the landing page: starts the CHGame web emulator, feeds it the keyboard and the
// on-screen buttons, and opens it over the whole window on phones.
(() => {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const player = $("player"), stage = $("stage"), message = $("message");
  const challenges = document.documentElement.dataset.game === "challenges";
  // The saves are kept under these names: don't change them, or players lose theirs.
  const ROM_PATH = challenges ? "/roms/DiamondMineChallenges.bin" : "/roms/DiamondMine.bin";

  let state = "idle"; // idle > loading > running; failed
  let paused = false;

  const store = {
    get(k) { try { return localStorage.getItem(k); } catch { return null; } },
    set(k, v) { try { localStorage.setItem(k, v); } catch { /* private mode */ } },
  };
  let soundOn = store.get("diamondmine_sound") !== "0";

  // ---- Emulator ----

  // The emulator draws as many pixels as the canvas is wide on the page, which blurs the game at odd sizes
  // and moves its status bar. Tell it always the same: 4 times the console's screen. CSS does the rest.
  $("canvas").getBoundingClientRect = () => new DOMRect(0, 0, 512, 536);

  // It also puts its own name in the page's title.
  const title = document.title;
  new MutationObserver(() => { if (document.title !== title) document.title = title; })
    .observe(document.querySelector("title"), { childList: true });

  function say(text) {
    message.textContent = text;
    message.hidden = !text;
  }

  function fail(text, reason) {
    stats.track("game-error", { reason });
    state = "failed";
    say(text);
    $("start").hidden = false;
    $("start").firstElementChild.textContent = "Try again";
  }

  async function load() {
    if (state === "loading" || state === "running") return;
    // A half-started emulator cannot be started twice in one page.
    if (window.Module) { location.reload(); return; }
    state = "loading";
    const asked = performance.now();
    $("start").hidden = true;
    say("Loading the game...");

    let rom;
    try {
      const response = await fetch(challenges ? player.dataset.romChallenges : player.dataset.romStory);
      if (!response.ok) throw new Error(response.status);
      rom = new Uint8Array(await response.arrayBuffer());
    } catch {
      fail("Could not load the game. Check your connection.", "rom");
      return;
    }

    const version = "?v=" + player.dataset.emulator;
    window.Module = {
      canvas: $("canvas"),
      locateFile: (file) => file + version,
      onAbort: () => fail("The emulator stopped working.", "abort"),
      postRun: [() => {
        const { FS } = Module;
        FS.syncfs(true, () => { // the saves, from the browser's storage
          Module.ccall("chg_web_set_board", "number", ["string"], ["rev1"]);
          try { FS.mkdir("/roms"); } catch { /* exists */ }
          FS.writeFile(ROM_PATH, rom);
          if (!Module.ccall("chg_web_load", "number", ["string"], [ROM_PATH])) {
            fail("The emulator could not start the game.", "start");
            return;
          }
          state = "running";
          say("");
          $("poster").pause();
          $("poster").hidden = true;
          player.classList.add("started");
          const saved = stats.watch(FS, () => state === "running" && !paused && !document.hidden, !challenges);
          stats.track("game-ready", { seconds: Math.round((performance.now() - asked) / 100) / 10, saved, game: challenges ? "challenges" : "story" });
          update();
        });
      }],
    };
    const script = document.createElement("script");
    script.src = "CHGame_Emulator.js" + version;
    script.onerror = () => {
      delete window.Module;
      script.remove();
      fail("Could not load the emulator. Check your connection.", "emulator");
    };
    document.body.append(script);
  }

  // Browsers only let sound start from a tap, a click or a key press, so this runs on each of them.
  function updateAudio() {
    const audio = window.Module?.SDL3?.audioContext;
    if (!audio) return;
    const want = soundOn && !paused && !document.hidden;
    if (want && audio.state !== "running") audio.resume().catch(() => {});
    if (!want && audio.state === "running") audio.suspend().catch(() => {});
  }
  for (const type of ["pointerup", "touchend", "click", "keydown"]) window.addEventListener(type, updateAudio, true);
  document.addEventListener("visibilitychange", () => { releaseAll(); updateAudio(); });

  function setPaused(value) {
    if (state === "running" && paused !== value) {
      paused = value;
      if (value) Module.pauseMainLoop(); else Module.resumeMainLoop();
    }
    updateAudio();
  }

  // ---- Keys for the emulator ----

  const KEYS = {
    up: ["ArrowUp", "ArrowUp", 38], down: ["ArrowDown", "ArrowDown", 40],
    left: ["ArrowLeft", "ArrowLeft", 37], right: ["ArrowRight", "ArrowRight", 39],
    a: ["x", "KeyX", 88], b: ["z", "KeyZ", 90],
    start: ["Enter", "Enter", 13], select: ["Backspace", "Backspace", 8],
    reset: ["F2", "F2", 113],
  };
  const MIN_PRESS = 80; // ms: the game reads its buttons 30 times a second, a quicker tap could slip through
  const pressed = new Map(); // name -> { since, timer }

  function send(type, name) {
    const [key, code, keyCode] = KEYS[name];
    const event = new KeyboardEvent(type, { key, code, keyCode, which: keyCode, cancelable: true });
    event.fromPad = true;
    window.dispatchEvent(event);
  }

  function press(name) {
    const down = pressed.get(name);
    if (down) {
      if (!down.timer) return;
      clearTimeout(down.timer); // tapped again before the last tap was let go
      send("keyup", name);
    }
    pressed.set(name, { since: performance.now(), timer: 0 });
    send("keydown", name);
  }

  function release(name, now) {
    const down = pressed.get(name);
    if (!down || (down.timer && !now)) return;
    const letGo = () => { pressed.delete(name); send("keyup", name); };
    const left = down.since + MIN_PRESS - performance.now();
    clearTimeout(down.timer);
    if (now || left <= 0) letGo(); else down.timer = setTimeout(letGo, left);
  }

  // The emulator listens on the window and swallows the arrows and Space. Let it have the keyboard only
  // while the game is in use, so the page still scrolls, and only the keys that make sense here.
  const PASS = new Set(["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "KeyW", "KeyA", "KeyS", "KeyD", "KeyX", "KeyZ",
    "Space", "Enter", "ShiftRight", "Backspace", "KeyP", "Tab", "F2", "F10", "Equal", "Minus", "NumpadAdd", "NumpadSubtract"]);
  const heldKeys = new Map(); // code -> key, as the emulator saw them

  const isFull = () => player.classList.contains("full");
  const menuOpen = () => player.classList.contains("menu-open");
  function active() {
    if (state !== "running" || paused) return false;
    return stage.contains(document.activeElement) || (isFull() && !player.contains(document.activeElement));
  }

  window.addEventListener("keydown", (e) => {
    if (e.fromPad) return;
    if (e.code === "Escape") {
      if (menuOpen()) setMenu(false);
      else if (isFull()) leave();
      else if (stage.contains(document.activeElement)) document.activeElement.blur();
    } else if (active() && PASS.has(e.code) && !e.ctrlKey && !e.metaKey && !e.altKey) {
      heldKeys.set(e.code, e.key);
      return;
    }
    e.stopImmediatePropagation();
  }, true);
  window.addEventListener("keyup", (e) => {
    if (!e.fromPad && !heldKeys.delete(e.code)) e.stopImmediatePropagation();
  }, true);
  window.addEventListener("keypress", (e) => { if (!active()) e.stopImmediatePropagation(); }, true);

  function releaseAll() {
    fingers.clear();
    drawPad();
    for (const name of [...pressed.keys()]) release(name, true);
    for (const [code, key] of heldKeys) {
      const event = new KeyboardEvent("keyup", { key, code });
      event.fromPad = true;
      window.dispatchEvent(event);
    }
    heldKeys.clear();
  }

  // ---- On-screen buttons ----

  const pad = $("pad"), dpad = $("dpad");
  const fingers = new Map(); // pointerId -> { zone, name }

  function drawPad() {
    const names = new Set([...fingers.values()].map((f) => f.name));
    for (const el of pad.querySelectorAll("[data-key], [data-dir]")) {
      el.classList.toggle("on", names.has(el.dataset.key || el.dataset.dir));
    }
  }

  function direction(e, last) {
    const box = dpad.getBoundingClientRect();
    const x = (e.clientX - box.left) / box.width - .5, y = (e.clientY - box.top) / box.height - .5;
    if (Math.hypot(x, y) < .1) return last; // the middle: keep going the same way
    // A little stickiness, so a thumb near a diagonal does not flicker between two directions.
    const bias = last === "left" || last === "right" ? 1.25 : last ? .8 : 1;
    if (Math.abs(x) * bias > Math.abs(y)) return x < 0 ? "left" : "right";
    return y < 0 ? "up" : "down";
  }

  function point(id, zone, name) {
    const before = fingers.get(id)?.name;
    if (zone) fingers.set(id, { zone, name }); else fingers.delete(id);
    if (before === name) return;
    if (before && ![...fingers.values()].some((f) => f.name === before)) release(before);
    if (name) press(name);
    drawPad();
  }

  pad.addEventListener("pointerdown", (e) => {
    const key = e.target.closest("[data-key]");
    const zone = key || e.target.closest("#dpad");
    if (!zone) return;
    e.preventDefault();
    try { zone.setPointerCapture(e.pointerId); } catch { /* already gone */ }
    point(e.pointerId, zone, key ? key.dataset.key : direction(e, null));
  });
  pad.addEventListener("pointermove", (e) => {
    const finger = fingers.get(e.pointerId);
    if (finger?.zone === dpad) point(e.pointerId, dpad, direction(e, finger.name));
  });
  for (const type of ["pointerup", "pointercancel", "lostpointercapture"]) {
    pad.addEventListener(type, (e) => { if (fingers.has(e.pointerId)) point(e.pointerId, null, undefined); });
  }
  // No focus, no double-tap zoom, no long-press menu
  pad.addEventListener("mousedown", (e) => e.preventDefault());
  pad.addEventListener("touchstart", (e) => { if (e.target.closest("[data-key], #dpad")) e.preventDefault(); }, { passive: false });
  player.addEventListener("contextmenu", (e) => e.preventDefault());
  window.addEventListener("blur", releaseAll);

  // ---- The page around it ----

  function update() {
    $("resume").hidden = isFull() || active() || state !== "running";
    $("sound").textContent = "Sound: " + (soundOn ? "on" : "off");
    $("sound").setAttribute("aria-pressed", soundOn);
    $("fullscreen").textContent = document.fullscreenElement ? "Exit full screen" : "Full screen";
  }

  function setMenu(open) {
    releaseAll();
    player.classList.toggle("menu-open", open);
    $("menu").setAttribute("aria-expanded", open);
    $("back").inert = pad.inert = open;
    setPaused(open);
    if (open) $("menu-close").focus(); else stage.focus({ preventScroll: true });
    askReset(false);
  }

  function showFull(full, touch) {
    releaseAll();
    player.classList.toggle("full", full);
    player.classList.toggle("touch", full && touch);
    document.documentElement.classList.toggle("playing", full);
    for (const el of document.querySelectorAll("[data-page]")) el.inert = full;
    update();
  }

  function enter(touch) {
    if (isFull()) return;
    history.pushState({ playing: true }, "");
    showFull(true, touch);
    setPaused(false);
    stage.focus({ preventScroll: true });
  }

  // Back to the page. The browser's own back button does the same, through popstate.
  function leave() {
    if (history.state?.playing) history.back(); else left();
  }
  function left() {
    if (!isFull()) return;
    const touch = player.classList.contains("touch");
    if (menuOpen()) setMenu(false);
    if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
    showFull(false);
    if (touch && state !== "failed") { // on a computer the game goes on, in its place on the page
      setPaused(true);
      $("start").firstElementChild.textContent = "Continue";
      $("start").hidden = false;
    }
    stage.blur();
    update();
  }
  window.addEventListener("popstate", left);
  if (history.state?.playing) history.replaceState(null, ""); // reloaded while playing

  function play(e) {
    const touch = e.pointerType === "touch" || matchMedia("(pointer: coarse)").matches;
    const resuming = paused;
    if (touch) enter(true);
    if (resuming) stats.track("game-continue");
    else if (state === "idle") {
      stats.track("game-start", { controls: touch ? "touch" : "keyboard", button: this.id === "start" ? "screen" : "header" });
    } else if (state === "failed") stats.track("game-retry");
    if (state === "running") {
      $("start").hidden = true;
      setPaused(false);
    } else {
      load();
    }
    stage.focus({ preventScroll: true });
    if (!touch) stage.scrollIntoView({ block: "nearest" });
    update();
  }
  for (const button of document.querySelectorAll("[data-play]")) button.addEventListener("click", play);

  $("back").addEventListener("click", leave);
  $("menu").addEventListener("click", () => setMenu(true));
  $("menu-close").addEventListener("click", () => setMenu(false));

  $("sound").addEventListener("click", () => {
    soundOn = !soundOn;
    store.set("diamondmine_sound", soundOn ? "1" : "0");
    updateAudio();
    update();
    stats.track("game-sound", { on: soundOn });
  });

  let resetTimer = 0;
  function askReset(asking) {
    clearTimeout(resetTimer);
    resetTimer = asking ? setTimeout(askReset, 4000, false) : 0;
    $("reset").textContent = asking ? "Sure? Reset" : "Reset";
  }
  $("reset").addEventListener("click", () => {
    if (!resetTimer) { askReset(true); return; }
    askReset(false);
    stats.track("game-reset");
    if (menuOpen()) setMenu(false);
    press("reset");
    release("reset");
    stage.focus({ preventScroll: true });
  });

  // iPhones have no full screen for pages: the button only shows where it works.
  $("fullscreen").hidden = !document.fullscreenEnabled;
  $("fullscreen").addEventListener("click", () => {
    if (document.fullscreenElement) { document.exitFullscreen(); return; }
    stats.track("game-fullscreen");
    enter(false); // does nothing when a phone already plays over the whole window
    player.requestFullscreen().then(() => { if (menuOpen()) setMenu(false); }).catch(() => {});
  });
  document.addEventListener("fullscreenchange", () => {
    if (!document.fullscreenElement && isFull() && !player.classList.contains("touch")) leave();
    update();
  });

  stage.addEventListener("pointerdown", (e) => {
    if (state !== "running" || e.target.closest("button")) return;
    if (e.pointerType === "touch" && !isFull()) enter(true);
    setTimeout(() => stage.focus({ preventScroll: true }));
  });
  stage.addEventListener("focusin", update);
  stage.addEventListener("focusout", () => { releaseAll(); setTimeout(update); });
  update();
})();
