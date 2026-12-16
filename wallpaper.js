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

async function scan(files) {
  const items = [];
  const byPath = new Map(files.map(f => [f.webkitRelativePath.toLowerCase(), f]));
  const manifests = files.filter(f => f.name.toLowerCase() === "project.json");
  for (const f of manifests) {
    if (f.size > 1024 * 1024) continue;
    try {
      const p = JSON.parse(await f.text());
      const dir = f.webkitRelativePath.slice(0, -f.name.length);
      const find = name => byPath.get((dir + String(name).replaceAll("\\", "/").replace(/^\.\//, "")).toLowerCase());
      const poster = [p.preview, p.cover, p.poster, "preview.jpg", "preview.gif", "preview.png", "preview.webp"]
        .filter(x => x && isImage(x)).map(find).find(Boolean);
      const media = (isMovie(p.file) || isImage(p.file)) && find(p.file);
      if (media || poster) items.push({ file: media || poster, poster, preview: !media,
        title: String(p.title || dir.split("/").at(-2)) });
    } catch { /* A damaged manifest should not stop the other projects. */ }
  }
  if (!manifests.length) for (const file of files) {
    if (isMovie(file.name) || isImage(file.name)) items.push({ file, title: file.name });
  }
  for (const w of items) {
    w.id = [w.file.webkitRelativePath || w.file.name, w.file.size, w.file.lastModified].join("|");
    w.movie = isMovie(w.file.name);
    if (!library.has(w.id)) library.set(w.id, w);
  }
  tab = "local";
  if (!$("#walls")) return;
  drawWalls();
  $("#wall-note").textContent = items.length
    ? "识别到 " + items.length + " 项，其中 " + items.filter(w => w.preview).length + " 项仅有预览。"
    : "没有找到可用媒体。请选择 431960 文件夹、单个项目目录或视频文件。";
}

function drawWalls() {
  const grid = $("#walls");
  grid.replaceChildren();
  for (const b of content.querySelectorAll("[data-tab]")) b.setAttribute("aria-pressed", b.dataset.tab === tab);
  for (const w of [...library.values()].sort((a,b) => Number(b.id.startsWith("tw")) - Number(a.id.startsWith("tw")))) {
    if (tab === "stars" ? !favorites.has(w.id) : (tab === "local") !== !!w.file) continue;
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
  if (!grid.childElementCount) grid.textContent = tab === "stars" ? "点星标收藏壁纸。" : "选择图片、视频或壁纸目录。";
}

function setView(view) {
  document.body.dataset.view = view;
  remember("tw-view", view);
  syncMotion();
}
function openGallery() {
  show("壁纸中心", [
    '<div class="tools modes"><button data-view="banner">横幅壁纸</button><button data-view="full">全屏壁纸</button><button data-view="plain">纯色背景</button></div>',
    '<div class="tools"><button data-tab="featured">精选</button><button data-tab="local">本地</button><button data-tab="stars">收藏</button></div>',
    '<div id="walls"></div>',
    '<div class="tools"><button id="import">导入图片或视频</button><button id="scan">扫描 Wallpaper Engine</button></div>',
    '<input id="media" hidden type="file" accept="image/*,video/*" multiple><input id="folder-input" type="file" webkitdirectory multiple hidden>',
    '<p id="wall-note" role="status">选择 Steam 的 workshop/content/431960 文件夹。场景包仅显示预览。本地文件只在本页使用，刷新后需重选。</p>',
    '<div class="controls"><label>背景<select id="view"><option value="full">全屏固定</option><option value="banner">横幅</option><option value="plain">纯色</option></select></label>',
    '<label>轮播<select id="cycle"><option value="featured">暮光 · 3.6 秒</option><option value="off">关闭</option><option value="next">顺序 · 30 秒</option><option value="random">随机 · 30 秒</option></select></label>',
    '<label>亮度<input id="brightness" type="range" min="25" max="120"></label><label>模糊<input id="blur" type="range" min="0" max="20"></label>',
    '<label><input type="checkbox" id="move">动态效果</label><label><input type="checkbox" id="video-sound">视频原声</label></div>'
  ].join(""));
  for (const b of content.querySelectorAll("[data-tab]")) b.onclick = () => { tab = b.dataset.tab; drawWalls(); };
  for (const [button, input] of [["#import", "#media"], ["#scan", "#folder-input"]]) {
    $(button).onclick = () => $(input).click();
    $(input).onchange = event => {
      scan([...event.target.files]);
      event.target.value = "";
    };
  }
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
startBlog();
route();
