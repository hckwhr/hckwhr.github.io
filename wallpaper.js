/* 壁纸库模块（功能层 · 第 5 步的一部分）
   边界：精选壁纸 / 本地 Wallpaper Engine 壁纸库 / 轮播与背景视图。
   本地壁纸库智能化：File System Access API 授权一次目录 → 句柄存 IndexedDB →
   刷新后权限仍在则自动重扫；权限需确认时在壁纸中心一键重新连接。
   安全边界：未经用户在系统弹窗中授权，网站无法读取本机任意路径；
   不支持该 API 的浏览器保留 webkitdirectory 兜底（每次刷新需重选）。 */
const compact = matchMedia("(max-width: 740px)");
const twilightSet = ["暮城日落","银河之下","极光河畔","晚霞","极光夜空"].map((title,i) => ({
  id: "tw" + i, title, mobile: i >= 3, url: "assets/twilight/" + (i < 3 ? "desktopWallpaper_" + (i+1) : "mobileWallpaper_" + (i-2)) + ".jpg"
}));
function defaults() {
  return twilightSet.filter(w => w.mobile === compact.matches);
}
const sky = $("#sky");
const film = $("#film");
const still = $(".landscape");
const reduced = matchMedia("(prefers-reduced-motion: reduce)").matches;
const library = new Map(Object.entries(scenes).map(([id, title]) =>
  [id, { id, title, url: "assets/" + id + ".webp" }]));
let favorites = new Set();
try { favorites = new Set(JSON.parse(preference("stars", "[]"))); } catch {}
for (const w of twilightSet) library.set(w.id, w);
let active = defaults()[0].id;
const fade = $("#fade");
let fadeTask;
let tab = "featured";
let shuffle = preference("tw-cycle", "featured");
let moving = !reduced && preference("move", "on") === "on";
let soundOn = false;
let cycleTimer;
const isImage = name => /\.(jpg|jpeg|png|webp|avif|gif)$/i.test(name);
const isMovie = name => /\.(mp4|webm|m4v|mov)$/i.test(name);
function mediaURL(item, kind = "url") {
  if (!item[kind] && item.file) {
    item[kind] = URL.createObjectURL(kind === "cover" ? item.poster : item.file);
  }
  return item[kind];
}
/* 释放本地壁纸的 object URL，避免重扫/切换后内存泄漏 */
function releaseWall(w) {
  for (const kind of ["url", "cover"]) {
    if (w[kind]?.startsWith("blob:")) URL.revokeObjectURL(w[kind]);
    if (w.file) delete w[kind];
  }
}

function syncMotion() {
  const run = moving && !document.hidden && document.body.dataset.view !== "plain";
  sky.classList.toggle("moving", run);
  if (film.hidden || !run) film.pause();
  else film.play().catch(error => {
    if (error.name === "NotAllowedError") {
      soundOn = false;
      film.muted = true;
      film.play().catch(() => {});
    }
  });
  clearTimeout(cycleTimer);
  if (run && shuffle !== "off") cycleTimer = setTimeout(() => {
    const options = shuffle === "featured" ? defaults() : [...library.values()].filter(w => !w.preview);
    const pos = options.findIndex(w => w.id === active);
    const step = shuffle === "random" ? 1 + Math.floor(Math.random() * (options.length - 1)) : 1;
    applyWall(options[(pos + step) % options.length], true);
    if ($("#walls")) drawWalls();
  }, shuffle === "featured" ? 3600 : 30000);
}
function applyWall(w, auto = false) {
  clearTimeout(fadeTask);
  const crossfade = active !== w.id && !still.hidden && !w.movie && moving && still.naturalWidth;
  if (crossfade) {
    fade.src = still.src;
    fade.style.transition = "none";
    fade.style.opacity = "1";
    void fade.offsetWidth;
  }
  active = w.id;
  film.pause();
  film.hidden = !w.movie;
  still.hidden = !!w.movie;
  document.body.classList.toggle("movie", !!w.movie);
  film.removeAttribute("src");
  film.removeAttribute("poster");
  if (w.movie) {
    if (w.poster) film.poster = mediaURL(w, "cover");
    film.src = mediaURL(w);
    film.muted = !soundOn;
  } else if (w.file) {
    still.src = mediaURL(w);
    document.body.dataset.scene = "local";
  } else {
    still.src = w.url;
    document.body.dataset.scene = w.id;
    if (!auto) remember("tw-scene", w.id);
  }
  /* 记住上次手动选中的本地壁纸，重扫后自动恢复；手动选精选则清除记录 */
  if (!auto) remember("tw-local-wall", w.file ? w.id : "");
  if (film.hasAttribute("src") || film.currentSrc) film.load();
  function reveal() {
    if (active !== w.id) return;
    clearTimeout(fadeTask);
    fade.style.transition = "opacity 1.15s ease";
    fade.style.opacity = "0";
    still.getAnimations().forEach(a => { a.currentTime = 0; });
  }
  if (crossfade) {
    still.decode().then(reveal, reveal);
    fadeTask = setTimeout(reveal, 1700);
  } else fade.style.opacity = "0";
  syncMotion();
}
function wallError() {
  if (!library.get(active)?.file) return;
  applyWall(library.get("aurora"));
  openGallery();
  $("#wall-note").textContent = "浏览器无法解码该文件，已恢复默认壁纸。可尝试 H.264 MP4 或 WebM。";
}
film.onerror = () => { if (film.hasAttribute("src")) wallError(); };
still.onerror = wallError;
document.addEventListener("visibilitychange", syncMotion);

/* ============ 本地壁纸库（Wallpaper Engine） ============ */
const LOCAL = {
  dbName: "hck-blog", store: "handles", handleKey: "wallpaper-dir",
  maxManifest: 1024 * 1024,   /* project.json 超过 1MB 视为异常，跳过 */
  maxDepth: 4,                /* 目录递归深度上限，防止误选 Steam 根目录时全盘遍历 */
  renderCap: 150,             /* 壁纸中心单次最多渲染卡片数，其余靠搜索缩小范围 */
  previewTypes: new Set(["scene", "web", "application"]),
  posterNames: ["preview.jpg", "preview.gif", "preview.png", "preview.webp"],
};
const fsSupported = typeof window.showDirectoryPicker === "function";
let dirHandle = null;         /* 已授权的目录句柄（来自选择器或 IndexedDB） */
let reconnectNeeded = false;  /* 句柄还在但权限变成 prompt，需用户点按钮重新确认 */
let scanning = false;
let localQuery = "";
let localKind = "all";

/* IndexedDB：只存目录句柄这一个值，失败时静默降级为会话内使用 */
function idb(mode, run) {
  return new Promise(resolve => {
    let request;
    try { request = indexedDB.open(LOCAL.dbName, 1); } catch { return resolve(null); }
    request.onupgradeneeded = () => request.result.createObjectStore(LOCAL.store);
    request.onerror = () => resolve(null);
    request.onsuccess = () => {
      const db = request.result;
      try {
        const req = run(db.transaction(LOCAL.store, mode).objectStore(LOCAL.store));
        req.onsuccess = () => { db.close(); resolve(req.result ?? null); };
        req.onerror = () => { db.close(); resolve(null); };
      } catch { db.close(); resolve(null); }
    };
  });
}
const saveHandle = handle => idb("readwrite", store => store.put(handle, LOCAL.handleKey));
const loadHandle = () => idb("readonly", store => store.get(LOCAL.handleKey));
const forgetHandle = () => idb("readwrite", store => store.delete(LOCAL.handleKey));

/* 由 project.json + 引用文件组装一条本地壁纸；getRef(name) 返回 File 或 null。
   id 用相对路径保证重扫/换浏览器导入方式后收藏与上次选择仍能对上。 */
async function makeLocalWall(project, relDir, getRef) {
  const type = String(project.type || "").toLowerCase();
  const posterName = [project.preview, project.cover, project.poster, ...LOCAL.posterNames]
    .find(name => name && isImage(String(name)));
  const poster = posterName ? await getRef(String(posterName)) : null;
  const usable = !LOCAL.previewTypes.has(type) && project.file &&
    (isMovie(String(project.file)) || isImage(String(project.file)));
  const media = usable ? await getRef(String(project.file)) : null;
  if (!media && !poster) return null;
  const file = media || poster;
  return {
    id: "local:" + relDir,
    title: String(project.title || relDir.split("/").at(-1) || file.name),
    tags: Array.isArray(project.tags) ? project.tags.join(" ") : "",
    file, poster, preview: !media, movie: isMovie(file.name),
    kind: !media ? "preview" : isMovie(file.name) ? "video" : "image",
    local: true,
  };
}

/* 把新扫描结果并入 library：释放已消失条目的 object URL，
   迁移旧版收藏 id（路径|大小|时间 → local:相对路径），恢复上次选择。 */
function mergeLocal(items, note) {
  const fresh = new Map(items.map(w => [w.id, w]));
  for (const w of [...library.values()]) {
    if (!w.local) continue;
    if (!fresh.has(w.id) && w.id !== active) { releaseWall(w); library.delete(w.id); }
  }
  for (const w of items) {
    const old = library.get(w.id);
    if (old && old !== w) releaseWall(old);
    library.set(w.id, w);
    for (const fav of [...favorites]) {
      if (fav !== w.id && fav.includes("/" + w.id.slice(6) + "/")) {
        favorites.delete(fav); favorites.add(w.id);
      }
    }
  }
  remember("stars", JSON.stringify([...favorites]));
  const remembered = preference("tw-local-wall", "");
  if (remembered && fresh.has(remembered)) applyWall(fresh.get(remembered), true);
  tab = "local";
  if (!$("#walls")) return;
  drawWalls();
  if (note) $("#wall-note").textContent = note;
}
function scanNote(items) {
  return items.length
    ? "识别到 " + items.length + " 项，其中 " + items.filter(w => w.preview).length + " 项仅有预览。"
    : "没有找到可用媒体。请选择 431960 文件夹、单个项目目录或视频文件。";
}

/* 兜底路径：webkitdirectory 一次性文件列表（Firefox / 移动端 / 手动导入） */
async function scan(files) {
  const items = [];
  const byPath = new Map(files.map(f => [f.webkitRelativePath.toLowerCase(), f]));
  const manifests = files.filter(f => f.name.toLowerCase() === "project.json");
  for (const f of manifests) {
    if (f.size > LOCAL.maxManifest) continue;
    try {
      const project = JSON.parse(await f.text());
      const dir = f.webkitRelativePath.slice(0, -f.name.length);
      /* 去掉用户所选根目录名，与目录授权扫描的相对路径对齐 */
      const relDir = dir.split("/").slice(1, -1).join("/") || dir.split("/").at(-2) || f.name;
      const getRef = name => byPath.get(
        (dir + name.replaceAll("\\", "/").replace(/^\.\//, "")).toLowerCase()) || null;
      const wall = await makeLocalWall(project, relDir, getRef);
      if (wall) items.push(wall);
    } catch { /* 单个 project.json 损坏不影响其他项目 */ }
  }
  if (!manifests.length) for (const file of files) {
    if (isMovie(file.name) || isImage(file.name)) items.push({
      id: "local:" + (file.webkitRelativePath.split("/").slice(1).join("/") || file.name),
      title: file.name, tags: "", file, poster: null, preview: false,
      movie: isMovie(file.name), kind: isMovie(file.name) ? "video" : "image", local: true,
    });
  }
  mergeLocal(items, scanNote(items));
}

/* 智能扫描：只递归找 project.json（找到即不再深入该项目目录），
   媒体文件按 project.json 引用的相对路径直接取，不读目录里的其他文件。 */
async function collectProjects(dir, rel, depth, out) {
  try {
    const manifest = await dir.getFileHandle("project.json");
    out.push({ dir, rel, manifest });
    return;
  } catch { /* 当前目录不是项目目录，继续向下找 */ }
  if (depth >= LOCAL.maxDepth) return;
  for await (const entry of dir.values()) {
    if (entry.kind !== "directory" || entry.name.startsWith(".")) continue;
    await collectProjects(entry, rel ? rel + "/" + entry.name : entry.name, depth + 1, out);
  }
}
async function refFile(dir, name) {
  try {
    let current = dir;
    const parts = name.replaceAll("\\", "/").replace(/^\.\//, "").split("/").filter(Boolean);
    for (const part of parts.slice(0, -1)) current = await current.getDirectoryHandle(part);
    return await (await current.getFileHandle(parts.at(-1))).getFile();
  } catch { return null; }
}
async function scanDirectory(handle) {
  if (scanning) return;
  scanning = true;
  const note = $("#wall-note");
  if (note) note.textContent = "正在扫描本地壁纸库…";
  try {
    const projects = [];
    await collectProjects(handle, "", 0, projects);
    const items = [];
    for (const { dir, rel, manifest } of projects) {
      try {
        const file = await manifest.getFile();
        if (file.size > LOCAL.maxManifest) continue;
        const project = JSON.parse(await file.text());
        const wall = await makeLocalWall(project, rel || handle.name, name => refFile(dir, name));
        if (wall) items.push(wall);
      } catch { /* 单个 project.json 损坏不影响其他项目 */ }
    }
    reconnectNeeded = false;
    mergeLocal(items, scanNote(items) + "目录已记住，刷新后自动恢复。");
  } catch {
    if (note) note.textContent = "读取目录失败，权限可能已被收回，请重新连接本地壁纸库。";
    reconnectNeeded = true;
    if ($("#walls")) drawWalls();
  } finally { scanning = false; }
}

/* 首次连接：系统弹窗授权一次，句柄存 IndexedDB */
async function connectLibrary() {
  try {
    dirHandle = await window.showDirectoryPicker({ id: "wallpaper-engine", mode: "read" });
  } catch { return; /* 用户取消选择 */ }
  await saveHandle(dirHandle);
  await scanDirectory(dirHandle);
}
/* 打开页面时尝试恢复：权限仍在自动重扫；需确认则等用户在壁纸中心点按钮
   （requestPermission 必须由用户手势触发，不能在加载时直接调用） */
async function restoreLibrary() {
  if (!fsSupported) return;
  dirHandle = await loadHandle();
  if (!dirHandle?.queryPermission) return;
  try {
    if (await dirHandle.queryPermission({ mode: "read" }) === "granted") {
      await scanDirectory(dirHandle);
    } else {
      reconnectNeeded = true;
      if ($("#walls")) drawWalls();
    }
  } catch { reconnectNeeded = true; }
}

function localVisible(w) {
  if (localKind !== "all" && w.kind !== localKind) return false;
  const q = localQuery.trim().toLowerCase();
  return !q || (w.title + " " + (w.tags || "")).toLowerCase().includes(q);
}
function drawWalls() {
  const grid = $("#walls");
  grid.replaceChildren();
  for (const b of content.querySelectorAll("[data-tab]")) b.setAttribute("aria-pressed", b.dataset.tab === tab);
  const toolbar = $("#wall-tools");
  if (toolbar) toolbar.hidden = tab !== "local";
  const reconnect = $("#reconnect");
  if (reconnect) reconnect.hidden = !(tab === "local" && reconnectNeeded && dirHandle);
  const rescan = $("#rescan");
  if (rescan) rescan.hidden = !(tab === "local" && fsSupported && dirHandle && !reconnectNeeded);
  const forget = $("#forget");
  if (forget) forget.hidden = !(tab === "local" && fsSupported && dirHandle);
  const all = [...library.values()].sort((a,b) => Number(b.id.startsWith("tw")) - Number(a.id.startsWith("tw")));
  const localTotal = all.filter(w => w.local).length;
  let shown = 0, matched = 0;
  for (const w of all) {
    if (tab === "stars" ? !favorites.has(w.id) : (tab === "local") !== !!w.local) continue;
    if (tab === "local" && !localVisible(w)) continue;
    matched++;
    if (shown >= LOCAL.renderCap) continue;
    shown++;
    const card = document.createElement("div");
    card.className = "wall";
    const pick = document.createElement("button");
    pick.setAttribute("aria-pressed", w.id === active);
    const label = document.createElement("span");
    label.textContent = (w.preview ? "仅预览 · " : w.movie ? "视频 · " : "") + w.title;
    pick.title = label.textContent;
    if (!w.movie || w.poster) {
      const img = new Image();
      img.alt = "";
      img.loading = "lazy";
      img.decoding = "async";
      img.src = mediaURL(w, w.poster ? "cover" : "url");
      pick.append(img);
    } else {
      pick.append("▷");
    }
    pick.append(label);
    pick.onclick = () => {
      shuffle = "off";
      remember("tw-cycle", shuffle);
      if (document.body.dataset.view === "plain") setView("full");
      applyWall(w);
      closePanel();
    };
    const star = document.createElement("button");
    star.textContent = favorites.has(w.id) ? "★" : "☆";
    star.ariaLabel = (favorites.has(w.id) ? "取消收藏 " : "收藏 ") + w.title;
    star.onclick = () => {
      if (favorites.has(w.id)) favorites.delete(w.id);
      else favorites.add(w.id);
      remember("stars", JSON.stringify([...favorites]));
      drawWalls();
    };
    card.append(pick, star);
    grid.append(card);
  }
  const count = $("#wall-count");
  if (count) count.textContent = tab === "local" && localTotal
    ? "共 " + localTotal + " 项" + (matched !== localTotal ? " · 符合 " + matched + " 项" : "") +
      (matched > shown ? " · 仅显示前 " + shown + " 项，可搜索缩小范围" : "")
    : "";
  if (!grid.childElementCount) grid.textContent =
    tab === "stars" ? "点星标收藏壁纸。" :
    tab === "local" && localTotal ? "没有符合搜索/筛选的壁纸。" :
    reconnectNeeded ? "本地壁纸库已记住，点「重新连接」确认权限即可恢复。" :
    "选择图片、视频或壁纸目录。";
}

function setView(view) {
  document.body.dataset.view = view;
  remember("tw-view", view);
  syncMotion();
}
function openGallery() {
  const note = fsSupported
    ? "首次点「连接 Wallpaper Engine 目录」，选择 Steam 的 workshop/content/431960 文件夹并在系统弹窗中授权；之后浏览器会记住目录，刷新自动恢复。未经授权网站读不到本机文件，文件也不会上传。场景/网页类仅显示预览图。"
    : "当前浏览器不支持目录授权记忆（建议桌面版 Chrome / Edge）：点「扫描 Wallpaper Engine」选择 Steam 的 workshop/content/431960 文件夹，刷新后需重新选择。场景/网页类仅显示预览图，文件不会上传。";
  show("壁纸中心", [
    '<div class="tools modes"><button data-view="banner">横幅壁纸</button><button data-view="full">全屏壁纸</button><button data-view="plain">纯色背景</button></div>',
    '<div class="tools"><button data-tab="featured">精选</button><button data-tab="local">本地</button><button data-tab="stars">收藏</button></div>',
    '<div id="wall-tools" class="wall-tools" hidden>',
    '<input id="wall-search" type="search" placeholder="搜索本地壁纸标题或标签" aria-label="搜索本地壁纸">',
    '<select id="wall-filter" aria-label="按类型筛选"><option value="all">全部</option><option value="video">视频</option><option value="image">图片</option><option value="preview">仅预览</option></select>',
    '<button id="reconnect" hidden>重新连接本地壁纸库</button>',
    '<button id="rescan" hidden>重新扫描</button>',
    '<button id="forget" hidden>忘记目录</button>',
    '<span id="wall-count" role="status"></span></div>',
    '<div id="walls"></div>',
    '<div class="tools"><button id="import">导入图片或视频</button><button id="scan">' +
      (fsSupported ? "连接 Wallpaper Engine 目录" : "扫描 Wallpaper Engine") + '</button></div>',
    '<input id="media" hidden type="file" accept="image/*,video/*" multiple><input id="folder-input" type="file" webkitdirectory multiple hidden>',
    '<p id="wall-note" role="status">' + note + '</p>',
    '<div class="controls"><label>背景<select id="view"><option value="full">全屏固定</option><option value="banner">横幅</option><option value="plain">纯色</option></select></label>',
    '<label>轮播<select id="cycle"><option value="featured">暮光 · 3.6 秒</option><option value="off">关闭</option><option value="next">顺序 · 30 秒</option><option value="random">随机 · 30 秒</option></select></label>',
    '<label>亮度<input id="brightness" type="range" min="25" max="120"></label><label>模糊<input id="blur" type="range" min="0" max="20"></label>',
    '<label><input type="checkbox" id="move">动态效果</label><label><input type="checkbox" id="video-sound">视频原声</label></div>'
  ].join(""));
  for (const b of content.querySelectorAll("[data-tab]")) b.onclick = () => { tab = b.dataset.tab; drawWalls(); };
  $("#import").onclick = () => $("#media").click();
  $("#media").onchange = event => { scan([...event.target.files]); event.target.value = ""; };
  $("#scan").onclick = () => fsSupported ? connectLibrary() : $("#folder-input").click();
  $("#folder-input").onchange = event => { scan([...event.target.files]); event.target.value = ""; };
  const search = $("#wall-search");
  search.value = localQuery;
  search.oninput = () => { localQuery = search.value; drawWalls(); };
  const filter = $("#wall-filter");
  filter.value = localKind;
  filter.onchange = () => { localKind = filter.value; drawWalls(); };
  $("#reconnect").onclick = async () => {
    try {
      if (await dirHandle.requestPermission({ mode: "read" }) === "granted") {
        await scanDirectory(dirHandle);
      } else {
        $("#wall-note").textContent = "未获得目录读取权限，可点「连接 Wallpaper Engine 目录」重新选择。";
      }
    } catch { $("#wall-note").textContent = "重新连接失败，请点「连接 Wallpaper Engine 目录」重新选择。"; }
  };
  $("#rescan").onclick = () => scanDirectory(dirHandle);
  $("#forget").onclick = async () => {
    await forgetHandle();
    dirHandle = null;
    reconnectNeeded = false;
    drawWalls();
    $("#wall-note").textContent = "已忘记保存的目录，下次需重新连接授权。";
  };
  for (const button of content.querySelectorAll("[data-view]")) {
    button.setAttribute("aria-pressed",button.dataset.view === document.body.dataset.view);
    button.onclick = () => { setView(button.dataset.view); closePanel(); };
  }
  $("#view").value = document.body.dataset.view;
  $("#view").onchange = e => setView(e.target.value);
  $("#cycle").value = shuffle;
  $("#cycle").onchange = e => { shuffle = e.target.value; remember("tw-cycle", shuffle); syncMotion(); };
  for (const key of ["brightness", "blur"]) {
    const control = $("#" + key);
    control.value = parseInt(sky.style.getPropertyValue("--" + key));
    control.oninput = () => adjust(key, control.value);
  }
  $("#move").checked = moving;
  $("#move").onchange = e => { moving = e.target.checked; remember("move", moving ? "on" : "off"); syncMotion(); repaint(); };
  $("#video-sound").checked = soundOn;
  $("#video-sound").onchange = e => { soundOn = e.target.checked; film.muted = !soundOn; syncMotion(); };
  drawWalls();
}

function adjust(key, value) {
  sky.style.setProperty("--" + key, Number(value) + (key === "blur" ? "px" : "%"));
  remember(key, value);
}
adjust("brightness", preference("brightness", "95"));
adjust("blur", preference("blur", "0"));
setView(preference("tw-view", "banner"));
applyWall(shuffle === "off" && library.has(preference("tw-scene")) ? library.get(preference("tw-scene")) : defaults()[0], true);
compact.onchange = () => { if (shuffle === "featured") applyWall(defaults()[0], true); };
restoreLibrary();
startBlog();
route();
