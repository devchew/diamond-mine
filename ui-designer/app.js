// app.js - the editor: scenes, tools, canvas, properties, layers, code view.
import { Gfx, renderScene, fbToImageData, findSprite } from "./render.js";
import { generate, funcName } from "./codegen.js";
import { openSpriteEditor, isOpen as spriteEditorOpen } from "./sprite-editor.js";

const $ = (id) => document.getElementById(id);
const M = 8; // margin around the screen, in screen pixels, to reach elements that stick out
const CLIP_MARK = "ui-designer/elements";

const state = {
  project: null,
  scenes: [],
  scene: null,
  selection: [],        // ids of the selected elements
  tool: "select",
  color: 1,
  fillShapes: false,    // new rect, round rect, circle and ellipse filled
  zoom: 5,
  boxes: {},
  undo: [],
  redo: [],
  undoTag: null,
  undoTime: 0,
  drag: null,
  hover: null,
  cursor: null,         // screen pixel under the mouse
  pasteCount: 0,
  underlay: null,       // the scene drawn under this one {name, scene}
  bgImage: null,        // HTMLImageElement of scene.background.image
  dirty: false,
};

const TOOL_KEYS = { v: "select", t: "text", p: "pixel", l: "line", r: "rect", o: "roundrect", c: "circle", e: "ellipse", d: "dither" };
const TYPE_NAMES = {
  sprite: "Sprite", text: "Text", rect: "Rectangle", line: "Line", circle: "Circle",
  ellipse: "Ellipse", dither: "Dither", pixels: "Pixels",
};
const BOXED = new Set(["rect", "dither"]); // elements with x, y, w, h

// ------------------------------------------------------------------ API
async function api(method, path, body, raw = false) {
  const opts = { method, headers: {} };
  if (body !== undefined) {
    opts.body = raw ? body : JSON.stringify(body);
    opts.headers["Content-Type"] = raw ? "text/plain" : "application/json";
    opts.keepalive = opts.body.length < 60000; // lets a save finish while the tab closes (browsers cap it at 64 KB)
  }
  const r = await fetch(path, opts);
  const data = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(data.error || `${r.status} ${r.statusText}`);
  return data;
}

async function loadProject() {
  const p = await api("GET", "/api/project");
  p.spriteMap = {};
  for (const s of p.sprites) p.spriteMap[s.name] = s;
  p.paletteRGB = p.palette.map((h) => [0, 2, 4].map((i) => parseInt(h.substr(i, 2), 16)));
  const builtin = p.fonts.find((f) => f.name === null);
  p.builtin = builtin ? builtin.columns : null;
  state.project = p;
  const err = $("errors");
  err.hidden = !p.errors.length;
  err.textContent = p.errors.join("\n");
}

async function loadSceneList() {
  state.scenes = await api("GET", "/api/scenes");
}

function defaultScene(name) {
  const p = state.project;
  return {
    version: 1,
    name,
    funcName: "",
    offset: false,
    clear: null,
    defaultFont: p.fonts.some((f) => f.name === "CHGfx_Tiny3x5") ? "CHGfx_Tiny3x5" : null,
    notes: "",
    background: { image: null, opacity: 0.6, fit: "stretch", scene: null },
    elements: [],
  };
}

function normalize(scene, name) {
  const d = defaultScene(name);
  scene = Object.assign(d, scene, { name });
  scene.background = Object.assign(defaultScene(name).background, scene.background || {});
  scene.elements = scene.elements || [];
  return scene;
}

// ------------------------------------------------------------------ saving
let saveTimer = null;
function scheduleSave() {
  state.dirty = true;
  setStatus("unsaved");
  clearTimeout(saveTimer);
  saveTimer = setTimeout(saveNow, 400);
}

async function saveNow() {
  clearTimeout(saveTimer);
  if (!state.scene || !state.dirty) return;
  const scene = state.scene;
  state.dirty = false;
  setStatus("saving…");
  try {
    await api("PUT", `/api/scenes/${scene.name}`, scene);
    setStatus(`saved to scenes/${scene.name}.json`);
  } catch (e) {
    state.dirty = true;
    setStatus("save failed: " + e.message);
  }
}

function setStatus(s) { $("saveStatus").textContent = s; }

window.addEventListener("beforeunload", (e) => {
  if (state.dirty) { saveNow(); e.preventDefault(); }
});

// ------------------------------------------------------------------ scenes
async function openScene(name) {
  await saveNow();
  const data = await api("GET", `/api/scenes/${name}`);
  state.scene = normalize(data, name);
  state.selection = [];
  state.undo = [];
  state.redo = [];
  state.pasteCount = 0;
  localStorage.setItem("uid.scene", name);
  await loadBackground();
  await loadUnderlay();
  refreshAll();
}

async function createScene(name, scene) {
  await api("PUT", `/api/scenes/${name}`, scene || defaultScene(name));
  await loadSceneList();
  await openScene(name);
}

function askName(message, value = "") {
  const name = prompt(message + "\n(letters, digits, _ and -)", value);
  if (name === null) return null;
  if (!/^[A-Za-z0-9_-]{1,64}$/.test(name)) { alert("Use only letters, digits, _ and -."); return null; }
  if (state.scenes.some((s) => s.name === name)) { alert(`A scene called ${name} exists.`); return null; }
  return name;
}

function renderSceneSelect() {
  const sel = $("sceneSelect");
  sel.innerHTML = "";
  for (const s of state.scenes) sel.add(new Option(s.name, s.name, false, state.scene && s.name === state.scene.name));
}

// ------------------------------------------------------------------ undo
// The background image (a long data: URL) is kept by reference, not copied into the JSON.
function snapshot() {
  const { background, ...rest } = state.scene;
  return { json: JSON.stringify({ ...rest, background: { ...background, image: null } }), image: background.image };
}

function restore(snap) {
  const s = JSON.parse(snap.json);
  const imageChanged = snap.image !== state.scene.background.image;
  const underlayChanged = s.background.scene !== state.scene.background.scene;
  s.background.image = snap.image;
  state.scene = s;
  const ids = new Set(s.elements.map((e) => e.id));
  state.selection = state.selection.filter((id) => ids.has(id));
  if (imageChanged) loadBackground().then(render);
  if (underlayChanged) loadUnderlay().then(render);
}

// Call before a change. Calls with the same tag within a second merge into one step.
function pushUndo(tag = null) {
  const now = Date.now();
  if (tag && tag === state.undoTag && now - state.undoTime < 1000) { state.undoTime = now; return; }
  state.undo.push(snapshot());
  if (state.undo.length > 200) state.undo.shift();
  state.redo = [];
  state.undoTag = tag;
  state.undoTime = now;
}

function undo() {
  if (!state.undo.length) return;
  state.redo.push(snapshot());
  restore(state.undo.pop());
  state.undoTag = null;
  changed({ props: true, scene: true });
}

function redo() {
  if (!state.redo.length) return;
  state.undo.push(snapshot());
  restore(state.redo.pop());
  state.undoTag = null;
  changed({ props: true, scene: true });
}

// After any change to the scene.
function changed({ props = false, scene = false } = {}) {
  render();
  renderLayers();
  if (props) renderProps();
  if (scene) renderSceneProps();
  renderCode();
  scheduleSave();
}

// After a change of the selection only.
function selectionChanged() {
  renderProps();
  renderLayers();
  render();
  updateEditButtons();
}

function refreshAll() {
  renderSceneSelect();
  renderPalette();
  renderSprites();
  renderProps();
  renderLayers();
  renderSceneProps();
  renderCode();
  fitZoom();
  render();
  updateEditButtons();
  setStatus(state.scene ? `scenes/${state.scene.name}.json` : "");
}

// ------------------------------------------------------------------ selection
let idCounter = 0;
const newId = () => "e" + Date.now().toString(36) + (idCounter++).toString(36);
const isSelected = (id) => state.selection.includes(id);
// Selected elements in drawing order.
const selectedEls = () => (state.scene ? state.scene.elements.filter((e) => state.selection.includes(e.id)) : []);
// The selected element when exactly one is selected.
const selectedEl = () => (state.selection.length === 1 ? selectedEls()[0] || null : null);

function select(ids) {
  state.selection = [...new Set(ids)];
  selectionChanged();
}

function toggleSelect(id) {
  select(isSelected(id) ? state.selection.filter((s) => s !== id) : [...state.selection, id]);
}

function selectAll() {
  select(state.scene.elements.filter((e) => !e.hidden && !e.locked).map((e) => e.id));
}

// ------------------------------------------------------------------ elements
function addElements(els, { undo = true } = {}) {
  if (undo) pushUndo();
  for (const el of els) {
    el.id = newId();
    state.scene.elements.push(el);
  }
  state.selection = els.map((e) => e.id);
  changed({ props: true });
  updateEditButtons();
  return els;
}

const addElement = (el, opts) => addElements([el], opts)[0];

function removeSelected() {
  const sel = new Set(state.selection);
  if (!sel.size) return;
  pushUndo();
  state.scene.elements = state.scene.elements.filter((e) => !sel.has(e.id));
  state.selection = [];
  changed({ props: true });
  updateEditButtons();
}

function translate(el, dx, dy) {
  el.x += dx; el.y += dy;
  if (el.type === "line") { el.x2 += dx; el.y2 += dy; }
}

function cloneEls(els) {
  return els.map((el) => {
    const { id, ...rest } = JSON.parse(JSON.stringify(el));
    return rest;
  });
}

function duplicateSelected(dx = 4, dy = 4, opts) {
  const copies = cloneEls(selectedEls());
  if (!copies.length) return [];
  copies.forEach((c) => translate(c, dx, dy));
  return addElements(copies, opts);
}

// Moves the selected elements one step up (delta 1, drawn later) or down (-1), keeping their order.
function moveLayers(delta) {
  const list = state.scene.elements;
  const sel = new Set(state.selection);
  if (!sel.size) return;
  const idx = list.map((e, i) => (sel.has(e.id) ? i : -1)).filter((i) => i >= 0);
  if (delta > 0 ? idx[idx.length - 1] === list.length - 1 : idx[0] === 0) return;
  pushUndo();
  const order = delta > 0 ? idx.reverse() : idx;
  for (const i of order) [list[i], list[i + delta]] = [list[i + delta], list[i]];
  changed();
}

function describe(el) {
  if (el.name) return el.name;
  switch (el.type) {
    case "sprite": return el.sprite + (findSprite(state.project, el.sprite)?.kind !== "single" ? `[${el.frameParam || el.frame || 0}]` : "");
    case "text": return el.param ? `{${el.param}}` : JSON.stringify(el.text);
    case "rect": return `${el.fill ? "filled " : ""}${el.radius ? "round " : ""}${el.w}x${el.h}`;
    case "line": return `${el.x},${el.y} → ${el.x2},${el.y2}`;
    case "circle": return `r ${el.r}${el.fill ? " filled" : ""}`;
    case "ellipse": return `${el.rx}x${el.ry}${el.fill ? " filled" : ""}`;
    case "dither": return `${el.w}x${el.h}`;
    case "pixels": return `${el.points.length} px`;
  }
  return el.type;
}

// ------------------------------------------------------------------ clipboard
// Kept in localStorage too, so it works across scenes and browser tabs.
function clipboardData() {
  try { return JSON.parse(localStorage.getItem("uid.clipboard") || "null"); } catch { return null; }
}

function copySelection() {
  const els = selectedEls();
  if (!els.length) return null;
  const data = { mark: CLIP_MARK, scene: state.scene.name, elements: cloneEls(els) };
  localStorage.setItem("uid.clipboard", JSON.stringify(data));
  state.pasteCount = 0;
  updateEditButtons();
  return data;
}

function cutSelection() {
  const data = copySelection();
  if (data) removeSelected();
  return data;
}

// Pastes over the originals in the same scene (shifted 4 px each time), in place in another scene.
function paste(data = clipboardData()) {
  if (!data || data.mark !== CLIP_MARK || !data.elements?.length || !state.scene) return;
  const shift = data.scene === state.scene.name ? 4 * ++state.pasteCount : 4 * state.pasteCount++;
  const els = data.elements.map((e) => JSON.parse(JSON.stringify(e)));
  els.forEach((e) => translate(e, shift, shift));
  addElements(els);
}

function updateEditButtons() {
  const has = state.selection.length > 0;
  $("btnCut").disabled = !has;
  $("btnCopyEl").disabled = !has;
  $("btnPaste").disabled = !clipboardData();
}

// ------------------------------------------------------------------ backgrounds
async function loadBackground() {
  const src = state.scene?.background.image;
  state.bgImage = null;
  if (!src) return;
  const img = new Image();
  img.src = src;
  await img.decode().catch(() => {});
  state.bgImage = img;
}

async function loadUnderlay() {
  const name = state.scene?.background.scene;
  state.underlay = null;
  if (!name || name === state.scene.name) return;
  try {
    state.underlay = { name, scene: normalize(await api("GET", `/api/scenes/${name}`), name) };
  } catch {
    state.underlay = null;
  }
}

function setBackgroundFromBlob(blob) {
  const reader = new FileReader();
  reader.onload = async () => {
    pushUndo();
    state.scene.background.image = reader.result;
    await loadBackground();
    $("showBackground").checked = true;
    changed({ scene: true });
  };
  reader.readAsDataURL(blob);
}

// ------------------------------------------------------------------ canvas
const canvas = $("screen");
const ctx = canvas.getContext("2d");
const off = document.createElement("canvas");
const offCtx = off.getContext("2d");

function fitZoom() {
  const wrap = $("canvasWrap");
  const W = state.project.screen.w + 2 * M, H = state.project.screen.h + 2 * M;
  const z = Math.floor(Math.min((wrap.clientWidth - 20) / W, (wrap.clientHeight - 20) / H));
  setZoom(Math.max(1, Math.min(10, z || 5)));
}

function setZoom(z) {
  state.zoom = Math.max(1, Math.min(12, z));
  const { w, h } = state.project.screen;
  canvas.width = (w + 2 * M) * state.zoom;
  canvas.height = (h + 2 * M) * state.zoom;
  $("zoomLabel").textContent = state.zoom + "x";
  render();
}

function drawFb(gfx) {
  const { w, h } = state.project.screen, z = state.zoom;
  off.width = w; off.height = h;
  offCtx.putImageData(fbToImageData(gfx, state.project.paletteRGB), 0, 0);
  ctx.drawImage(off, M * z, M * z, w * z, h * z);
}

function render() {
  if (!state.project || !state.scene) return;
  const p = state.project, { w, h } = p.screen, z = state.zoom, sc = state.scene;
  ctx.imageSmoothingEnabled = false;
  ctx.fillStyle = "#121318";
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  // checkerboard = nothing drawn there
  const cs = Math.max(4, z * 4);
  for (let y = 0; y < h * z; y += cs)
    for (let x = 0; x < w * z; x += cs) {
      ctx.fillStyle = ((x + y) / cs) % 2 ? "#2a2b33" : "#24252c";
      ctx.fillRect(M * z + x, M * z + y, Math.min(cs, w * z - x), Math.min(cs, h * z - y));
    }

  const showBg = $("showBackground").checked;
  if (showBg && state.underlay) {
    const g = new Gfx(w, h, p);
    renderScene(g, state.underlay.scene);
    drawFb(g);
  }
  if (showBg && state.bgImage) {
    ctx.globalAlpha = sc.background.opacity;
    if (sc.background.fit === "native") ctx.drawImage(state.bgImage, M * z, M * z, state.bgImage.width * z, state.bgImage.height * z);
    else ctx.drawImage(state.bgImage, M * z, M * z, w * z, h * z);
    ctx.globalAlpha = 1;
  }

  const gfx = new Gfx(w, h, p);
  state.boxes = renderScene(gfx, sc);
  drawFb(gfx);

  // grids
  ctx.lineWidth = 1;
  if ($("showPixelGrid").checked && z >= 5) {
    ctx.strokeStyle = "rgba(255,255,255,0.06)";
    ctx.beginPath();
    for (let x = 0; x <= w; x++) { ctx.moveTo((M + x) * z + 0.5, M * z); ctx.lineTo((M + x) * z + 0.5, (M + h) * z); }
    for (let y = 0; y <= h; y++) { ctx.moveTo(M * z, (M + y) * z + 0.5); ctx.lineTo((M + w) * z, (M + y) * z + 0.5); }
    ctx.stroke();
  }
  if ($("showTileGrid").checked) {
    ctx.strokeStyle = "rgba(255,204,34,0.25)";
    ctx.beginPath();
    for (let x = 0; x <= w; x += 16) { ctx.moveTo((M + x) * z + 0.5, M * z); ctx.lineTo((M + x) * z + 0.5, (M + h) * z); }
    for (let y = 0; y <= h; y += 16) { ctx.moveTo(M * z, (M + y) * z + 0.5); ctx.lineTo((M + w) * z, (M + y) * z + 0.5); }
    ctx.stroke();
  }
  ctx.strokeStyle = "#555a6a";
  ctx.strokeRect(M * z - 0.5, M * z - 0.5, w * z + 1, h * z + 1);

  // outlines
  ctx.setLineDash([]);
  if ($("showSelection").checked) {
    for (const el of sc.elements) {
      const b = state.boxes[el.id];
      if (!b || el.hidden || isSelected(el.id)) continue;
      if (el.id === state.hover || b.missing) {
        ctx.strokeStyle = b.missing ? "#dd4455" : "rgba(102,238,255,0.7)";
        strokeBox(b);
      }
    }
  }
  const sels = selectedEls();
  ctx.strokeStyle = "#ffcc22";
  ctx.setLineDash([4, 3]);
  for (const el of sels) if (state.boxes[el.id]) strokeBox(state.boxes[el.id]);
  ctx.setLineDash([]);
  if (sels.length > 1) {
    const u = unionBox(sels);
    if (u) { ctx.strokeStyle = "rgba(255,204,34,0.35)"; strokeBox({ x: u.x - 1, y: u.y - 1, w: u.w + 2, h: u.h + 2 }); }
  }
  const sel = selectedEl();
  if (sel && state.boxes[sel.id]) {
    if (sel.type === "text") {
      // baseline marker: y of gfx_text
      ctx.strokeStyle = "rgba(255,204,34,0.6)";
      const b = state.boxes[sel.id];
      ctx.beginPath();
      ctx.moveTo((M + b.x) * z - 4, (M + sel.y) * z + 0.5);
      ctx.lineTo((M + b.x + b.w) * z + 4, (M + sel.y) * z + 0.5);
      ctx.stroke();
    }
    for (const hd of handles(sel)) {
      ctx.fillStyle = "#ffcc22";
      ctx.strokeStyle = "#000";
      ctx.fillRect(hd.cx - 4, hd.cy - 4, 8, 8);
      ctx.strokeRect(hd.cx - 4.5, hd.cy - 4.5, 9, 9);
    }
  }

  // marquee
  const d = state.drag;
  if (d && d.kind === "marquee") {
    const r = marqueeRect(d);
    ctx.fillStyle = "rgba(102,238,255,0.08)";
    ctx.strokeStyle = "rgba(102,238,255,0.9)";
    ctx.fillRect((M + r.x) * z, (M + r.y) * z, r.w * z, r.h * z);
    strokeBox(r);
  }

  // the pixel the drawing tools will hit
  if (state.cursor && state.tool !== "select" && !state.drag) {
    ctx.strokeStyle = "rgba(255,255,255,0.8)";
    ctx.strokeRect((M + state.cursor.x) * z + 0.5, (M + state.cursor.y) * z + 0.5, z - 1, z - 1);
  }
}

function strokeBox(b) {
  const z = state.zoom;
  ctx.lineWidth = 1;
  ctx.strokeRect((M + b.x) * z - 0.5, (M + b.y) * z - 0.5, b.w * z + 1, b.h * z + 1);
}

function unionBox(els) {
  let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity;
  for (const el of els) {
    const b = state.boxes[el.id];
    if (!b) continue;
    x0 = Math.min(x0, b.x); y0 = Math.min(y0, b.y);
    x1 = Math.max(x1, b.x + b.w); y1 = Math.max(y1, b.y + b.h);
  }
  return x0 === Infinity ? null : { x: x0, y: y0, w: x1 - x0, h: y1 - y0 };
}

// Resize handles of an element, in canvas pixels.
function handles(el) {
  const z = state.zoom, C = (v) => (M + v) * z;
  if (el.locked) return [];
  if (BOXED.has(el.type))
    return [
      { id: "nw", cx: C(el.x), cy: C(el.y) },
      { id: "ne", cx: C(el.x + el.w), cy: C(el.y) },
      { id: "sw", cx: C(el.x), cy: C(el.y + el.h) },
      { id: "se", cx: C(el.x + el.w), cy: C(el.y + el.h) },
    ];
  if (el.type === "line")
    return [
      { id: "p1", cx: C(el.x + 0.5), cy: C(el.y + 0.5) },
      { id: "p2", cx: C(el.x2 + 0.5), cy: C(el.y2 + 0.5) },
    ];
  if (el.type === "circle") return [{ id: "r", cx: C(el.x + el.r + 0.5), cy: C(el.y + 0.5) }];
  if (el.type === "ellipse")
    return [
      { id: "rx", cx: C(el.x + el.rx + 0.5), cy: C(el.y + 0.5) },
      { id: "ry", cx: C(el.x + 0.5), cy: C(el.y + el.ry + 0.5) },
    ];
  return [];
}

function handleAt(pos) {
  const sel = selectedEl();
  if (!sel) return null;
  return handles(sel).find((h) => Math.abs(h.cx - pos.cx) <= 6 && Math.abs(h.cy - pos.cy) <= 6) || null;
}

function eventPos(e) {
  const r = canvas.getBoundingClientRect();
  const cx = (e.clientX - r.left) * (canvas.width / r.width);
  const cy = (e.clientY - r.top) * (canvas.height / r.height);
  return { cx, cy, x: Math.floor(cx / state.zoom) - M, y: Math.floor(cy / state.zoom) - M };
}

function hitTest(x, y) {
  const els = state.scene.elements;
  for (let i = els.length - 1; i >= 0; i--) {
    const el = els[i], b = state.boxes[el.id];
    if (!b || el.hidden || el.locked) continue;
    if (el.type === "pixels" && !el.points.some(([px, py]) => Math.abs(el.x + px - x) <= 1 && Math.abs(el.y + py - y) <= 1)) continue;
    if (x >= b.x && y >= b.y && x < b.x + b.w && y < b.y + b.h) return el;
  }
  return null;
}

function marqueeRect(d) {
  const x0 = Math.min(d.start.x, d.cur.x), y0 = Math.min(d.start.y, d.cur.y);
  return { x: x0, y: y0, w: Math.abs(d.cur.x - d.start.x) + 1, h: Math.abs(d.cur.y - d.start.y) + 1 };
}

const snapV = (v) => { const s = +$("snap").value; return Math.round(v / s) * s; };

// Every pixel on the line from a to b (to paint without gaps while the mouse moves fast).
function linePoints(a, b) {
  const pts = [];
  let { x: x0, y: y0 } = a;
  const dx = Math.abs(b.x - x0), dy = Math.abs(b.y - y0), sx = x0 < b.x ? 1 : -1, sy = y0 < b.y ? 1 : -1;
  let err = dx - dy;
  for (;;) {
    pts.push([x0, y0]);
    if (x0 === b.x && y0 === b.y) break;
    const e2 = err * 2;
    if (e2 > -dy) { err -= dy; x0 += sx; }
    if (e2 < dx) { err += dx; y0 += sy; }
  }
  return pts;
}

function paintAt(d, pts) {
  const el = d.el;
  for (const [x, y] of pts) {
    const k = `${x - el.x},${y - el.y}`;
    if (d.erase) {
      if (d.keys.delete(k)) el.points = el.points.filter(([px, py]) => px !== x - el.x || py !== y - el.y);
    } else if (!d.keys.has(k)) {
      d.keys.add(k);
      el.points.push([x - el.x, y - el.y]);
    }
  }
}

canvas.addEventListener("contextmenu", (e) => e.preventDefault());

canvas.addEventListener("mousedown", (e) => {
  if (!state.scene || (e.button !== 0 && !(e.button === 2 && state.tool === "pixel"))) return;
  const pos = eventPos(e);
  const tool = state.tool;
  const sx = snapV(pos.x), sy = snapV(pos.y);
  const additive = e.shiftKey || e.ctrlKey || e.metaKey;

  if (tool === "select") {
    const hd = additive ? null : handleAt(pos);
    if (hd) {
      const sel = selectedEl();
      pushUndo();
      state.drag = { kind: "handle", handle: hd.id, el: sel, orig: { ...sel }, start: pos };
      return;
    }
    const hit = hitTest(pos.x, pos.y);
    if (!hit) {
      // drag on empty space: a selection rectangle
      state.drag = { kind: "marquee", start: pos, cur: pos, base: additive ? [...state.selection] : [] };
      if (!additive) state.selection = [];
      selectionChanged();
      return;
    }
    if (additive) { toggleSelect(hit.id); return; }
    if (!isSelected(hit.id)) state.selection = [hit.id];
    pushUndo();
    if (e.altKey) { // Alt+drag: drag copies
      state.undo.pop();
      duplicateSelected(0, 0);
    }
    const els = selectedEls();
    state.drag = {
      kind: "move", start: pos, moved: false, els,
      orig: new Map(els.map((el) => [el.id, { x: el.x, y: el.y, x2: el.x2, y2: el.y2 }])),
      anchor: { x: els[0].x, y: els[0].y },
    };
    selectionChanged();
    return;
  }
  if (tool === "text") {
    const font = state.project.fonts.find((f) => f.name === state.scene.defaultFont) || null;
    const base = new Gfx(1, 1, state.project).fontBaseline(font);
    addElement({ type: "text", text: "Text", font: state.scene.defaultFont, color: state.color, scale: 1, align: "left", x: sx, y: sy + base, param: "" });
    setTool("select");
    setTimeout(() => document.querySelector("#props textarea")?.select(), 0);
    return;
  }
  if (tool === "pixel") {
    // Paint into the selected pixels element of this colour, or start a new one. Right button erases.
    const erase = e.button === 2;
    let el = selectedEl();
    if (!el || el.type !== "pixels" || (!erase && el.color !== state.color)) {
      if (erase) return;
      el = addElement({ type: "pixels", x: pos.x, y: pos.y, color: state.color, points: [] });
    } else pushUndo();
    const d = { kind: "paint", el, erase, last: pos, keys: new Set(el.points.map(([x, y]) => `${x},${y}`)) };
    paintAt(d, [[pos.x, pos.y]]);
    state.drag = d;
    render();
    return;
  }
  const base = { color: state.color, x: sx, y: sy };
  const fill = state.fillShapes;
  let el;
  if (tool === "rect") el = addElement({ type: "rect", ...base, w: 1, h: 1, fill, radius: 0 });
  else if (tool === "roundrect") el = addElement({ type: "rect", ...base, w: 1, h: 1, fill, radius: 3 });
  else if (tool === "dither") el = addElement({ type: "dither", ...base, color: state.color === 1 ? 0 : state.color, w: 1, h: 1, phase: 0 });
  else if (tool === "line") el = addElement({ type: "line", ...base, x2: sx, y2: sy });
  else if (tool === "circle") el = addElement({ type: "circle", ...base, r: 1, fill });
  else if (tool === "ellipse") el = addElement({ type: "ellipse", ...base, rx: 1, ry: 1, fill });
  else return;
  state.drag = { kind: "create", el, start: { ...pos, x: sx, y: sy } };
});

window.addEventListener("mousemove", (e) => {
  if (!state.scene) return;
  const pos = eventPos(e);
  const inside = pos.x >= 0 && pos.y >= 0 && pos.x < state.project.screen.w && pos.y < state.project.screen.h;
  $("cursorPos").textContent = inside || state.drag ? `x ${pos.x}  y ${pos.y}` : "";
  const d = state.drag;
  if (!d) {
    const over = e.target === canvas;
    const cur = over ? { x: pos.x, y: pos.y } : null;
    let repaint = (cur?.x !== state.cursor?.x || cur?.y !== state.cursor?.y) && state.tool !== "select";
    state.cursor = cur;
    if (over && state.tool === "select") {
      const hit = hitTest(pos.x, pos.y);
      canvas.style.cursor = handleAt(pos) ? "nwse-resize" : hit ? "move" : "default";
      const hid = hit ? hit.id : null;
      if (hid !== state.hover) { state.hover = hid; repaint = true; }
    } else canvas.style.cursor = state.tool === "select" ? "default" : "crosshair";
    if (repaint) render();
    return;
  }
  const dx = pos.x - d.start.x, dy = pos.y - d.start.y;
  if (d.kind === "marquee") {
    d.cur = pos;
    const r = marqueeRect(d);
    const inRect = state.scene.elements.filter((el) => {
      const b = state.boxes[el.id];
      return b && !el.hidden && !el.locked && b.x < r.x + r.w && b.x + b.w > r.x && b.y < r.y + r.h && b.y + b.h > r.y;
    }).map((el) => el.id);
    state.selection = [...new Set([...d.base, ...inRect])];
    render();
    return;
  }
  if (d.kind === "paint") {
    paintAt(d, linePoints(d.last, pos));
    d.last = pos;
    render();
    return;
  }
  if (d.kind === "move") {
    if (!d.moved && Math.abs(pos.cx - d.start.cx) < 3 && Math.abs(pos.cy - d.start.cy) < 3) return;
    d.moved = true;
    let mx = dx, my = dy;
    if (e.shiftKey) { if (Math.abs(dx) > Math.abs(dy)) my = 0; else mx = 0; } // Shift: one axis
    // snap the first element; the others keep their distance to it
    mx = snapV(d.anchor.x + mx) - d.anchor.x;
    my = snapV(d.anchor.y + my) - d.anchor.y;
    for (const el of d.els) {
      if (el.locked) continue;
      const o = d.orig.get(el.id);
      el.x = o.x; el.y = o.y;
      if (el.type === "line") { el.x2 = o.x2; el.y2 = o.y2; }
      translate(el, mx, my);
    }
  } else if (d.kind === "handle") {
    const el = d.el, o = d.orig;
    const px = snapV(pos.x), py = snapV(pos.y);
    if (BOXED.has(el.type)) {
      let x0 = o.x, y0 = o.y, x1 = o.x + o.w, y1 = o.y + o.h;
      if (d.handle.includes("w")) x0 = px; else x1 = px;
      if (d.handle.includes("n")) y0 = py; else y1 = py;
      el.x = Math.min(x0, x1); el.y = Math.min(y0, y1);
      el.w = Math.max(1, Math.abs(x1 - x0)); el.h = Math.max(1, Math.abs(y1 - y0));
    } else if (el.type === "line") {
      if (d.handle === "p1") { el.x = px; el.y = py; } else { el.x2 = px; el.y2 = py; }
    } else if (el.type === "circle") {
      el.r = Math.max(0, Math.round(Math.hypot(pos.x - o.x, pos.y - o.y)));
    } else if (el.type === "ellipse") {
      if (d.handle === "rx") el.rx = Math.max(0, Math.abs(pos.x - o.x));
      else el.ry = Math.max(0, Math.abs(pos.y - o.y));
    }
  } else if (d.kind === "create") {
    const el = d.el;
    const px = snapV(pos.x), py = snapV(pos.y);
    if (BOXED.has(el.type)) {
      el.x = Math.min(d.start.x, px); el.y = Math.min(d.start.y, py);
      el.w = Math.max(1, Math.abs(px - d.start.x)); el.h = Math.max(1, Math.abs(py - d.start.y));
      if (e.shiftKey) el.w = el.h = Math.max(el.w, el.h); // Shift: square
    } else if (el.type === "line") {
      el.x2 = px; el.y2 = py;
      if (e.shiftKey) { if (Math.abs(px - el.x) > Math.abs(py - el.y)) el.y2 = el.y; else el.x2 = el.x; }
    } else if (el.type === "circle") {
      el.r = Math.max(1, Math.round(Math.hypot(pos.x - d.start.x, pos.y - d.start.y)));
    } else if (el.type === "ellipse") {
      el.rx = Math.abs(px - d.start.x); el.ry = Math.abs(py - d.start.y);
      if (e.shiftKey) el.rx = el.ry = Math.max(el.rx, el.ry);
    }
  }
  render();
  renderPropsValues();
});

window.addEventListener("mouseup", () => {
  const d = state.drag;
  if (!d) return;
  state.drag = null;
  if (d.kind === "marquee") { selectionChanged(); return; }
  if (d.kind === "move" && !d.moved) {
    state.undo.pop();
    // a plain click on one of several selected elements selects just that one
    const hit = hitTest(d.start.x, d.start.y);
    if (hit && state.selection.length > 1) select([hit.id]);
    return;
  }
  if (d.kind === "paint") {
    const el = d.el;
    if (!el.points.length) {
      state.scene.elements = state.scene.elements.filter((x) => x !== el);
      state.selection = [];
    } else {
      // keep x, y at the top-left pixel
      const mx = Math.min(...el.points.map((p) => p[0])), my = Math.min(...el.points.map((p) => p[1]));
      if (mx || my) {
        el.points = el.points.map(([x, y]) => [x - mx, y - my]);
        el.x += mx; el.y += my;
      }
    }
  }
  if (d.kind === "create") setTool("select");
  state.undoTag = null;
  changed({ props: true });
  updateEditButtons();
});

canvas.addEventListener("mouseleave", () => {
  if (state.cursor) { state.cursor = null; render(); }
});

canvas.addEventListener("dblclick", (e) => {
  const pos = eventPos(e);
  const hit = hitTest(pos.x, pos.y);
  if (hit && hit.type === "text") {
    selectTab("props");
    setTimeout(() => document.querySelector("#props textarea")?.select(), 0);
  }
});

canvas.addEventListener("wheel", (e) => {
  if (!e.ctrlKey && !e.metaKey) return;
  e.preventDefault();
  setZoom(state.zoom + (e.deltaY < 0 ? 1 : -1));
}, { passive: false });

// sprites dragged in from the library
canvas.addEventListener("dragover", (e) => { e.preventDefault(); e.dataTransfer.dropEffect = "copy"; });
canvas.addEventListener("drop", (e) => {
  e.preventDefault();
  const file = e.dataTransfer.files?.[0];
  if (file && file.type.startsWith("image/")) { setBackgroundFromBlob(file); return; }
  const name = e.dataTransfer.getData("text/x-sprite");
  const s = findSprite(state.project, name);
  if (!s) return;
  const pos = eventPos(e);
  addSprite(s, snapV(pos.x - Math.floor(s.w / 2)), snapV(pos.y - Math.floor(s.h / 2)));
});

// ------------------------------------------------------------------ sprite editor
const spriteEditorContext = {
  project: () => state.project,
  api,
  async onSaved(r, oldName) {
    if (oldName && oldName !== r.name && state.scene) {
      // the server renamed it in the scene files; do the same here
      for (const el of state.scene.elements) if (el.type === "sprite" && el.sprite === oldName) el.sprite = r.name;
    }
    await reloadSprites();
  },
  onDeleted: () => reloadSprites(),
};

async function reloadSprites() {
  await loadProject();
  await loadUnderlay();
  renderSprites();
  renderProps();
  renderLayers();
  renderCode();
  render();
}

function editSprite(s) {
  openSpriteEditor(spriteEditorContext, s);
}

function newSprite() {
  openSpriteEditor(spriteEditorContext, null);
}

function addSprite(s, x, y) {
  setTool("select");
  addElement({ type: "sprite", sprite: s.name, frame: 0, frameParam: "", transparent: true, x, y });
}

// ------------------------------------------------------------------ alignment
function alignSelection(how) {
  const els = selectedEls().filter((el) => !el.locked);
  const u = unionBox(els);
  if (!u || els.length < 2) return;
  pushUndo();
  for (const el of els) {
    const b = state.boxes[el.id];
    if (!b) continue;
    let dx = 0, dy = 0;
    if (how === "left") dx = u.x - b.x;
    if (how === "right") dx = u.x + u.w - (b.x + b.w);
    if (how === "hcenter") dx = Math.round(u.x + u.w / 2 - (b.x + b.w / 2));
    if (how === "top") dy = u.y - b.y;
    if (how === "bottom") dy = u.y + u.h - (b.y + b.h);
    if (how === "vcenter") dy = Math.round(u.y + u.h / 2 - (b.y + b.h / 2));
    translate(el, dx, dy);
  }
  changed();
}

// Even gaps between the selected elements, left to right (axis "x") or top to bottom ("y").
function distributeSelection(axis) {
  const els = selectedEls().filter((el) => !el.locked && state.boxes[el.id]);
  if (els.length < 3) return;
  const pos = axis === "x" ? "x" : "y", size = axis === "x" ? "w" : "h";
  els.sort((a, b) => state.boxes[a.id][pos] - state.boxes[b.id][pos]);
  const first = state.boxes[els[0].id], last = state.boxes[els[els.length - 1].id];
  const total = els.reduce((s, el) => s + state.boxes[el.id][size], 0);
  const gap = (last[pos] + last[size] - first[pos] - total) / (els.length - 1);
  pushUndo();
  let at = first[pos];
  for (const el of els) {
    const b = state.boxes[el.id];
    const d = Math.round(at) - b[pos];
    translate(el, pos === "x" ? d : 0, pos === "y" ? d : 0);
    at += b[size] + gap;
  }
  changed();
}

// ------------------------------------------------------------------ left panel
function setTool(t) {
  state.tool = t;
  for (const b of document.querySelectorAll("#tools button")) b.classList.toggle("active", b.dataset.tool === t);
  canvas.style.cursor = t === "select" ? "default" : "crosshair";
  render();
}

function swatch(i, active, onClick, title) {
  const b = document.createElement("button");
  b.className = "swatch" + (active ? " active" : "");
  if (i < 0) { b.classList.add("none"); b.title = title || "none"; }
  else {
    const p = state.project;
    b.style.background = "#" + p.palette[i];
    b.title = title || `${i}  #${p.palette[i]}${i === p.transparent ? "  (transparent in sprites)" : ""}`;
  }
  b.onclick = onClick;
  return b;
}

function renderPalette() {
  const el = $("palette");
  el.innerHTML = "";
  state.project.palette.forEach((_, i) => {
    const b = swatch(i, i === state.color, () => {
      state.color = i;
      const els = selectedEls().filter((x) => x.color !== undefined);
      if (els.length) { pushUndo(); els.forEach((x) => (x.color = i)); changed({ props: true }); }
      renderPalette();
    });
    b.textContent = i;
    el.appendChild(b);
  });
}

function spriteThumb(s, frame = 0, max = 32) {
  const c = document.createElement("canvas");
  c.className = "thumb";
  c.width = s.w; c.height = s.h;
  const k = Math.max(1, Math.floor(max / Math.max(s.w, s.h)));
  c.style.width = s.w * k + "px";
  c.style.height = s.h * k + "px";
  const g = new Gfx(s.w, s.h, state.project);
  g.blit(s.frames[frame], 0, 0, s.w, s.h, state.project.transparent);
  c.getContext("2d").putImageData(fbToImageData(g, state.project.paletteRGB), 0, 0);
  return c;
}

function renderSprites() {
  const list = $("spriteList");
  const q = $("spriteSearch").value.trim().toLowerCase();
  list.innerHTML = "";
  const groups = {};
  for (const s of state.project.sprites) {
    if (q && !s.name.toLowerCase().includes(q) && !s.file.toLowerCase().includes(q)) continue;
    (groups[s.header] ||= []).push(s);
  }
  for (const [header, sprites] of Object.entries(groups)) {
    const h = document.createElement("div");
    h.className = "sprite-group";
    h.textContent = header;
    list.appendChild(h);
    const grid = document.createElement("div");
    grid.className = "sprite-grid";
    for (const s of sprites) {
      const item = document.createElement("div");
      item.className = "sprite-item";
      item.draggable = true;
      item.title = `${s.name}  ${s.w}x${s.h}${s.kind === "r4" ? "  4 turns" : s.kind === "frames" ? `  ${s.frames.length} frames` : ""}\n${s.file}`;
      item.appendChild(spriteThumb(s));
      const edit = document.createElement("button");
      edit.className = "edit";
      edit.textContent = "✎";
      edit.title = "Edit this sprite";
      edit.onclick = (e) => { e.stopPropagation(); editSprite(s); };
      item.appendChild(edit);
      const label = document.createElement("span");
      label.textContent = s.name.replace(/^SPR_/, "");
      item.appendChild(label);
      item.addEventListener("dragstart", (e) => {
        e.dataTransfer.setData("text/x-sprite", s.name);
        e.dataTransfer.effectAllowed = "copy";
      });
      item.addEventListener("click", () => {
        const { w, h } = state.project.screen;
        addSprite(s, snapV((w - s.w) >> 1), snapV((h - s.h) >> 1));
      });
      grid.appendChild(item);
    }
    list.appendChild(grid);
  }
  if (!list.children.length) list.innerHTML = '<div class="empty">No sprites.</div>';
}

// ------------------------------------------------------------------ properties
function field(parent, label, input, note) {
  const row = document.createElement("div");
  row.className = "field";
  const span = document.createElement("span");
  span.textContent = label;
  row.append(span, input);
  parent.appendChild(row);
  if (note) {
    const n = document.createElement("div");
    n.className = "note";
    n.textContent = note;
    parent.appendChild(n);
  }
  return row;
}

// Inputs bound to obj[key]. onSet runs after the value changes.
function numInput(obj, key, { min, max, tag, onSet } = {}) {
  const i = document.createElement("input");
  i.type = "number";
  i.value = obj[key] ?? 0;
  if (min !== undefined) i.min = min;
  if (max !== undefined) i.max = max;
  i.dataset.key = key;
  i.addEventListener("input", () => {
    if (i.value === "" || isNaN(+i.value)) return;
    let v = Math.round(+i.value);
    if (min !== undefined) v = Math.max(min, v);
    if (max !== undefined) v = Math.min(max, v);
    pushUndo(tag || key + (obj.id || ""));
    obj[key] = v;
    onSet ? onSet() : changed();
  });
  return i;
}

function textInput(obj, key, { multiline = false, placeholder = "", tag, onSet } = {}) {
  const i = document.createElement(multiline ? "textarea" : "input");
  if (!multiline) i.type = "text";
  i.value = obj[key] ?? "";
  i.placeholder = placeholder;
  i.spellcheck = false;
  i.addEventListener("input", () => {
    pushUndo(tag || key + (obj.id || ""));
    obj[key] = i.value;
    onSet ? onSet() : changed();
  });
  return i;
}

function checkInput(obj, key, onSet) {
  const i = document.createElement("input");
  i.type = "checkbox";
  i.checked = !!obj[key];
  i.addEventListener("change", () => {
    pushUndo();
    obj[key] = i.checked;
    onSet ? onSet() : changed({ props: true });
  });
  return i;
}

function selectInput(obj, key, options, onSet) {
  const s = document.createElement("select");
  for (const [value, label, group] of options) {
    let parent = s;
    if (group) {
      parent = [...s.children].find((c) => c.tagName === "OPTGROUP" && c.label === group);
      if (!parent) { parent = document.createElement("optgroup"); parent.label = group; s.appendChild(parent); }
    }
    parent.appendChild(new Option(label, JSON.stringify(value)));
  }
  s.value = JSON.stringify(obj[key] ?? null);
  s.addEventListener("change", () => {
    pushUndo();
    obj[key] = JSON.parse(s.value);
    onSet ? onSet() : changed({ props: true });
  });
  return s;
}

function colorInput(obj, key, allowNone = false) {
  const wrap = document.createElement("div");
  wrap.className = "swatches";
  const draw = () => {
    wrap.innerHTML = "";
    if (allowNone) wrap.appendChild(swatch(-1, (obj[key] ?? -1) < 0, () => set(-1)));
    state.project.palette.forEach((_, i) => wrap.appendChild(swatch(i, obj[key] === i, () => set(i))));
  };
  const set = (v) => { pushUndo(); obj[key] = v; draw(); changed(); };
  draw();
  return wrap;
}

const fontOptions = () => state.project.fonts.map((f) => [f.name, f.label]);

function pair(...els) {
  const d = document.createElement("div");
  d.className = "pair";
  d.append(...els);
  return d;
}

function button(text, fn, { cls, title } = {}) {
  const b = document.createElement("button");
  b.textContent = text;
  b.onclick = fn;
  if (cls) b.className = cls;
  if (title) b.title = title;
  return b;
}

function renderMultiProps(box, els) {
  const h = document.createElement("h2");
  h.textContent = `${els.length} elements`;
  box.appendChild(h);

  const align = document.createElement("div");
  align.className = "btn-grid";
  align.append(
    button("⇤ left", () => alignSelection("left"), { title: "Align left edges" }),
    button("↔ centre", () => alignSelection("hcenter"), { title: "Align horizontal centres" }),
    button("right ⇥", () => alignSelection("right"), { title: "Align right edges" }),
    button("⤒ top", () => alignSelection("top"), { title: "Align top edges" }),
    button("↕ middle", () => alignSelection("vcenter"), { title: "Align vertical centres" }),
    button("bottom ⤓", () => alignSelection("bottom"), { title: "Align bottom edges" }),
  );
  field(box, "align", align);
  const dist = pair(
    button("across", () => distributeSelection("x"), { title: "Even gaps, left to right (3 or more)" }),
    button("down", () => distributeSelection("y"), { title: "Even gaps, top to bottom (3 or more)" }),
  );
  field(box, "distribute", dist);

  const u = unionBox(els);
  if (u) {
    // Moving the group: x, y of its top-left corner
    const g = { x: u.x, y: u.y };
    const move = () => {
      const dx = g.x - u.x, dy = g.y - u.y;
      for (const el of els) if (!el.locked) translate(el, dx, dy);
      u.x = g.x; u.y = g.y;
      changed();
    };
    field(box, "x, y", pair(numInput(g, "x", { tag: "groupx", onSet: move }), numInput(g, "y", { tag: "groupy", onSet: move })),
      `Top-left of the group, ${u.w}x${u.h}.`);
  }

  const colored = els.filter((el) => el.color !== undefined);
  if (colored.length) {
    const wrap = document.createElement("div");
    wrap.className = "swatches";
    const common = colored.every((el) => el.color === colored[0].color) ? colored[0].color : null;
    state.project.palette.forEach((_, i) => wrap.appendChild(swatch(i, common === i, () => {
      pushUndo(); colored.forEach((el) => (el.color = i)); changed({ props: true });
    })));
    field(box, "colour", wrap);
  }

  const allHidden = els.every((el) => el.hidden), allLocked = els.every((el) => el.locked);
  const flags = { hidden: allHidden, locked: allLocked };
  field(box, "hidden", checkInput(flags, "hidden", () => { els.forEach((el) => (el.hidden = flags.hidden)); changed({ props: true }); }));
  field(box, "locked", checkInput(flags, "locked", () => { els.forEach((el) => (el.locked = flags.locked)); changed({ props: true }); }));

  const row = document.createElement("div");
  row.className = "row";
  row.append(
    button("Duplicate", () => duplicateSelected()),
    button("Copy", () => copySelection()),
    button("Cut", () => cutSelection()),
    button("Delete", removeSelected, { cls: "danger" }),
  );
  box.appendChild(row);
}

function renderProps() {
  const box = $("props");
  box.innerHTML = "";
  const els = selectedEls();
  if (els.length > 1) { renderMultiProps(box, els); return; }
  const el = els[0];
  if (!el) {
    box.innerHTML = '<div class="empty">Nothing selected. Pick a tool on the left, add a sprite, or click an element on the screen. ' +
      'Drag over empty space to select several; Shift+click adds or removes one.</div>';
    return;
  }
  const p = state.project;
  const h = document.createElement("h2");
  h.textContent = TYPE_NAMES[el.type] || el.type;
  box.appendChild(h);

  if (el.type === "sprite") {
    const opts = p.sprites.map((s) => [s.name, `${s.name} (${s.w}x${s.h})`, s.header]);
    if (!p.spriteMap[el.sprite]) opts.unshift([el.sprite, `${el.sprite} (missing)`]);
    field(box, "sprite", selectInput(el, "sprite", opts, () => { el.frame = 0; changed({ props: true }); }));
    const s = p.spriteMap[el.sprite];
    if (s && s.kind !== "single") {
      const n = s.frames.length;
      field(box, s.kind === "r4" ? "turn" : "frame", numInput(el, "frame", { min: 0, max: n - 1 }),
        s.kind === "r4" ? "0 = as drawn, then 90, 180, 270 degrees clockwise" : `0..${n - 1}`);
      field(box, "from param", textInput(el, "frameParam", { placeholder: "e.g. dir (empty = fixed)" }),
        "Name an int parameter of the function to pick the frame at run time.");
    }
    field(box, "transparent", checkInput(el, "transparent"), "Skips index 15 (SPRITE_TRANSPARENT). Off: an opaque, faster blit.");
    if (s) field(box, "pixels", button("Edit sprite…", () => editSprite(s), { title: s.file }));
  }

  if (el.type === "text") {
    field(box, "text", textInput(el, "text", { multiline: true }));
    field(box, "from param", textInput(el, "param", { placeholder: "e.g. tileName (empty = fixed)" }),
      "Name a const char * parameter: the text above is then only the preview.");
    field(box, "font", selectInput(el, "font", fontOptions()));
    field(box, "scale", numInput(el, "scale", { min: 1, max: 8 }));
    field(box, "align", selectInput(el, "align", [["left", "left: x is the left edge"], ["center", "centre on x"], ["right", "right edge at x"]]));
    field(box, "colour", colorInput(el, "color"));
    field(box, "outline", colorInput(el, "outline", true));
    field(box, "shadow", colorInput(el, "shadow", true), "Outline or shadow use gfx_textFx().");
  }

  const posNote = {
    text: el.font ? "y is the baseline (as gfx_text with a GFXfont)" : "y is the top (built-in font)",
    circle: "x, y: the centre", ellipse: "x, y: the centre", line: "from",
    pixels: "Top-left pixel. With the Pixel tool, draw while this is selected to add to it; the right button erases.",
  }[el.type];
  field(box, "x, y", pair(numInput(el, "x"), numInput(el, "y")), posNote);

  if (BOXED.has(el.type)) field(box, "w, h", pair(numInput(el, "w", { min: 1 }), numInput(el, "h", { min: 1 })));
  if (el.type === "rect") {
    field(box, "filled", checkInput(el, "fill"));
    field(box, "radius", numInput(el, "radius", { min: 0 }), "Rounded corners: gfx_roundRect / gfx_fillRoundRect.");
  }
  if (el.type === "dither")
    field(box, "phase", selectInput(el, "phase", [[0, "0: pixels where x + y is even"], [1, "1: where x + y is odd"]]),
      "A 50% checkerboard over what is below (gfx_dither): darkened backdrops, shadows.");
  if (el.type === "line") field(box, "to x, y", pair(numInput(el, "x2"), numInput(el, "y2")));
  if (el.type === "circle") {
    field(box, "radius", numInput(el, "r", { min: 0 }));
    field(box, "filled", checkInput(el, "fill"));
  }
  if (el.type === "ellipse") {
    field(box, "rx, ry", pair(numInput(el, "rx", { min: 0 }), numInput(el, "ry", { min: 0 })));
    field(box, "filled", checkInput(el, "fill"));
  }
  if (el.type === "pixels") {
    const n = document.createElement("span");
    n.textContent = `${el.points.length}`;
    field(box, "pixels", n);
  }
  if (el.type !== "sprite" && el.type !== "text") field(box, "colour", colorInput(el, "color"));

  field(box, "label", textInput(el, "name", { placeholder: "comment in the code" }));
  field(box, "hidden", checkInput(el, "hidden"), el.hidden ? "Hidden elements are left out of the code." : null);
  field(box, "locked", checkInput(el, "locked"));

  const row = document.createElement("div");
  row.className = "row";
  row.append(
    button("Duplicate", () => duplicateSelected()),
    button("Copy", () => copySelection()),
    button("Cut", () => cutSelection()),
    button("Delete", removeSelected, { cls: "danger" }),
  );
  box.appendChild(row);
}

// Updates the number inputs of the selected element while dragging (no rebuild).
function renderPropsValues() {
  const el = selectedEl();
  if (!el) return;
  for (const i of document.querySelectorAll("#props input[type=number]")) {
    const k = i.dataset.key;
    if (k && k in el && document.activeElement !== i) i.value = el[k] ?? 0;
  }
}

function renderLayers() {
  const box = $("layers");
  box.innerHTML = "";
  const els = state.scene?.elements || [];
  if (!els.length) { box.innerHTML = '<div class="empty">Empty scene.</div>'; return; }
  for (let i = els.length - 1; i >= 0; i--) {
    const el = els[i];
    const row = document.createElement("div");
    row.className = "layer" + (isSelected(el.id) ? " selected" : "") + (el.hidden ? " hidden-el" : "");
    const kind = document.createElement("span");
    kind.className = "kind";
    kind.textContent = el.type;
    const label = document.createElement("span");
    label.className = "label";
    label.textContent = describe(el) + (el.locked ? "  🔒" : "");
    const mk = (t, title, fn) => button(t, (e) => { e.stopPropagation(); fn(); }, { title });
    const solo = () => { if (!isSelected(el.id)) state.selection = [el.id]; };
    row.append(kind, label,
      mk(el.hidden ? "show" : "hide", "Hidden elements are left out of the code", () => { pushUndo(); el.hidden = !el.hidden; changed({ props: true }); }),
      mk("▲", "Up: drawn later, on top ( ] )", () => { solo(); moveLayers(1); renderProps(); }),
      mk("▼", "Down: drawn earlier, below ( [ )", () => { solo(); moveLayers(-1); renderProps(); }));
    row.onclick = (e) => (e.shiftKey || e.ctrlKey || e.metaKey ? toggleSelect(el.id) : select([el.id]));
    box.appendChild(row);
  }
}

function renderSceneProps() {
  const box = $("sceneProps");
  box.innerHTML = "";
  const sc = state.scene;
  if (!sc) return;

  const h1 = document.createElement("h2");
  h1.textContent = "Code";
  box.appendChild(h1);
  field(box, "function", textInput(sc, "funcName", { placeholder: funcName({ name: sc.name }) }));
  field(box, "offset", checkInput(sc, "offset", () => changed({ scene: true })),
    "Adds int ox, int oy: draw the scene anywhere, e.g. a menu that slides in.");
  field(box, "clear", colorInput(sc, "clear", true), "Starts with gfx_clear(colour). None: draws over what is there (an overlay).");
  field(box, "default font", selectInput(sc, "defaultFont", fontOptions()),
    "The font set when the function runs: setup() calls gfx_setFont(&CHGfx_Tiny3x5). Text in another font switches and switches back.");
  field(box, "notes", textInput(sc, "notes", { multiline: true, placeholder: "comment above the function" }));

  const h2 = document.createElement("h2");
  h2.innerHTML = 'Background <span class="hint">placeholder only, never in the code</span>';
  box.appendChild(h2);
  const others = state.scenes.filter((s) => s.name !== sc.name).map((s) => [s.name, s.name]);
  field(box, "scene below", selectInput(sc.background, "scene", [[null, "none"], ...others], async () => {
    await loadUnderlay(); changed({ scene: true });
  }), "Draws another scene under this one, e.g. the game screen under a menu.");

  const row = document.createElement("div");
  row.className = "row";
  row.appendChild(button(sc.background.image ? "Replace image…" : "Load image…", () => $("bgFile").click()));
  if (sc.background.image)
    row.appendChild(button("Remove image", async () => {
      pushUndo(); sc.background.image = null; await loadBackground(); changed({ scene: true });
    }, { cls: "danger" }));
  field(box, "image", row, "Or paste one (Ctrl+V) or drop a file on the screen: an emulator screenshot (F10), a mock-up.");
  if (sc.background.image) {
    const img = document.createElement("img");
    img.className = "bg-preview";
    img.src = sc.background.image;
    box.appendChild(img);
    const op = document.createElement("input");
    op.type = "range"; op.min = 0; op.max = 1; op.step = 0.05; op.value = sc.background.opacity;
    op.oninput = () => { sc.background.opacity = +op.value; render(); scheduleSave(); };
    field(box, "opacity", op);
    field(box, "fit", selectInput(sc.background, "fit", [["stretch", "stretch to 128x128"], ["native", "1 image px = 1 screen px"]], () => changed({ scene: true })));
  }
}

function renderCode() {
  if (!state.scene) return;
  const { code } = generate(state.project, state.scene);
  $("code").textContent = code;
  $("btnExport").textContent = `Export to ${state.project.exportDir}/${state.scene.name}.h`;
}

function selectTab(name) {
  for (const b of document.querySelectorAll(".tabs button")) b.classList.toggle("active", b.dataset.tab === name);
  for (const t of document.querySelectorAll(".tab")) t.classList.toggle("active", t.id === "tab-" + name);
}

// ------------------------------------------------------------------ wiring
function wire() {
  for (const b of document.querySelectorAll("#tools button")) b.onclick = () => setTool(b.dataset.tool);
  for (const b of document.querySelectorAll(".tabs button")) b.onclick = () => selectTab(b.dataset.tab);
  $("fillShapes").checked = state.fillShapes = localStorage.getItem("uid.fillShapes") === "1";
  $("fillShapes").onchange = () => {
    state.fillShapes = $("fillShapes").checked;
    localStorage.setItem("uid.fillShapes", state.fillShapes ? "1" : "0");
  };
  $("zoomIn").onclick = () => setZoom(state.zoom + 1);
  $("zoomOut").onclick = () => setZoom(state.zoom - 1);
  for (const id of ["showPixelGrid", "showTileGrid", "showBackground", "showSelection"]) {
    $(id).checked = localStorage.getItem("uid." + id) ? localStorage.getItem("uid." + id) === "1" : $(id).checked;
    $(id).onchange = () => { localStorage.setItem("uid." + id, $(id).checked ? "1" : "0"); render(); };
  }
  $("snap").value = localStorage.getItem("uid.snap") || "1";
  $("snap").onchange = () => localStorage.setItem("uid.snap", $("snap").value);
  $("spriteSearch").oninput = renderSprites;
  $("sceneSelect").onchange = () => openScene($("sceneSelect").value);
  $("btnUndo").onclick = undo;
  $("btnRedo").onclick = redo;
  $("btnCut").onclick = () => cutSelection();
  $("btnCopyEl").onclick = () => copySelection();
  $("btnPaste").onclick = () => paste();
  $("btnNewSprite").onclick = newSprite;
  window.addEventListener("storage", (e) => { if (e.key === "uid.clipboard") updateEditButtons(); });

  $("btnNew").onclick = async () => {
    const name = askName("Name of the new scene:");
    if (name) await createScene(name);
  };
  $("btnDuplicate").onclick = async () => {
    if (!state.scene) return;
    const name = askName("Name of the copy:", state.scene.name + "_copy");
    if (!name) return;
    await saveNow();
    await createScene(name, { ...JSON.parse(JSON.stringify(state.scene)), name, funcName: "" });
  };
  $("btnRename").onclick = async () => {
    if (!state.scene) return;
    const old = state.scene.name;
    const name = askName("New name:", old);
    if (!name) return;
    await saveNow();
    try {
      await api("POST", `/api/scenes/${old}/rename/${name}`);
    } catch (e) { alert(e.message); return; }
    state.scene.name = name;
    state.dirty = true;
    await saveNow();
    await loadSceneList();
    localStorage.setItem("uid.scene", name);
    refreshAll();
  };
  $("btnDelete").onclick = async () => {
    if (!state.scene) return;
    if (!confirm(`Delete scenes/${state.scene.name}.json? This can't be undone.`)) return;
    clearTimeout(saveTimer);
    state.dirty = false;
    await api("DELETE", `/api/scenes/${state.scene.name}`);
    state.scene = null;
    await loadSceneList();
    await openFirst();
  };
  $("btnReload").onclick = async () => {
    await loadProject();
    refreshAll();
    setStatus("sprites and fonts reloaded");
  };
  $("btnCopy").onclick = async () => {
    await navigator.clipboard.writeText($("code").textContent);
    $("exportStatus").textContent = "Copied to the clipboard.";
  };
  $("btnExport").onclick = async () => {
    try {
      const r = await api("PUT", `/api/export/${state.scene.name}`, $("code").textContent, true);
      $("exportStatus").textContent = `Wrote ${r.path}. Include it from the sketch: #include "src/ui/scenes/${state.scene.name}.h"`;
    } catch (e) {
      $("exportStatus").textContent = "Export failed: " + e.message;
    }
  };
  $("bgFile").onchange = () => {
    const f = $("bgFile").files[0];
    if (f) setBackgroundFromBlob(f);
    $("bgFile").value = "";
  };

  // Ctrl+C / Ctrl+X / Ctrl+V: elements go to the system clipboard as JSON too.
  const onCopy = (e, cut) => {
    if (spriteEditorOpen() || isTyping(e.target) || !state.selection.length) return;
    e.preventDefault();
    const data = cut ? cutSelection() : copySelection();
    if (data) e.clipboardData?.setData("text/plain", JSON.stringify(data));
  };
  document.addEventListener("copy", (e) => onCopy(e, false));
  document.addEventListener("cut", (e) => onCopy(e, true));
  document.addEventListener("paste", (e) => {
    if (spriteEditorOpen() || isTyping(e.target) || !state.scene) return;
    const item = [...(e.clipboardData?.items || [])].find((i) => i.type.startsWith("image/"));
    if (item) { e.preventDefault(); setBackgroundFromBlob(item.getAsFile()); return; }
    e.preventDefault();
    let data = null;
    try { data = JSON.parse(e.clipboardData?.getData("text/plain") || "null"); } catch { data = null; }
    paste(data && data.mark === CLIP_MARK ? data : clipboardData());
  });

  document.addEventListener("keydown", (e) => {
    if (spriteEditorOpen() || isTyping(e.target)) return;
    const mod = e.ctrlKey || e.metaKey;
    const key = e.key.toLowerCase();
    const els = selectedEls();
    if (mod && key === "z") { e.preventDefault(); e.shiftKey ? redo() : undo(); return; }
    if (mod && key === "y") { e.preventDefault(); redo(); return; }
    if (mod && key === "d") { e.preventDefault(); duplicateSelected(); return; }
    if (mod && key === "a") { e.preventDefault(); selectAll(); return; }
    if (mod && key === "s") { e.preventDefault(); saveNow(); return; }
    if (mod) return; // Ctrl+C / X / V arrive as copy / cut / paste events
    const arrows = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };
    if (arrows[e.key] && els.length) {
      e.preventDefault();
      const k = e.shiftKey ? 8 : 1, [dx, dy] = arrows[e.key];
      pushUndo("nudge" + state.selection.join());
      for (const el of els) if (!el.locked) translate(el, dx * k, dy * k);
      changed();
      if (els.length > 1) renderProps(); else renderPropsValues();
      return;
    }
    if ((e.key === "Delete" || e.key === "Backspace") && els.length) { e.preventDefault(); removeSelected(); return; }
    if (e.key === "Escape") { setTool("select"); select([]); return; }
    if (e.key === "]" && els.length) { moveLayers(1); return; }
    if (e.key === "[" && els.length) { moveLayers(-1); return; }
    if (key === "f" && !e.shiftKey) { $("fillShapes").click(); return; }
    if (TOOL_KEYS[key]) setTool(TOOL_KEYS[key]);
  });

  window.addEventListener("resize", () => render());
}

function isTyping(t) {
  return t && (t.tagName === "INPUT" && t.type !== "checkbox" && t.type !== "range" || t.tagName === "TEXTAREA" || t.tagName === "SELECT");
}

async function openFirst() {
  if (!state.scenes.length) {
    await createScene("untitled");
    return;
  }
  const last = localStorage.getItem("uid.scene");
  const name = state.scenes.some((s) => s.name === last) ? last : state.scenes[0].name;
  await openScene(name);
}

async function main() {
  wire();
  setTool("select");
  try {
    await loadProject();
    await loadSceneList();
    await openFirst();
  } catch (e) {
    $("errors").hidden = false;
    $("errors").textContent = "Could not start: " + e.message + "\nIs ui-designer/server.py running?";
  }
}

main();
