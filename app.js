const $ = selector => document.querySelector(selector);
const icon = name => `<svg aria-hidden="true"><use href="#${name}"/></svg>`;
const categories = [...new Set(posts.map(post => post.category))];
const tags = [...new Set(posts.flatMap(post => post.tags))];
const scenes = { aurora: "极光暮色", twilight: "星落暮湖", summer: "盛夏晴空", moon: "月下山川" };
const dialog = $("dialog");
const content = $("#content");

function preference(key, fallback) {
  try { return localStorage.getItem(key) ?? fallback; } catch { return fallback; }
}
function remember(key, value) {
  try { localStorage.setItem(key, value); } catch { /* Session-only appearance */ }
}

function setTheme(light) {
  document.body.classList.toggle("light", light);
  const button = $("#theme");
  button.innerHTML = icon(light ? "moon" : "sun");
  button.ariaLabel = button.title = light ? "切换到深色模式" : "切换到浅色模式";
}

const themeQuery = matchMedia("(prefers-color-scheme: light)");
function theme(mode) {
  setTheme(mode === "light" || (mode === "system" && themeQuery.matches));
  remember("theme", mode);
  $("#theme").title = $("#theme").ariaLabel = "主题 · " + ({dark:"暗色", light:"亮色", system:"跟随系统"}[mode]);
}
theme(preference("theme", "dark"));
themeQuery.onchange = () => { if (preference("theme") === "system") theme("system"); };
$("#theme").onclick = () => chooseTheme();

const tagLinks = items => items.map(tag =>
  `<a href="#tag/${tag}"><span>#</span> ${tag}</a>`).join("");

function metadata(post) {
  return `<div class="meta">
    ${icon("calendar")}<time datetime="${post.date}">${post.date}</time>
    <a href="#category/${post.category}">${icon("folder")}${post.category}</a>
  </div>`;
}

$("#post-count").textContent = posts.length;
$("#category-count").textContent = categories.length;
$("#tag-count").textContent = tags.length;
$("#tag-list").innerHTML = tagLinks(tags);
$("#category-list").innerHTML = categories.map(category =>
  `<a class="category" href="#category/${category}">${icon("folder")}${category}
    <span>${posts.filter(post => post.category === category).length}</span>
  </a>`).join("");

function renderCard(post) {
  const words = [post.summary, ...post.paragraphs, ...(post.modules || []).flat()].join("").replace(/\s/g, "").length;
  return `
  <article class="glass post">
    <a class="cover" tabindex="-1" aria-hidden="true" href="#post/${post.id}">
      <img src="assets/${post.cover}" alt="">
      ${post.pinned ? `<span>${icon("pin")}置顶</span>` : ""}
    </a>
    <div class="copy">
      <h2><a href="#post/${post.id}">${post.title}</a></h2>
      ${metadata(post)}
      <div class="tags">${tagLinks(post.tags)}</div>
      <p>${post.summary}</p>
      <div class="post-bottom">
        <small>${words} 字　 |　 ${Math.ceil(words / 220)} 分钟 · ${counts(post)}</small>
        <a href="#post/${post.id}" aria-label="阅读${post.title}">${icon("next")}</a>
      </div>
    </div>
  </article>`;
}

const pageSize = 6;
const pageCount = Math.ceil(posts.length / pageSize);
let currentPage = 1;
function renderPage(page) {
  currentPage = page;
  const start = (page - 1) * pageSize;
  $("#posts").innerHTML = posts.slice(start, start + pageSize).map(renderCard).join("");
  countCards();
  const numbers = new Set([1, page - 1, page, page + 1, pageCount]);
  let previous = 0;
  $("#pagination").innerHTML = pageCount < 2 ? "" : [...numbers].filter(n => n > 0 && n <= pageCount).map(n => {
    const gap = n - previous > 1 ? " … " : "";
    previous = n;
    return `${gap}<a href="#page/${n}" ${page === n ? 'aria-current="page"' : ""}>${n}</a>`;
  }).join("");
}
let lastHash = "";
$("#tree").innerHTML = posts.filter(p => p.source).map(p => `<a href="#post/${p.id}">${p.title}</a>`).join("");

function list(items) {
  return items.map(post => `<a class="result" href="#post/${post.id}">
    <img src="assets/${post.cover}" alt="">
    <div><strong>${post.title}</strong><small>${post.date}　·　${post.category}</small></div>${icon("next")}
  </a>`).join("") || '<p role="status">没有找到文章，试试「音频」或「FPGA」。</p>';
}

function article(post) {
  const source = post.source;
  const modules = (post.modules || []).map(([name, path, description]) => `
    <div class="module">
      <strong>${name}</strong>
      <a href="${source.replace("/tree/", "/blob/")}/${path}" target="_blank" rel="noopener">${path}</a>
      <div>${description}</div>
    </div>`).join("");
  return `<article class="reader">
    <small>${counts(post)}</small>${metadata(post)}
    <img class="zoom" src="assets/${post.photo || post.cover}" alt="${post.title}">
    <h3>项目简介</h3><p>${post.summary}</p>
    ${post.paragraphs.map(p => `<p>${p}</p>`).join("")}
    ${modules ? `<h3>模块与源码</h3>${modules}` : ""}
    <h3>相关链接</h3><div class="tags">${tagLinks(post.tags)}</div>
    ${post.link ? `<a class="github" target="_blank" rel="noopener" href="${post.link}">${post.linkText} ${icon("next")}</a>` : ""}
    ${source ? `<a class="github" target="_blank" rel="noopener" href="${source}">${icon("git")}查看项目源码</a>` : ""}
  </article>`;
}

function show(title, html) {
  $("#heading").textContent = title;
  content.innerHTML = html;
  if (!dialog.open) dialog.showModal();
  dialog.scrollTop = 0;
  $(".dialog-bar button").focus({ preventScroll: true });
}

function closePanel() {
  if (["#search","#gallery"].includes(location.hash)) history.replaceState(null, "", location.pathname + location.search + lastHash);
  dialog.close();
  content.replaceChildren();
}

function route() {
  let hash;
  try { hash = decodeURIComponent(location.hash.slice(1)); } catch { hash = ""; }
  const [page, value] = hash.split("/");
  const post = posts.find(p => p.id === value);
  menuOpen(false);
  if (!lastHash && !$("#posts").childElementCount && (page === "gallery" || page === "search")) renderPage(1);
  if (page !== "gallery" && page !== "search") {
    dialog.close();
    lastHash = location.hash;
    const front = !page || ["top","feed","page"].includes(page);
    document.body.classList.toggle("inside", !front);
    document.body.classList.toggle("article-open", !!post && page === "post");
    document.body.dataset.section = page;
    $("#page").hidden = front;
    $("#posts").hidden = $("#pagination").hidden = !front;
    $("#contents").hidden = true;
    $("#contents").classList.remove("floating");
    document.querySelector(".directory details").open = page === "post";
    const root = front ? "top" : ["archives","about","friends"].includes(page) ? page : "explore";
    for (const a of document.querySelectorAll("nav a")) {
      if (a.hash === "#" + root) a.setAttribute("aria-current", "page");
      else a.removeAttribute("aria-current");
    }
    if (front) {
      document.title = "郝晨凯的博客 · HCK's Blog";
      renderPage(page === "page" && Number.isInteger(+value) && +value > 0 && +value <= pageCount ? +value : 1);
      if (page === "page" || page === "feed") $("#feed").scrollIntoView();
      else window.scrollTo({top:0,behavior:"instant"});
      updateScroll();
      return;
    }
  }
  if (page === "post" && post) {
    present(post.title, article(post));
    reading(post);
  } else if (page === "archives") {
    archive();
  } else if (page === "projects") {
    projects();
  } else if (page === "categories") {
    present("文章分类", $("#category-list").innerHTML);
  } else if (page === "tags") {
    present("全部标签", `<div class="tags">${tagLinks(tags)}</div>`);
  } else if (page === "tag" && tags.includes(value)) {
    present("# " + value, list(posts.filter(p => p.tags.includes(value))));
  } else if (page === "category" && categories.includes(value)) {
    present(value, list(posts.filter(p => p.category === value)));
  } else if (page === "about") {
    present("关于我", `<div class="about"><img class="avatar" src="assets/avatar.webp" alt="">
      <h3>你好，我是郝晨凯。</h3>
      <p>我是中北大学通信工程专业的大三学生。在这里，你可以了解我做的<a href="#post/fpga-instrument">高云 FPGA 数字乐器</a>，也可以找到我整理的<a href="#projects">电赛工程和开发工具</a>、<a href="study/">学习资料</a>。</p>
      <div class="badges"><a href="https://github.com/hckwhr" target="_blank" rel="noopener">GitHub ↗</a>
      <a href="${$(".media-center").href}" target="_blank" rel="noopener">中北大学青年媒体中心 ↗</a></div>
      <h3>竞赛与荣誉</h3>
      ${honors()}</div>`);
  } else if (page === "gallery") {
    openGallery();
  } else if (page === "search") {
    show("搜索文章", '<input type="search" aria-label="搜索文章" placeholder="搜索标题、正文或标签…"><div id="results"></div>');
    const input = $("#content input");
    input.onkeydown = event => {
      if (event.key === "Escape" && !event.isComposing) {
        event.preventDefault();
        closePanel();
      }
    };
    input.oninput = () => {
      const query = input.value.trim().toLowerCase();
      $("#results").innerHTML = list(posts.filter(p =>
        [p.title, p.category, ...p.tags, p.summary, ...p.paragraphs, ...(p.modules || []).flat()].join(" ").toLowerCase().includes(query)));
    };
    input.oninput();
    input.focus();
  } else {
    explorePage(page, value);
  }
}

$(".dialog-bar button").onclick = closePanel;
dialog.oncancel = closePanel;
dialog.onclick = event => {
  const rect = dialog.getBoundingClientRect();
  if (event.target === dialog && (event.clientX < rect.left || event.clientX > rect.right ||
      event.clientY < rect.top || event.clientY > rect.bottom)) closePanel();
};
window.addEventListener("hashchange", route);
